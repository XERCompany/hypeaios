[BITS 64]
section .text
global hype_gdt_load

; void hype_gdt_load(void* gdtr)
; Loads the kernel GDT and refreshes the data segments. CS is not
; far-reloaded: the kernel code selector keeps the boot value 0x18
; with identical base/flags, so the hidden descriptor cache already
; matches the new table entry and the reload would be cosmetic.
; Finally loads TR with the TSS descriptor at selector 0x30.
hype_gdt_load:
    lgdt [rdi]
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov ax, 0x30
    ltr ax
    ret
