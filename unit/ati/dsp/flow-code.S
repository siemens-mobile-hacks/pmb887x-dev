#include "monitor-layout.h"
#include "snippet.inc"

#define PS_WOE_SHIFT 18
#define FRAME_BYTES 48
#define CALLER_FRAME_BYTES 64

	/* Clobbers a4. */
	.macro windows_enable
	movi a4, 1 << (PS_WOE_SHIFT - 16)
	slli a4, a4, 16
	addi a4, a4, DSP_PS_MONITOR
	wsr a4, ps
	rsync
	.endm

	/*
	 * a1 = stack, a2 = depth, a3 = address of the function at offset 4; result: a4 = 1 + 2 + ... + depth.
	 * first and second are a2 and a3 of the callee.
	 */
	.macro recursion_snippet name, first, second, instruction, target
	snippet \name
	j 4f
	.balign 4, 0
\name\()_function:
	entry a1, FRAME_BYTES
	beqz a2, 3f
	addi a\first, a2, -1
	or a\second, a3, a3
	\instruction \target
	add a2, a2, a\first
3:
	retw
4:
	windows_enable
	addi a5, a1, CALLER_FRAME_BYTES
	addi a6, a1, -16
	s32i a5, a6, 4
	or a\first, a2, a2
	or a\second, a3, a3
	\instruction \target
	or a4, a\first, a\first
	snippet_end \name
	.endm

	recursion_snippet recursion4, 6, 7, call4, recursion4_function
	recursion_snippet recursion8, 10, 11, call8, recursion8_function
	recursion_snippet recursion12, 14, 15, call12, recursion12_function
	recursion_snippet recursion_register4, 6, 7, callx4, a3
	recursion_snippet recursion_register8, 10, 11, callx8, a3
	recursion_snippet recursion_register12, 14, 15, callx12, a3

	/* results: a4 = return address, a5 = a1 of the callee, a6 = WINDOWBASE, a7 = WINDOWSTART, a3 = PS in the callee */
	snippet entry_state
	windows_enable
	call8 2f
	or a4, a10, a10
	or a5, a11, a11
	or a6, a12, a12
	or a7, a13, a13
	or a3, a14, a14
	j 4f
	.balign 4, 0
2:
	entry a1, 32
	or a2, a0, a0
	or a3, a1, a1
	rsr a4, windowbase
	rsr a5, windowstart
	rsr a6, ps
	retw.n
4:
	snippet_end entry_state

	/* a1 = stack, a5 = change of a1; result: a4 = a1 of the callee after movsp */
	snippet move_stack
	windows_enable
	or a10, a5, a5
	call8 2f
	or a4, a10, a10
	j 4f
	.balign 4, 0
2:
	entry a1, 32
	add a3, a1, a2
	movsp a1, a3
	or a2, a1, a1
	retw.n
4:
	snippet_end move_stack

	/* a2 = value; result: a4 = the register four places up seen after rotw 1 */
	snippet rotate
	or a4, a2, a2
	rotw 1
	addi a0, a0, 1
	rotw -1
	snippet_end rotate

	/* a2 = count, a3 = PS; results: a4 = passes, a5 = LCOUNT, a6 = LEND - LBEG */
	.macro loop_case name, instruction
	snippet \name
	wsr a3, ps
	rsync
	movi a4, 0
	\instruction a2, 1f
	addi a4, a4, 1
	or a7, a4, a4
1:
	rsr a5, lcount
	rsr a6, lend
	rsr a7, lbeg
	sub a6, a6, a7
	snippet_end \name
	.endm

	loop_case loop_plain, loop
	loop_case loop_not_zero, loopnez
	loop_case loop_greater_zero, loopgtz

	/* a2 = count, a3 = pass that leaves the loop; results: a4 = passes, a5 = LCOUNT */
	snippet loop_break
	movi a4, 0
	movi a5, 0
	movi a7, 0
	loop a2, 1f
	addi a4, a4, 1
	beq a4, a3, 1f
	or a7, a4, a4
1:
	rsr a5, lcount
	snippet_end loop_break

	/* a2 = LCOUNT, a5 = LBEG, a6 = LEND; result: a4 = passes; the body is the last two instructions */
	snippet loop_registers
	movi a4, 0
	wsr a5, lbeg
	wsr a6, lend
	wsr a2, lcount
	isync
	nop.n
	addi a4, a4, 1
	or a7, a4, a4
	snippet_end loop_registers
