#include "state-layout.h"
#include "cached-alias.inc"
#include "hifi.inc"

/*
 * Loads the complete core state from a record, enters the program with rfi 4 and stores the complete state at
 * the first vector it reaches. Level 4 has no interrupt, so EPC4, EPS4 and the EXCSAVE registers are free.
 */

	.macro state_vector offset
	.org \offset
	wsr a0, excsave1
	rsil a0, 15
	wsr a0, excsave3
	movi a0, \offset
	j save
	.endm

	.macro load_special register, offset
	l32i a2, a1, \offset
	wsr a2, \register
	.endm

	.macro save_special register, offset
	rsr a1, \register
	s32i a1, a0, \offset
	.endm

	.macro load_hifi number
	l32i a4, a3, 0
	wur_hifi 4, \number
	addi a3, a3, 4
	.endm

	.macro save_hifi number
	rur_hifi 4, \number
	s32i a4, a3, 0
	addi a3, a3, 4
	.endm

	.macro for_each_ar operation:vararg
	.irp number, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
	\operation \number
	.endr
	.endm

	.macro load_low_ar number
	l32i a\number, a0, DSP_STATE_AR + \number * 4
	.endm

	.macro load_high_ar number
	l32i a\number, a0, DSP_STATE_AR + 64 + \number * 4
	.endm

	.macro save_low_ar number
	s32i a\number, a0, DSP_STATE_AR + \number * 4
	.endm

	.macro save_high_ar number
	s32i a\number, a0, DSP_STATE_AR + 64 + \number * 4
	.endm

	.text
	.begin no-transform

	state_vector DSP_STATE_OVERFLOW4
	state_vector DSP_STATE_UNDERFLOW4
	state_vector DSP_STATE_OVERFLOW8
	state_vector DSP_STATE_UNDERFLOW8
	state_vector DSP_STATE_OVERFLOW12
	state_vector DSP_STATE_UNDERFLOW12

	.org 0x180
	j start

	state_vector DSP_STATE_LEVEL2
	state_vector DSP_STATE_DEBUG
	state_vector DSP_STATE_NMI
	state_vector DSP_STATE_USER
	state_vector DSP_STATE_KERNEL
	state_vector DSP_STATE_DOUBLE

	.org DSP_STATE_LITERALS
context_literal:
	.word DSP_CW1_BASE + DSP_STATE_CONTEXT
alias_literal:
	.word cached_code - DSP_ALIAS_OFFSET
save_literal:
	.word save_cached - DSP_ALIAS_OFFSET

	.org DSP_STATE_START
start:
	movi a2, DSP_PS_MONITOR + DSP_PS_EXCM
	wsr a2, ps
	rsync
	movi a2, 0
	wsr a2, intenable
	cached_alias_enable alias_literal, DSP_STATE_CODE_LINES
	l32r a0, context_literal
	movi a2, 1
	s32i a2, a0, DSP_STATE_BOOTS
	memw
	l32r a2, alias_literal
	jx a2

save:
	wsr a0, excsave2
	l32r a0, save_literal
	jx a0

	.balign DSP_CACHE_LINE_BYTES, 0
cached_code:
idle:
	l32r a0, context_literal
	wait_request DSP_STATE_REQUEST, DSP_STATE_DONE

record_next:
	l32r a0, context_literal
	l32i a2, a0, DSP_STATE_COUNT
	bnez a2, record_load
	l32i a2, a0, DSP_STATE_REQUEST
	memw
	s32i a2, a0, DSP_STATE_DONE
	memw
	j idle

record_load:
	addi a2, a2, -1
	s32i a2, a0, DSP_STATE_COUNT
	l32i a1, a0, DSP_STATE_RECORD
	l32i a2, a1, DSP_STATE_USE_HIFI
	beqz a2, 1f
	movi a3, DSP_STATE_HIFI
	add a3, a3, a1
	for_each_hifi_register load_hifi
1:
	movi a2, -1
	wsr a2, intclear
	load_special sar, DSP_STATE_SAR
	load_special lbeg, DSP_STATE_LBEG
	load_special lend, DSP_STATE_LEND
	load_special lcount, DSP_STATE_LCOUNT
	load_special eps4, DSP_STATE_PS
	load_special epc4, DSP_STATE_PC
	load_special epc1, DSP_STATE_EPC1
	load_special epc2, DSP_STATE_EPC2
	load_special epc3, DSP_STATE_EPC3
	load_special eps2, DSP_STATE_EPS2
	load_special eps3, DSP_STATE_EPS3
	load_special depc, DSP_STATE_DEPC
	load_special exccause, DSP_STATE_EXCCAUSE
	load_special excvaddr, DSP_STATE_EXCVADDR
	load_special intenable, DSP_STATE_INTENABLE
	load_special intset, DSP_STATE_INTERRUPT
	load_special ibreaka0, DSP_STATE_IBREAKA0
	load_special ibreaka1, DSP_STATE_IBREAKA1
	load_special ibreakenable, DSP_STATE_IBREAKENABLE
	load_special dbreaka0, DSP_STATE_DBREAKA0
	load_special dbreaka1, DSP_STATE_DBREAKA1
	load_special dbreakc0, DSP_STATE_DBREAKC0
	load_special dbreakc1, DSP_STATE_DBREAKC1
	load_special icount, DSP_STATE_ICOUNT
	load_special icountlevel, DSP_STATE_ICOUNTLEVEL
	wsr a1, excsave4
	l32i a2, a1, DSP_STATE_WINDOWSTART
	l32i a3, a1, DSP_STATE_WINDOWBASE
	wsr a2, windowstart
	wsr a3, windowbase
	isync

	rotw 4
	rsr a0, excsave4
	for_each_ar load_high_ar
	l32i a0, a0, DSP_STATE_AR + 64
	rotw 4
	rsr a0, excsave4
	l32i a1, a0, DSP_STATE_TIMER
	beqz a1, 1f
	rsr a2, ccount
	add a1, a1, a2
	wsr a1, ccompare0
	esync
1:
	for_each_ar load_low_ar
	l32i a0, a0, DSP_STATE_AR
	rfi 4

save_cached:
	rsr a0, excsave4
	for_each_ar save_low_ar
	rsr a1, excsave1
	s32i a1, a0, DSP_STATE_AR
	rotw 4
	wsr a0, excsave1
	rsr a0, excsave4
	for_each_ar save_high_ar
	rsr a1, excsave1
	s32i a1, a0, DSP_STATE_AR + 64
	save_special windowbase, DSP_STATE_WINDOWBASE
	addi a1, a1, 4
	extui a1, a1, 0, 3
	s32i a1, a0, DSP_STATE_WINDOWBASE
	save_special windowstart, DSP_STATE_WINDOWSTART
	save_special excsave2, DSP_STATE_PC
	save_special excsave3, DSP_STATE_PS
	save_special sar, DSP_STATE_SAR
	save_special lbeg, DSP_STATE_LBEG
	save_special lend, DSP_STATE_LEND
	save_special lcount, DSP_STATE_LCOUNT
	save_special epc1, DSP_STATE_EPC1
	save_special epc2, DSP_STATE_EPC2
	save_special epc3, DSP_STATE_EPC3
	save_special eps2, DSP_STATE_EPS2
	save_special eps3, DSP_STATE_EPS3
	save_special depc, DSP_STATE_DEPC
	save_special exccause, DSP_STATE_EXCCAUSE
	save_special excvaddr, DSP_STATE_EXCVADDR
	save_special intenable, DSP_STATE_INTENABLE
	save_special interrupt, DSP_STATE_INTERRUPT
	save_special ibreakenable, DSP_STATE_IBREAKENABLE
	save_special ibreaka0, DSP_STATE_IBREAKA0
	save_special ibreaka1, DSP_STATE_IBREAKA1
	save_special dbreakc0, DSP_STATE_DBREAKC0
	save_special dbreakc1, DSP_STATE_DBREAKC1
	save_special dbreaka0, DSP_STATE_DBREAKA0
	save_special dbreaka1, DSP_STATE_DBREAKA1
	save_special icount, DSP_STATE_ICOUNT
	save_special icountlevel, DSP_STATE_ICOUNTLEVEL
	save_special debugcause, DSP_STATE_DEBUGCAUSE
	l32i a2, a0, DSP_STATE_USE_HIFI
	beqz a2, 1f
	movi a3, DSP_STATE_HIFI
	add a3, a3, a0
	for_each_hifi_register save_hifi
1:
	movi a1, 0
	wsr a1, icountlevel
	wsr a1, ibreakenable
	wsr a1, dbreakc0
	wsr a1, dbreakc1
	wsr a1, intenable
	wsr a1, ccompare0
	movi a1, DSP_PS_MONITOR + DSP_PS_EXCM
	wsr a1, ps
	rsync
	movi a2, DSP_STATE_RECORD_BYTES
	add a2, a2, a0
	l32r a0, context_literal
	s32i a2, a0, DSP_STATE_RECORD
	memw
	j record_next
cached_code_end:
	.org DSP_STATE_CONTEXT
	.end no-transform
