[BITS 64]
section .text
global hype_ring3_enter
global hype_gate240
global hype_ring3_saved_rsp
global hype_ring3_saved_rip

section .data
align 8
hype_ring3_saved_rsp: dq 0
hype_ring3_saved_rip: dq 0

section .text

; hcpp::u32 hype_ring3_enter(hcpp::uintptr_t user_code, hcpp::uintptr_t user_stack_top)
;
; Drops to ring3 with a fabricated iret frame (cs=0x2B, ss=0x23, IF=1).
; The kernel continuation is saved like a setjmp: when the proprietary
; HypeAI service gate (int 0xF0) receives the exit operation, it jumps
; straight back to .resume instead of iret'ing to userland, so this
; function then returns 1 to its original caller — the first proof of a
; full ring3 -> ring0 -> ring3-ABI round trip without any syscall.
hype_ring3_enter:
    push rbp
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov [rel hype_ring3_saved_rsp], rsp
    lea rax, [rel .resume]
    mov [rel hype_ring3_saved_rip], rax
    push 0x23                 ; user ss (data selector 0x20 | RPL3)
    push rsi                  ; user rsp
    push 0x202                ; rflags: IF=1
    push 0x2B                 ; user cs (code selector 0x28 | RPL3)
    push rdi                  ; user rip
    iretq
.resume:
    sti
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop rbp
    mov eax, 1
    ret

; Proprietary HypeAI service gate — NOT a syscall: there is no POSIX
; numbering, no copyin/out ABI, no per-service table. The ABI is the
; HypeAI channel model: eax selects the channel operation. Currently
; defined: eax=1 = channel_close (exit the user context). Anything
; else simply returns to userland.
hype_gate240:
    cmp eax, 1
    jne .plain
    ; channel_close: abandon the rsp0 interrupt stack and resume the
    ; kernel continuation saved by hype_ring3_enter.
    mov rsp, [rel hype_ring3_saved_rsp]
    mov rax, [rel hype_ring3_saved_rip]
    jmp rax
.plain:
    iretq
