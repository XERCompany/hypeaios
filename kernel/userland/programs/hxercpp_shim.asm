; shim.asm — HXER1 header + entry trampoline for C++ hcpp programs.
; rbx = process shared page VA at entry (kernel ABI). Calls hxer_main,
; then closes the process through the channel ABI if main returns.
[BITS 64]
extern hxer_main

db "HXER"
dd 16                     ; entry rva fixed: right after the header
dd 0                      ; image size — patched post-link
dd 0                      ; flags

entry:
    and rsp, -16
    mov rdi, rbx          ; shared page -> first argument
    call hxer_main
    mov eax, 1            ; channel close
    int 0xF0
.spin:
    jmp .spin
