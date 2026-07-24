MEMORY
{
  BOOT (rx) : ORIGIN = 0x08000000, LENGTH = 5120
  RAM (xrw)  : ORIGIN = 0x20000000, LENGTH = 16K
}

SECTIONS
{
  .text :
  {
    . = ALIGN(4);
    /* Zwinge die Vektortabelle exakt an die Adresse 0x08000000 */
    KEEP(*(.text.isr)) 
    
    *(.text)
    *(.text*)
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
  } > BOOT
}
