/*
 * STM32F103ZET6 linker script (512 KiB flash, 64 KiB SRAM).
 * RAM layout:
 *   .data / .bss / .psp / .heap / .msp (top of RAM)
 */

PSP_Size = 0x2000;
MSP_Size = 0x1000;

MEMORY
{
	RAM (xrw): ORIGIN = 0x20000000, LENGTH = 64K
	FLASH (rx): ORIGIN = 0x08000000, LENGTH = 512K
}

ENTRY(Vector_Table)

SECTIONS
{
	.vector :
	{
		. = ALIGN(4);
		PROVIDE(_flash_img_start = .);
		KEEP(*(.vector))
		. = ALIGN(4);
	} >FLASH

	.text :
	{
		. = ALIGN(4);
		PROVIDE(_text_start = .);
		*(.text)
		*(.text*)
		KEEP(*(.init))
		KEEP(*(.fini))
		. = ALIGN(4);
		PROVIDE(_text_end = .);
	} >FLASH

	.rodata :
	{
		. = ALIGN(4);
		*(.rodata)
		*(.rodata*)
		. = ALIGN(4);
	} >FLASH

	.init_call :
	{
		. = ALIGN(4);
		_boot_init_start = .;
		KEEP(*(.init_call.boot_1))
		KEEP(*(.init_call.boot_2))
		KEEP(*(.init_call.boot_3))
		_boot_init_end = .;
		. = ALIGN(4);
		_app_init_start = .;
		KEEP(*(.init_call.application_1))
		KEEP(*(.init_call.application_2))
		KEEP(*(.init_call.application_3))
		_app_init_end = .;
		. = ALIGN(4);
	} >FLASH

	.device :
	{
		. = ALIGN(4);
		_device_start = .;
		KEEP(*(.device))
		_device_end = .;
		. = ALIGN(4);
	} >FLASH

	_data_start_load = LOADADDR(.data);
	.data :
	{
		. = ALIGN(4);
		_data_start = .;
		*(.data)
		*(.data*)
		. = ALIGN(4);
		_data_end = .;
	} >RAM AT>FLASH

	.bss (NOLOAD) :
	{
		. = ALIGN(4);
		_bss_start = .;
		*(.bss)
		*(.bss*)
		*(COMMON)
		. = ALIGN(4);
		_bss_end = .;
	} >RAM

	.heap (NOLOAD) :
	{
		. = ALIGN(8);
		PROVIDE(_heap_start = .);
		. = ORIGIN(RAM) + LENGTH(RAM) - MSP_Size - PSP_Size;
		PROVIDE(_heap_end = .);
	} >RAM

	.psp (ORIGIN(RAM) + LENGTH(RAM) - MSP_Size - PSP_Size) (NOLOAD) :
	{
		. = ALIGN(8);
		_psp_end = .;
		. += PSP_Size;
		. = ALIGN(8);
		_psp_start = .;
	} >RAM

	.msp (ORIGIN(RAM) + LENGTH(RAM) - MSP_Size) (NOLOAD) :
	{
		. = ALIGN(8);
		_msp_end = .;
		. += MSP_Size;
		. = ALIGN(8);
		_msp_start = .;
	} >RAM

	.ARM.attributes :
	{
		*(.ARM.attributes)
	}
}
