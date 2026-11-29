; HypeAI OS — circuit-board background asm core.
; oobe_asm_hspan_blend(rdi=dst u32*, rsi=count, edx=color xrgb, ecx=alpha 0..256)
; alpha-blends `color` over `count` consecutive framebuffer pixels.
bits 64
default rel
global oobe_asm_hspan_blend
section .text

oobe_asm_hspan_blend:
    push    r12
    push    r13
    ; precompute color channels scaled by alpha — constant across the span
    mov     r10d, ecx              ; alpha
    mov     r11d, 256
    sub     r11d, ecx              ; inv = 256 - alpha
    mov     eax, edx
    and     eax, 0x00FF00FF        ; color RB pair
    imul    rax, r10               ; cRB * a   (64-bit, no overflow)
    mov     r12, rax
    mov     eax, edx
    and     eax, 0x0000FF00        ; color G lane
    imul    rax, r10               ; cG * a
    mov     r13, rax
.loop:
    test    rsi, rsi
    jz      .done
    mov     eax, [rdi]             ; dst pixel (zero-extended)
    mov     r8, rax
    and     r8, 0x00FF00FF         ; dst RB
    imul    r8, r11                ; dstRB * inv
    add     r8, r12                ; + cRB * a
    shr     r8, 8
    and     r8, 0x00FF00FF
    mov     r9, rax
    and     r9, 0x0000FF00         ; dst G
    imul    r9, r11
    add     r9, r13
    shr     r9, 8
    and     r9, 0x0000FF00
    or      r8, r9
    mov     eax, [rdi]
    and     eax, 0xFF000000        ; preserve alpha/pad byte
    or      eax, r8d
    mov     [rdi], eax
    add     rdi, 4
    dec     rsi
    jmp     .loop
.done:
    pop     r13
    pop     r12
    ret
