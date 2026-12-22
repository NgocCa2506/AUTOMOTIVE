/* boot.ld - Bootloader 16 KB @0x08000000, Boot Info @0x08003FF0
   See Config/Flash_Layout.h */
ENTRY(Reset_Handler)

MEMORY
{
    FLASH    (rx)  : ORIGIN = 0x08000000, LENGTH = 16K - 16
    BOOTINFO (r)   : ORIGIN = 0x08003FF0, LENGTH = 16
    RAM      (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}

_estack         = ORIGIN(RAM) + LENGTH(RAM);
_Min_Stack_Size = 0x800;   /* 2 KB */

SECTIONS
{
    .isr_vector :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } > FLASH

    .text :
    {
        . = ALIGN(4);
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    .ARM.exidx :
    {
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
    } > FLASH

    _sidata = LOADADDR(.data);

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT> FLASH

    .boot_info :
    {
        KEEP(*(.boot_info))
    } > BOOTINFO

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    ._stack_check (NOLOAD) :
    {
        . = ALIGN(8);
        . = . + _Min_Stack_Size;
    } > RAM
}
