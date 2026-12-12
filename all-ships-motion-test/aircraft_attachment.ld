SECTIONS {
  . = 0x78c000;
  .payload : { *(.text*) *(.rdata*) *(.data*) *(.bss*) *(COMMON) }
  /DISCARD/ : { *(.eh_frame*) *(.comment*) *(.drectve*) }
}
