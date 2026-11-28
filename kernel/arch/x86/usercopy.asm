[BITS 64]
section .text
global hype_user_copy

; hcpp::size_t hype_user_copy(void* dst, const void* src, hcpp::size_t count)
; SMAP-aware copy for user pages: stac lowers AC so ring0 may touch
; user memory, clac restores enforcement. Returns 0 on completion.
; NOTE: no exception recovery yet — a faulting user page still panics;
; the full usercopy gate with fault fixup is a later wave.
hype_user_copy:
    stac
    mov rcx, rdx
    rep movsb
    clac
    xor eax, eax
    ret
