#include "monitor-layout.h"
#include "snippet.inc"

#define SLOT_LINES 4
#define CACHE_LINE_BYTES 64
#define ITERATIONS 64

	.macro hifi code
	.byte (\code) & 0xFF, ((\code) >> 8) & 0xFF, ((\code) >> 16) & 0xFF
	.endm

	/*
	 * a2 = slot in the cached alias, a9 = operand address; result in a4 = cycles of ITERATIONS passes.
	 * The first round fills the instruction cache, the second one is measured.
	 */
	.macro timed_loop name
	.balign CACHE_LINE_BYTES, 0
	snippet \name
	mov a5, a2
	movi a6, SLOT_LINES
\name\()_lines:
	ihi a5, 0
	addi a5, a5, CACHE_LINE_BYTES
	addi a6, a6, -1
	bnez a6, \name\()_lines
	isync
	addi a5, a2, CACHE_LINE_BYTES
	callx0 a5
	j \name\()_return
	.balign CACHE_LINE_BYTES, 0
	movi a11, 0
	movi a8, 2
\name\()_round:
	movi a10, ITERATIONS
	nop.n
	rsr a5, ccount
	loop a10, \name\()_loop_end
	.endm

	.macro timed_loop_end name
\name\()_loop_end:
	rsr a4, ccount
	sub a4, a4, a5
	addi a8, a8, -1
	bnez a8, \name\()_round
	ret
\name\()_return:
	snippet_end \name
	.endm

	timed_loop add
	.rept 8
	add a11, a11, a10
	.endr
	timed_loop_end add

	timed_loop jump
	.rept 4
	j 1f
	mov a14, a14
1:
	.endr
	mov a14, a14
	timed_loop_end jump

	timed_loop branch_not_taken
	.rept 8
	bnez a11, 2f
	.endr
2:
	mov a14, a14
	timed_loop_end branch_not_taken

	timed_loop branch_taken
	.rept 4
	beqz a11, 3f
	mov a14, a14
3:
	.endr
	mov a14, a14
	timed_loop_end branch_taken

	timed_loop load
	l32i a12, a9, 0
	add a11, a11, a12
	timed_loop_end load

	timed_loop load_twice
	l32i a12, a9, 0
	l32i a13, a9, 4
	add a11, a12, a13
	timed_loop_end load_twice

	timed_loop store
	s32i a11, a9, 0
	mov a14, a14
	timed_loop_end store

	timed_loop hifi_add
	.rept 8
	hifi 0x370000 /* C1_L = D0_L + C0_L */
	.endr
	timed_loop_end hifi_add

	timed_loop hifi_mac_unused_load
	.rept 8
	hifi 0xE80913 /* ACC += D0_H * C0_H, the load at a9 is dropped */
	.endr
	timed_loop_end hifi_mac_unused_load

	timed_loop hifi_shift
	.rept 8
	hifi 0x561000 /* C0_L = D0_L << 4 */
	.endr
	timed_loop_end hifi_shift

	timed_loop hifi_mac_load
	hifi 0xC80963 /* ACC += D0_H * C0_H, C0_L is loaded from a9 */
	mov a14, a14
	timed_loop_end hifi_mac_load

	timed_loop hifi_bit
	.rept 8
	hifi 0x360C00 /* a12 = the next bit of the stream */
	.endr
	timed_loop_end hifi_bit

	snippet cycle_count
	rsr a4, ccount
	snippet_end cycle_count
