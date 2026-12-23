#include "cached-alias.inc"
#include "opcode-map-layout.h"
#include "state-layout.h"

/*
 * Bit n of the bitmap is set when encoding n runs without an exception. The state is in memory because a case may
 * change any AR register.
 */

	.text
	.begin no-transform

	.org 0x180
	j start

	.org DSP_MAP_LITERALS
context_literal:
	.word DSP_CW1_BASE + DSP_MAP_CONTEXT
slot_literal:
	.word DSP_CW1_BASE + DSP_MAP_SLOT
bitmap_literal:
	.word DSP_CW1_BASE + DSP_MAP_BITMAP
data_literal:
	.word DSP_MAP_DATA_ADDRESS
skip_literal:
	.word DSP_CW1_BASE + DSP_MAP_SKIP
alias_literal:
	.word cached_code - DSP_ALIAS_OFFSET
exception_literal:
	.word exception - DSP_ALIAS_OFFSET
executed_literal:
	.word executed - DSP_ALIAS_OFFSET

	.macro exception_vector offset
	.org \offset
	l32r a0, exception_literal
	jx a0
	.endm

	exception_vector DSP_STATE_USER
	exception_vector DSP_STATE_KERNEL
	exception_vector DSP_STATE_DOUBLE

	.org DSP_MONITOR_START
start:
	movi a2, DSP_PS_MONITOR
	wsr a2, ps
	rsync
	movi a2, 1
	wsr a2, windowstart
	rsync
	cached_alias_enable alias_literal, DSP_MAP_CODE_LINES
	l32r a2, alias_literal
	jx a2

	.balign DSP_CACHE_LINE_BYTES, 0
cached_code:
idle:
	l32r a0, context_literal
	wait_request DSP_MAP_REQUEST, DSP_MAP_DONE

next:
	l32r a0, context_literal
	l32i a2, a0, DSP_MAP_COUNT
	beqz a2, request_done
	l32i a4, a0, DSP_MAP_INDEX
	extui a3, a4, 5, 11
	l32r a2, skip_literal
	addx4 a3, a3, a2
	l32i a3, a3, 0
	ssr a4
	srl a3, a3
	movi a4, 0
	bbsi a3, 0, advance
	l32i a2, a0, DSP_MAP_ENCODING
	l32i a3, a0, DSP_MAP_PADDING
	or a2, a2, a3
	l32r a3, slot_literal
	s32i a2, a3, 0
	memw
	movi a4, 0
	wsr a4, sar
	l32r a2, slot_literal
	wsr a2, epc1
	movi a2, DSP_PS_MONITOR + DSP_PS_EXCM
	wsr a2, ps
	rsync
	l32r a0, data_literal
	.irp number, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
	mov.n a\number, a0
	.endr
	isync
	rfe

exception:
	l32r a0, context_literal
	rsr a4, exccause
	ssl a4
	movi a5, 1
	sll a5, a5
	l32i a4, a0, DSP_MAP_CAUSES
	or a4, a4, a5
	s32i a4, a0, DSP_MAP_CAUSES
	movi a4, 0
	j advance
executed:
	movi a4, 1
advance:
	movi a2, DSP_PS_MONITOR
	wsr a2, ps
	rsync
	l32r a0, context_literal
	l32i a5, a0, DSP_MAP_INDEX
	ssl a5
	sll a4, a4
	l32i a3, a0, DSP_MAP_WORD
	or a3, a3, a4
	extui a6, a5, 5, 11
	l32r a7, bitmap_literal
	addx4 a7, a6, a7
	s32i a3, a7, 0
	addi a5, a5, 1
	s32i a5, a0, DSP_MAP_INDEX
	extui a6, a5, 0, 5
	bnez a6, 1f
	movi a3, 0
1:
	s32i a3, a0, DSP_MAP_WORD
	l32i a2, a0, DSP_MAP_ENCODING
	addi a2, a2, DSP_MAP_ENCODING_STEP
	s32i a2, a0, DSP_MAP_ENCODING
	l32i a2, a0, DSP_MAP_COUNT
	addi a2, a2, -1
	s32i a2, a0, DSP_MAP_COUNT
	j next

request_done:
	l32i a2, a0, DSP_MAP_REQUEST
	memw
	s32i a2, a0, DSP_MAP_DONE
	memw
	j idle

	.org DSP_MAP_SLOT
slot:
	.space 8
	l32r a0, executed_literal
	jx a0
	.end no-transform
