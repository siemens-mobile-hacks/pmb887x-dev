ENTRY(emergency_hook)

MEMORY {
	flash (rx) : ORIGIN = 0xA001A000, LENGTH = 0xA003A000 - 0xA001A000
	sdram (rwx) : ORIGIN = 0xA8000000, LENGTH = 0x00100000
}

SECTIONS {
	.text : {
		KEEP(*(.stub.entry))
		*(.text*)
		*(.rodata*)
		. = ALIGN(4);
	} >flash

	.data : {
		_stub_data_start = .;
		*(.data*)
		. = ALIGN(4);
		_stub_data_end = .;
	} >sdram AT>flash
	_stub_data_load = LOADADDR(.data);

	.bss (NOLOAD) : {
		_stub_bss_start = .;
		*(.bss*)
		*(COMMON)
		. = ALIGN(4);
		_stub_bss_end = .;
	} >sdram

	_stub_stack_top = ORIGIN(sdram) + LENGTH(sdram);

	/DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.eh_frame) *(.comment) }
}
