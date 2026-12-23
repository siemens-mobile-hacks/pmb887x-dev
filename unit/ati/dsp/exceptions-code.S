#include "snippet.inc"

	/* Every case starts with "wsr a2, ps; rsync", so the tested instruction is at offset 6. */
	.macro exception_case name, instruction:vararg
	snippet \name
	wsr a2, ps
	rsync
	\instruction
	snippet_end \name
	.endm

	exception_case illegal, .byte 0x00, 0x00, 0x00
	exception_case illegal_narrow, .byte 0x6D, 0xF0
	exception_case absent_nop, .byte 0xF0, 0x20, 0x00
	exception_case absent_extw, .byte 0xD0, 0x20, 0x00
	exception_case absent_mul16u, mul16u a4, a4, a5
	exception_case absent_mull, mull a4, a4, a5
	exception_case absent_quou, quou a4, a4, a5
	exception_case absent_clamps, clamps a4, a4, 7
	exception_case absent_s32c1i, s32c1i a4, a5, 0
	exception_case absent_user_register, .byte 0xA0, 0x40, 0xE3
	exception_case syscall_request, syscall
	exception_case alloca_request, movsp a4, a5
	exception_case entry_without_woe, entry a1, 32
	exception_case break_wide, break 1, 2
	exception_case break_narrow, break.n 3

	/* a2 = PS, a3 = EPC1 before the exception */
	snippet illegal_with_epc1
	wsr a3, epc1
	wsr a2, ps
	rsync
	.byte 0x00, 0x00, 0x00
	snippet_end illegal_with_epc1

	/* a2 = PS, a3 = return address; result: a4 = PS after the return */
	.macro return_case name, address_register, level_ps_register, instruction
	snippet \name
	wsr a2, ps
	rsync
	wsr a3, \address_register
	.ifnc \level_ps_register, none
	wsr a5, \level_ps_register
	.endif
	esync
	\instruction
	movi a6, 1
	rsr a4, ps
	snippet_end \name
	.endm

	return_case return_rfe, epc1, none, rfe
	return_case return_rfde, depc, none, rfde
	return_case return_rfi2, epc2, eps2, "rfi 2"
	return_case return_rfi3, epc3, eps3, "rfi 3"
	return_case return_rfi4, epc4, eps4, "rfi 4"

	/* results: a4 = PS before, a5 = PS after */
	snippet set_level
	wsr a2, ps
	rsync
	rsil a4, 3
	rsr a5, ps
	snippet_end set_level
