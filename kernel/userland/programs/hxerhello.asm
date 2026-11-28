; hxerhello — first HypeAI userland program in the proprietary HXER format.
; Uses ONLY the proprietary channel ABI (int 0xF0): writes a greeting,
; stores a proof value into the process shared page (rbx at entry),
; exits via channel_close. No syscall anywhere — фирменный ABI.
[BITS 64]

; ---- HXER1 header (16 bytes) ----
db "HXER1"                 ; magic
dd entry                  ; entry rva (from file start)
dd image_end              ; image size (whole file)
dd 0                      ; flags

entry:
    ; rbx = process shared page VA (kernel ABI at entry)
    mov [rbx], dword 0x48585531      ; 'HXER1' proof magic lo
    mov [rbx+4], dword 0x4F4B2121    ; 'OK!!'

    ; channel_write(message, len) — rax=op6, rdx=ptr, rcx=len
    lea rdx, [rel message]
    mov ecx, message_len
    mov eax, 6
    int 0xF0

    ; store bytes-written count for kernel-side validation
    mov [rbx+8], rax

    ; channel_close — exit through the scheduler, never returns
    mov eax, 1
    int 0xF0
.spin:
    jmp .spin

message: db "hxer: hello from proprietary userland program", 13, 10
message_len equ $ - message
image_end:
