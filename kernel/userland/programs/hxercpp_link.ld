SECTIONS {
  . = 0x0000020000000000;
  .text : { *(.text.boot) *(.text) *(.text.*) }
  .rodata : { *(.rodata) *(.rodata.*) }
  .data : { *(.data) *(.data.*) }
  .bss : { *(.bss) *(.bss.*) }
}
