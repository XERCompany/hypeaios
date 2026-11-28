# HypeAI OS — процессы и фирменный service gate

## Архитектурное решение: без syscall

HypeAI OS принципиально не имеет syscall/sysret/int80-интерфейса в стиле
POSIX/Linux. Вместо этого — фирменная модель **HypeAI service gate**:
проприетарный trap-gate `int 0xF0` (DPL3) с channel ABI.

### Channel ABI (текущие операции)

| eax | операция | семантика |
|-----|----------|-----------|
| 1 | `channel_close` | завершение user-контекста, возврат в kernel continuation |
| 2 | `channel_putc` | вывод байта `dl` в kernel debug console (userland не трогает IO-порт) |
| 3 | `channel_getc` | старший ascii из keyring в al, 0 когда пусто |
| 4 | `channel_uptime` | монотонное время нс в rax |
| 5 | `channel_random` | байт энтропии в al |
| 6 | `channel_write` | строка в debug console: rdx=user ptr (64-бит), rcx=len (≤240), rax=записано |
| 7 | `channel_alloc` | ecx=pages (≤16) → user VA в rax, bump-аллокатор процесса, 0 при неудаче |
| 8 | `channel_free` | rdx=va, ecx=pages → число освобождённых страниц |

Нет POSIX-нумерации, нет copyin/out ABI в стиле Linux, нет таблицы
системных вызовов. Расширение — по канальной модели (channels/capabilities).

## Механизм ring3

- GDT ядра: user code 0x28/user data 0x20 (DPL3), TSS на селекторе 0x30,
  `rsp0` = выделенный ring0 interrupt stack.
- `hype_userland_enter_noreturn` (userland/ring3gate.asm): fabricates
  iret frame (cs=0x2B, ss=0x23, IF=1) без continuation — поток не
  возвращается. `channel_close` → `hype_gate_close` → `sched::exit()`:
  выход есть смерть потока через планировщик.
- Legacy `hype_ring3_enter` с setjmp-continuation сохранён для boot
  smoke-теста (потоки без user_ctx).
- **Вытеснение**: timer IRQ прерывает ring3 mid-execution; планировщик
  переключает CR3 и rsp0 на каждой диспетчеризации (поля cr3/rsp0/
  user_ctx в Thread). Несколько ring3-процессов исполняются конкурентно
  в собственных адресных пространствах — boot-доказательство: serial
  `.UV..TT` + `multiproc=ok preempt=ok irqspin=ok`.

## Процессы

- `Process` (userland/process.h): pid, состояние, собственное адресное
  пространство (клон PML4), user code/stack/shared страницы.
- User-память процессов: PML4 slot 4 (`0x0000020000000000+`) — canonical
  low half, пусто в kernel root, поэтому спуск аллоцирует per-process
  нижние таблицы и никогда не пишет в общие kernel-таблицы.
- `process_execute_threaded` / `process_start_threaded`: процессы живут
  на собственных scheduler-потоках, конкурентно. Boot proof: `process
  exec=ok svc-write=ok multiproc=ok preempt=ok irqspin=ok`.

## Известные границы (следующие волны)

1. Kernel mappings общие во всех CR3 (нет higher-half split) — процесс
   в ring3 физически не может читать kernel pages благодаря U/S-bit и
   SMAP/SMEP, но таблицы нижних уровней общие для kernel slots.
2. ~~ring3 вытеснение~~ — РЕШЕНО (multiproc wave, PR #203/#204).
3. usercopy без fault recovery — обращение к невалидной user-странице
   паникует; нужен exception fixup.
4. ~~Один rsp0~~ — РЕШЕНО: per-thread irq stack, переключается
   планировщиком вместе с CR3.
5. SMP тестируется на 1 CPU в QEMU-тестах; per-cpu данные и TLB
   shootdown — следующие волны.
6. ~~Userland программы машинным кодом в selftest-блобах~~ — РЕШЕНО:
   полный компилируемый pipeline (см. ниже).

## Скомпилированные userland-программы (волна hxercpp)

Userland-программы пишутся на **HypeAICode++ (hcpp)** и компилируются
clang'ом (порт XERCompany/llvm-hypeai, triple `x86_64-unknown-hypeai`)
в flat-бинарь формата `.hxer`. Стандартной библиотеки нет и не будет —
даже stddef/stdint не используются: типы из предопределённых макросов
компилятора, вся поверхность — `hcpp/userland/`:

- `channel.hpp` — типизированный hcpp-интерфейс channel ABI (ops 1-8);
- `print.hpp` — print/println/u64/hex с авто-чанкингом write (>240);
- `heap.hpp` — free-list heap поверх channel alloc/free;
- `string.hpp` — string/vector с полным C++ объектным циклом.

Pipeline: `tools/build_hxer_program.sh <name>` компилирует
`kernel/userland/programs/<name>.cc` (freestanding, nostdinc,
mcmodel=large), линкует flat с entry-shim по фиксированной user base
`0x0000020000000000`, патчит HXER-заголовок и генерирует embedded
blob в `kernel/userland/<name>.cc`. Ядро валидирует магию HXER,
копирует образ (zero-fill хвоста страниц — bss), мапит страницы
writable+user+executable и исполняет в ring3.

Boot-доказательство: две разные скомпилированные программы (hxercpp,
hxercppb) исполняются как процессы: `hxer exec=ok cpp=ok cppb=ok`.

Критические исправления этой волны:
- gate marshal сохраняет r8-r11 — C++ диспетчер их затирал, а
  компилированный userland держит там временные значения (asm-блобы
  не использовали r8-r11, поэтому баг был скрыт);
- хвост страниц образа зануляется — bss компилированных программ;
- страницы образа writable — bss/data живут рядом с кодом.

## Ring3 fault containment

CPU faults raised while executing userland (cs DPL3) on a process thread
kill the faulting process instead of panicking the kernel
(kernel/interrupts/idt.cc). The exception frame is rewritten so iret
re-enters ring0 in a small thunk (fresh irq-stack top, kernel cs/ss,
IF=1) which marks the process Exited with exit code 128+vector and
kills the thread through the scheduler — the same shallow-frame shape
as the channel_close exit path. Ring0 faults still panic; a faulting
kernel is never trusted to continue. Boot proof: a process whose first
instruction writes an unmapped user page dies with exit code 142
(128+14) while the boot continues to completion (`faultkill=ok`).

Open boundary: after a faultkilled process, threads created later in
the same boot sometimes fail to dispatch. The containment proof is
therefore sequenced as the LAST userland test of the boot; the root
cause in the scheduler/parked-frame interaction is still open.

