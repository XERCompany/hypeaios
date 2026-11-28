[BITS 64]
section .text
global hype_user_copy
global hype_smap_active

section .data
; Set to 1 by hardening_initialize when the CPU actually supports SMAP.
; stac/clac fault with #UD on CPUs without SMAP (QEMU qemu64 default!),
; so the copy must skip them when enforcement is unavailable.
hype_smap_active: db 0

section .text
; hcpp::size_t hype_user_copy(void* dst, const void* src, hcpp::size_t count)
; SMAP-aware copy for user pages: stac lowers AC so ring0 may touch
; user memory, clac restores enforcement - but ONLY when the CPU has
; SMAP at all. Returns 0 on completion.
; NOTE: no exception recovery yet - a faulting user page still panics;
; the full usercopy gate with fault fixup is a later wave.
hype_user_copy:
    cmp byte [rel hype_smap_active], 0
    je .copy
    stac
.copy:
    mov rcx, rdx
    rep movsb
    cmp byte [rel hype_smap_active], 0
    je .done
    clac
.done:
    xor eax, eax
    ret
