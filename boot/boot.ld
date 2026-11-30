ENTRY(_start)

SECTIONS {
	. = 0x00082000;
	.text : { *(.text) }
	.signature : { *(.signature) }
}
