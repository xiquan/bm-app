ENTRY(_start)
SECTIONS
{
  . = 0x80200000;
  .text : ALIGN(4)
  {
    *(.text.entry)
    *(.text*)
    *(.rodata*)
  }
  .data : ALIGN(4)
  {
    *(.data*)
    *(.sdata*)
  }
  .bss (NOLOAD) : ALIGN(4)
  {
    *(.bss*)
    *(COMMON)
    *(.sbss*)
    *(.scommon*)
  }
  . = ALIGN(16);
  _stack_top = . + 0x4000;
}
