#include "snippet.inc"

	/* a2 = function, a3 = address to patch, a5 = new word, results in a6 (before), a7 (patched) and a4 (restored) */
	snippet call_patch_restore
	l32i a8, a3, 0
	movi a4, 0
	callx0 a2
	mov a6, a4
	s32i a5, a3, 0
	memw
	isync
	movi a4, 0
	callx0 a2
	mov a7, a4
	s32i a8, a3, 0
	memw
	isync
	movi a4, 0
	callx0 a2
	snippet_end call_patch_restore

	/* a3 = address to patch, a5 = new word */
	snippet patch
	s32i a5, a3, 0
	memw
	snippet_end patch

	/* a2 = function, result in a4 */
	snippet call_sum
	movi a4, 0
	callx0 a2
	snippet_end call_sum

	/* The fifth addition covers the bytes 14 to 16. */
	snippet sum
	nop.n
	.rept 9
	addi a4, a4, 1
	.endr
	ret
	snippet_end sum
