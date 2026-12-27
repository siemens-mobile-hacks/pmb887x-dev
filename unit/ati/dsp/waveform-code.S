#include "snippet.inc"

#define CACHE_LINE_BYTES 64
#define SLOT_LINES 7
#define STEP_CLOCKS 32
#define SLED_OFFSET 320
#define SLED_PAGE 256
#define SLED_CLOCKS (STEP_CLOCKS + 2)
#define PHASE_SLED_OFFSET 144
#define PHASE_SLED_GAP_CLOCKS 7
#define PHASE_BITS 4

	/*
	 * a2 = slot in the cached alias, a3 = trigger register, a4 = trigger value, a5 = result, a6 = samples, a7 = delay
	 * of the last sample in clocks, a8 = clocks between two triggers, a15 = watched register. Starts the event anew
	 * for every sample, always at the same phase of a 16 clock divider, and reads the register one clock earlier each
	 * time, because only the longest delay runs all the code: it fills the code cache for the others. Every result is
	 * the clocks from the trigger to the read and the value.
	 * Measured: a loopnez without a pass takes one clock more than one with several passes, one with a single pass
	 * one clock less. The sled makes up for it.
	 */
	.balign CACHE_LINE_BYTES, 0
	snippet waveform_sample
	mov a9, a2
	movi a10, SLOT_LINES
1:
	ihi a9, 0
	addi a9, a9, CACHE_LINE_BYTES
	addi a10, a10, -1
	bnez a10, 1b
	isync
	addi a9, a2, CACHE_LINE_BYTES
	callx0 a9
	j waveform_return
	.balign CACHE_LINE_BYTES, 0
	srli a12, a7, 5
	extui a13, a7, 0, 5
	movi a14, SLED_CLOCKS - 1 + (SLED_OFFSET - SLED_PAGE) / 2
	sub a13, a14, a13
	addi a11, a13, 1
	moveqz a13, a11, a12
	addi a14, a12, -1
	addi a11, a13, -1
	moveqz a13, a11, a14
	slli a13, a13, 1
	addmi a14, a2, SLED_PAGE
	add a13, a13, a14
	rsr a10, ccount
2:
	rsr a11, ccount
	sub a11, a11, a10
	bltu a11, a8, 2b
	movi a14, PHASE_SLED_OFFSET
	add a14, a2, a14
	rsr a11, ccount
	extui a11, a11, 0, PHASE_BITS
	slli a11, a11, 1
	add a14, a14, a11
	jx a14
	.org waveform_sample + PHASE_SLED_OFFSET
	.rept 1 << PHASE_BITS
	nop.n
	.endr
	.rept PHASE_SLED_GAP_CLOCKS
	nop.n
	.endr
	rsr a10, ccount
	s32i a4, a3, 0
	nop.n
	loopnez a12, 3f
	.rept STEP_CLOCKS
	nop.n
	.endr
3:
	jx a13
	.org waveform_sample + SLED_OFFSET
	.rept SLED_CLOCKS
	nop.n
	.endr
	rsr a11, ccount
	l32i a14, a15, 0
	sub a11, a11, a10
	s32i a11, a5, 0
	s32i a14, a5, 4
	addi a5, a5, 8
	addi a7, a7, -1
	addi a6, a6, -1
	addi a9, a2, CACHE_LINE_BYTES
	beqz a6, 4f
	jx a9
4:
	ret
waveform_return:
	snippet_end waveform_sample

	/*
	 * a2 = watched register, a5 = result, a6 = samples. Reads a register that repeats its values. Every result is the
	 * clock count of the read and the value. The pause between two reads changes to reach every clock of the period.
	 */
	snippet waveform_fold
1:
	rsr a11, ccount
	l32i a14, a2, 0
	s32i a11, a5, 0
	s32i a14, a5, 4
	addi a5, a5, 8
	extui a7, a6, 0, 4
2:
	addi a7, a7, -1
	bgez a7, 2b
	addi a6, a6, -1
	bnez a6, 1b
	snippet_end waveform_fold

	/*
	 * a3 = trigger register, a4 = trigger value, a5 = result, a6 = longest result, a8 = clocks to watch, a12 = mask,
	 * a15 = watched register. Every result is the clocks from the trigger to a change of the masked value and that
	 * value.
	 */
	snippet waveform_edges
	l32i a13, a15, 0
	and a13, a13, a12
	rsr a10, ccount
	s32i a4, a3, 0
1:
	l32i a14, a15, 0
	and a14, a14, a12
	beq a14, a13, 2f
	mov a13, a14
	rsr a11, ccount
	sub a11, a11, a10
	s32i a11, a5, 0
	s32i a14, a5, 4
	addi a5, a5, 8
	addi a6, a6, -1
	beqz a6, 3f
2:
	rsr a11, ccount
	sub a11, a11, a10
	bltu a11, a8, 1b
3:
	snippet_end waveform_edges
