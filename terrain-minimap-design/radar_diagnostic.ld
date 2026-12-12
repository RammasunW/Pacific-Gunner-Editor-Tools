SECTIONS {
  . = 0x794000;
  .payload : { *(.text*) }
  /DISCARD/ : { *(.eh_frame*) *(.comment*) *(.drectve*) }
}
