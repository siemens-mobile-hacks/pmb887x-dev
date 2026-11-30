ENTRY(apoxi_app_run)

PHDRS {
	image PT_LOAD FLAGS(5);
	dynamic PT_DYNAMIC FLAGS(4);
	io PT_LOAD FLAGS(6);
	stack PT_GNU_STACK FLAGS(6);
}

SECTIONS {
	. = 0;
	.text : {
		KEEP(*(.text.apoxi_app_run))
		*(.text .text.*)
		*(.rodata .rodata.*)
	} :image

	.hash : { *(.hash) } :image
	.gnu.hash : { *(.gnu.hash) } :image
	.dynsym : { *(.dynsym) } :image
	.dynstr : { *(.dynstr) } :image
	.dynamic : { *(.dynamic) } :image :dynamic
	.rel.dyn : { *(.rel.dyn .rel.*) } :image
	.data.rel.ro : { *(.data.rel.ro .data.rel.ro.*) } :image
	.got : {
		*(.got .got.* .igot.plt)
		. = ALIGN(4);
	} :image
	.irq_entry : {
		*(.irq_entry)
	} :image

	.app_io (NOLOAD) : {
		*(.app_io)
	} :io
	.irq_stack (NOLOAD) : {
		*(.irq_stack)
	} :io
	.bss (NOLOAD) : {
		*(.bss .bss.* COMMON)
	} :io

	.runtime : {
		*(.data .data.*)
		*(.plt .plt.* .rela.*)
	} :NONE

	/DISCARD/ : {
		*(.ARM.exidx* .ARM.extab*)
	}

	ASSERT(apoxi_app_run == 0, "Application entry must be at image offset zero")
	ASSERT(ADDR(.app_io) == ADDR(.irq_entry) + SIZEOF(.irq_entry), "Application I/O must immediately follow the load image")
	ASSERT(SIZEOF(.runtime) == 0, "Application contains unsupported runtime sections")
}
