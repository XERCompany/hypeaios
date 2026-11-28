[BITS 64]
section .text
global hype_context_switch

; void hype_context_switch(uint64_t* save_rsp, uint64_t restore_rsp)
;
; Saves callee-saved GP registers AND the complete x87/SSE state
; (fxsave, 512 bytes) on the current thread's own stack, then restores
; the target context symmetrically. Keeping the FX area on the thread
; stack means no extra per-thread allocation and no signature change:
; the opaque "rsp" cookie is simply the aligned FXSAVE base, from which
; both the FP state and the register frame are recovered.
;
; Note: fxsave covers x87/MMX/SSE (XMM). AVX/AVX-512 (YMM/ZMM) need
; xsave with XCR0 — a future wave once userland uses wide vectors.
;
; Layout built on the outgoing stack (536 bytes below the GP frame):
;   [aligned .. aligned+512)   FXSAVE image
;   [aligned+512]              allocation base (unaligned rsp after sub)
hype_context_switch:
    push rbp
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 536              ; 512 FXSAVE + up-to-15 alignment slack + 8 back-pointer
    mov rax, rsp
    and rax, -16              ; fxsave requires 16-byte alignment
    fxsave [rax]
    mov [rax + 512], rsp      ; remember the allocation base for the restore path
    mov [rdi], rax            ; opaque context cookie = aligned FXSAVE base
    mov rsp, rsi              ; target context: its aligned FXSAVE base
    fxrstor [rsp]
    mov rsp, [rsp + 512]      ; recover the allocation base
    add rsp, 536              ; back to the pushed GP register frame
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop rbp
    ret
