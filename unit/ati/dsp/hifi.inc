/* User registers of the Tensilica HiFi Audio Engine; the dc233c assembler does not know them. */
	.macro wur_hifi reg, number
	.byte ((\reg) << 4), \number, 0xF3
	.endm

	.macro rur_hifi reg, number
	.byte (((\number) & 15) << 4), (((\reg) << 4) | ((\number) >> 4)), 0xE3
	.endm

	.macro for_each_hifi_register operation:vararg
	.irp number, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 16, 17, 18, 19, 20, 21, 22, 23
	\operation \number
	.endr
	.endm
