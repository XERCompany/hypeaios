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

Нет POSIX-нумерации, нет copyin/out ABI в стиле Linux, нет таблицы
системных вызовов. Расширение — по канальной модели (channels/capabilities).

## Механизм ring3

- GDT ядра: user code 0x28/user data 0x20 (DPL3), TSS на селекторе 0x30,
  `rsp0` = выделенный ring0 interrupt stack.
- `hype_ring3_enter` (userland/ring3gate.asm): fabricates iret frame
  (cs=0x2B, ss=0x23, IF=1), сохраняет kernel continuation как setjmp.
- `channel_close` возобновляет kernel continuation напрямую (не iret в
  userland) — одноразовый переход; постоянная модель — через планировщик.

## Процессы

- `Process` (userland/process.h): pid, состояние, собственное адресное
  пространство (клон PML4), user code/stack/shared страницы.
- User-память процессов: PML4 slot 4 (`0x0000020000000000+`) — canonical
  low half, пусто в kernel root, поэтому спуск аллоцирует per-process
  нижние таблицы и никогда не пишет в общие kernel-таблицы.
- `process_execute`: CR3→clone, ring3, gate, CR3→kernel. Boot proof:
  `process exec=ok owncr3-magic=ok`.

## Известные границы (следующие волны)

1. Kernel mappings общие во всех CR3 (нет higher-half split) — процесс
   в ring3 физически не может читать kernel pages благодаря U/S-bit и
   SMAP/SMEP, но таблицы нижних уровней общие для kernel slots.
2. ring3-процессы не вытесняются таймером — preemption ring3 требует
   сохранения user-контекста из interrupt frame.
3. usercopy без fault recovery — обращение к невалидной user-странице
   паникует; нужен exception fixup.
4. Один rsp0 — per-process kernel stack переключение волной процессов.
