SECTIONS
{
  . = 0x6ae000;
  .payload : {
    *(.text*)
    *(.rdata*)
    *(.data*)
    *(.bss*)
    *(COMMON)
  }
  /DISCARD/ : { *(.eh_frame*) *(.comment*) *(.drectve*) }
}
