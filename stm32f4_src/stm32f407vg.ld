/*
 * Linker script for the command line build (build.ps1).
 *
 * LinkerScript.ld belongs to the old CoIDE project. It leaves a gap of 112K behind the
 * vector table and uses an undeclared memory region. Here everything is contiguous.
 */
ENTRY(Reset_Handler)

MEMORY
{
	rom (rx)  : ORIGIN = 0x08000000, LENGTH = 1024K
	ram (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}

SECTIONS
{
	.text :
	{
		KEEP(*(.isr_vector))
		*(.text*)
		*(.rodata*)
		. = ALIGN(4);
	} > rom

	.ARM.exidx :
	{
		*(.ARM.extab* .ARM.exidx*)
		. = ALIGN(4);
	} > rom

	.data :
	{
		. = ALIGN(4);
		_sdata = .;
		*(.data*)
		. = ALIGN(4);
		_edata = .;
	} > ram AT > rom
	_sidata = LOADADDR(.data);

	.bss (NOLOAD) :
	{
		. = ALIGN(4);
		_sbss = .;
		*(.bss*)
		*(COMMON)
		. = ALIGN(4);
		_ebss = .;
		end = .;
	} > ram

	/* The startup code reserves the stack as an array and starts at its end */
	.co_stack (NOLOAD) :
	{
		. = ALIGN(8);
		KEEP(*(.co_stack*))
	} > ram
}
