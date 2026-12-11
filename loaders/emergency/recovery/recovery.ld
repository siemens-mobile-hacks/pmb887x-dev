ENTRY(start)

RECOVERY_STACK_SIZE = 0x8000;

SECTIONS {
	. = 0;

	.text : {
		KEEP(*(.boot.header))
		_boot_header_end = .;
		*(.startup)
		. = ALIGN(4);
		_reset_text_start = .;
		KEEP(*(.reset_text))
		. = ALIGN(4);
		_reset_text_end = .;
		*(.text*)
		. = ALIGN(4);
		*(.rodata*)
		. = ALIGN(4);
	}

	.preinit_array : {
		. = ALIGN(4);
		__preinit_array_start = .;
		KEEP(*(.preinit_array))
		__preinit_array_end = .;
	}
	.init_array : {
		. = ALIGN(4);
		__init_array_start = .;
		KEEP(*(SORT(.init_array.*)))
		KEEP(*(.init_array))
		__init_array_end = .;
	}
	.fini_array : {
		. = ALIGN(4);
		__fini_array_start = .;
		KEEP(*(.fini_array))
		KEEP(*(SORT(.fini_array.*)))
		__fini_array_end = .;
	}

	.dynamic : { *(.dynamic) }
	.got : { *(.got.plt) *(.got) }
	.rel.dyn : { *(.rel.dyn) *(.rel.*) }

	.data : {
		. = ALIGN(4);
		_data = .;
		*(.data*)
		*(.ramtext*)
		. = ALIGN(4);
		_edata = .;
	}
	_data_loadaddr = LOADADDR(.data);

	.sram : { *(.sram) *(.sram.*) *(.sram_noinit) *(.sram_noinit.*) }
	.tcm : { *(.tcm) *(.tcm.*) }

	.bss : {
		*(.bss*)
		*(COMMON)
		. = ALIGN(4);
		_ebss = .;
	}

	.stack (NOLOAD) : {
		. = ALIGN(8);
		. += RECOVERY_STACK_SIZE;
		_stack_irq = .;
		_stack_fiq = _stack_irq - 0x1000;
		_stack_abt = _stack_fiq - 0x1000;
		_stack_und = _stack_abt - 0x400;
		_stack_svc = _stack_und - 0x400;
		_stack_sys = _stack_svc - 0x400;
	}

	/DISCARD/ : { *(.eh_frame) *(.ARM.exidx*) *(.ARM.extab*) *(.interp) *(.noinit*) *(.signature) }
}

PROVIDE(start = _start);
PROVIDE(boot_entry = _start);

ASSERT(_stack_irq <= 0x700000, "Recovery must fit into the 8 MiB SDRAM window of the bootcore above 0x100000")
ASSERT(SIZEOF(.sram) == 0, "Recovery is relocatable and cannot place code or data in internal SRAM")
ASSERT(SIZEOF(.tcm) == 0, "Recovery is relocatable and cannot place code or data in TCM")
