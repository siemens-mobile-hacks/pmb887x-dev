#include "monitor-layout.h"
#include "cached-alias.inc"
#include "hifi.inc"

	.macro window_event amount
	rsr a0, excsave2
	addi a0, a0, \amount
	wsr a0, excsave2
	.endm

	.macro window_underflow_event
	rsr a0, excsave2
	addmi a0, a0, DSP_WINDOW_UNDERFLOW_EVENT
	wsr a0, excsave2
	.endm

	.macro exception_vector offset, vector
	.org \offset
	wsr a0, excsave1
	movi a0, \vector
	j record_save
	.endm

	.macro save_special register, offset
	rsr a2, \register
	s32i a2, a1, \offset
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

	.text
	.begin no-transform

	.org 0x000
	s32e a0, a5, -16
	s32e a1, a5, -12
	s32e a2, a5, -8
	s32e a3, a5, -4
	window_event 1
	rfwo

	.org 0x040
	window_underflow_event
	l32e a0, a5, -16
	l32e a1, a5, -12
	l32e a2, a5, -8
	l32e a3, a5, -4
	rfwu

	.org 0x080
	s32e a0, a9, -16
	l32e a0, a1, -12
	s32e a1, a9, -12
	s32e a2, a9, -8
	s32e a3, a9, -4
	s32e a4, a0, -32
	s32e a5, a0, -28
	s32e a6, a0, -24
	s32e a7, a0, -20
	window_event 1
	rfwo

	.org 0x0C0
	window_underflow_event
	l32e a1, a9, -12
	l32e a0, a9, -16
	l32e a7, a1, -12
	l32e a2, a9, -8
	l32e a4, a7, -32
	l32e a3, a9, -4
	l32e a5, a7, -28
	l32e a6, a7, -24
	l32e a7, a7, -20
	rfwu

	.org 0x100
	s32e a0, a13, -16
	l32e a0, a1, -12
	s32e a1, a13, -12
	s32e a2, a13, -8
	s32e a3, a13, -4
	s32e a4, a0, -48
	s32e a5, a0, -44
	s32e a6, a0, -40
	s32e a7, a0, -36
	s32e a8, a0, -32
	s32e a9, a0, -28
	s32e a10, a0, -24
	s32e a11, a0, -20
	window_event 1
	rfwo

	.org 0x140
	window_underflow_event
	l32e a1, a13, -12
	l32e a0, a13, -16
	l32e a11, a1, -12
	l32e a2, a13, -8
	l32e a4, a11, -48
	l32e a8, a11, -32
	l32e a3, a13, -4
	l32e a5, a11, -44
	l32e a6, a11, -40
	l32e a7, a11, -36
	l32e a9, a11, -28
	l32e a10, a11, -24
	l32e a11, a11, -20
	rfwu

	.org 0x180
	j start

	exception_vector 0x580, DSP_VECTOR_LEVEL2
	exception_vector 0x590, DSP_VECTOR_DEBUG
	exception_vector 0x5A0, DSP_VECTOR_NMI
	exception_vector 0x5B0, DSP_VECTOR_USER
	exception_vector 0x5D0, DSP_VECTOR_KERNEL
	exception_vector 0x610, DSP_VECTOR_DOUBLE

	.org DSP_MONITOR_LITERALS
record_next_literal:
	.word record_next
slot_literal:
	.word DSP_CW1_BASE + DSP_MONITOR_SLOT
context_literal:
	.word DSP_CW1_BASE + DSP_MONITOR_CONTEXT
boot_state_literal:
	.word DSP_CW1_BASE + DSP_MONITOR_BOOT_STATE
region_literal:
	.word 0x20000000
idle_alias_literal:
	.word idle_cached - DSP_ALIAS_OFFSET

	/* Measured: the data cache locks are random after a power loss and survive a reset of the core. */
	.macro caches_clear
	movi a2, 0
	movi a3, DSP_DATA_CACHE_BYTES / DSP_CACHE_LINE_BYTES
9:
	diu a2, 0
	dii a2, 0
	iiu a2, 0
	iii a2, 0
	addi a2, a2, DSP_CACHE_LINE_BYTES
	addi a3, a3, -1
	bnez a3, 9b
	dsync
	isync
	.endm

	.org DSP_MONITOR_START
start:
	l32r a1, boot_state_literal
	save_special ps, DSP_BOOT_PS
	save_special windowbase, DSP_BOOT_WINDOWBASE
	save_special lcount, DSP_BOOT_LCOUNT
	save_special intenable, DSP_BOOT_INTENABLE
	save_special interrupt, DSP_BOOT_INTERRUPT
	save_special icountlevel, DSP_BOOT_ICOUNTLEVEL
	save_special ibreakenable, DSP_BOOT_IBREAKENABLE
	save_special prid, DSP_BOOT_PRID

	movi a3, 0
	movi a4, 8
	l32r a5, region_literal
save_region:
	rdtlb1 a2, a3
	s32i a2, a1, DSP_BOOT_DTLB
	ritlb1 a2, a3
	s32i a2, a1, DSP_BOOT_ITLB
	add a3, a3, a5
	addi a1, a1, 4
	addi a4, a4, -1
	bnez a4, save_region

	movi a2, 0
	wsr a2, intenable
	movi a2, DSP_PS_MONITOR
	wsr a2, ps
	rsync
	movi a2, 1
	wsr a2, windowstart
	rsync

	l32r a0, context_literal
	l32i a2, a0, DSP_CONTEXT_BOOTS
	addi a2, a2, 1
	s32i a2, a0, DSP_CONTEXT_BOOTS
	memw
	caches_clear

	cached_alias_enable idle_alias_literal, 2
idle:
	l32r a2, idle_alias_literal
	jx a2
idle_cached:
	l32r a0, context_literal
	wait_request DSP_CONTEXT_REQUEST, DSP_CONTEXT_DONE
	l32r a2, record_next_literal
	jx a2

record_next:
	l32r a0, context_literal
	l32i a2, a0, DSP_CONTEXT_COUNT
	beqz a2, request_done
	addi a2, a2, -1
	s32i a2, a0, DSP_CONTEXT_COUNT
	l32i a1, a0, DSP_CONTEXT_INPUT
	addmi a2, a1, DSP_RECORD_BYTES
	s32i a2, a0, DSP_CONTEXT_INPUT
	l32i a2, a1, DSP_RECORD_SAR
	wsr a2, sar
	l32i a2, a0, DSP_CONTEXT_USE_HIFI
	beqz a2, record_load
	addi a3, a1, DSP_RECORD_HIFI
	for_each_hifi_register load_hifi
	l32i a2, a1, DSP_RECORD_CODE
	beqz a2, record_load
	l32r a3, slot_literal
	s32i a2, a3, 0
	memw

record_load:
	movi a2, 0
	wsr a2, excsave2
	isync
	rsr a2, ccount
	s32i a2, a0, DSP_CONTEXT_CCOUNT_START
	memw
	.irp number, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
	l32i a\number, a1, DSP_RECORD_AR + \number * 4
	.endr
	l32i a0, a1, DSP_RECORD_AR
	l32i a1, a1, DSP_RECORD_AR + 4
	j slot

slot_end:
	wsr a0, excsave1
	movi a0, DSP_VECTOR_NONE
record_save:
	wsr a0, excsave4
	rsr a0, ccount
	wsr a0, excsave3
	rsr a0, ps
	wsr a0, eps4
	movi a0, DSP_PS_MONITOR
	wsr a0, ps
	rsync
	l32r a0, context_literal
	s32i a1, a0, DSP_CONTEXT_SAVED_A1
	l32i a1, a0, DSP_CONTEXT_OUTPUT
	.irp number, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
	s32i a\number, a1, DSP_RECORD_AR + \number * 4
	.endr
	l32i a2, a0, DSP_CONTEXT_SAVED_A1
	s32i a2, a1, DSP_RECORD_AR + 4
	save_special excsave1, DSP_RECORD_AR
	save_special sar, DSP_RECORD_SAR
	save_special excsave4, DSP_RECORD_VECTOR
	save_special exccause, DSP_RECORD_CAUSE
	save_special excvaddr, DSP_RECORD_EXCVADDR
	save_special epc1, DSP_RECORD_EPC1
	save_special epc2, DSP_RECORD_EPC2
	save_special depc, DSP_RECORD_DEPC
	save_special eps4, DSP_RECORD_PS
	save_special lcount, DSP_RECORD_LCOUNT
	save_special windowbase, DSP_RECORD_WINDOWBASE
	save_special windowstart, DSP_RECORD_WINDOWSTART
	save_special excsave2, DSP_RECORD_WINDOW_EVENTS
	save_special interrupt, DSP_RECORD_INTERRUPT
	save_special epc3, DSP_RECORD_EPC3
	save_special debugcause, DSP_RECORD_DEBUGCAUSE
	rsr a2, excsave3
	l32i a3, a0, DSP_CONTEXT_CCOUNT_START
	sub a2, a2, a3
	s32i a2, a1, DSP_RECORD_CYCLES
	l32i a2, a0, DSP_CONTEXT_USE_HIFI
	beqz a2, record_finish
	addi a3, a1, DSP_RECORD_HIFI
	for_each_hifi_register save_hifi

record_finish:
	addmi a1, a1, DSP_RECORD_BYTES
	s32i a1, a0, DSP_CONTEXT_OUTPUT
	memw
	movi a2, 0
	wsr a2, intenable
	wsr a2, lcount
	wsr a2, windowbase
	rsync
	movi a2, 1
	wsr a2, windowstart
	rsync
	j record_next

request_done:
	l32i a2, a0, DSP_CONTEXT_REQUEST
	memw
	s32i a2, a0, DSP_CONTEXT_DONE
	memw
	j idle

	.org DSP_MONITOR_SLOT
slot:
	.org DSP_MONITOR_SLOT_END
	j slot_end
	.end no-transform
