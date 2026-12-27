#include "snippet.inc"

	/* a2 = address, a3 = value */
	snippet jump_forever
1:
	j 1b
	snippet_end jump_forever

	snippet load_forever
1:
	l32i a4, a2, 0
	j 1b
	snippet_end load_forever

	snippet store_forever
1:
	s32i a3, a2, 0
	memw
	j 1b
	snippet_end store_forever

	/* a2 = semaphore, a3 = counter, a5 = passes */
	snippet count_locked
1:
	l32i a4, a2, 0
	bnez a4, 1b
	l32i a6, a3, 0
	addi a6, a6, 1
	s32i a6, a3, 0
	memw
	movi a7, 0
	s32i a7, a2, 0
	memw
	addi a5, a5, -1
	bnez a5, 1b
	snippet_end count_locked

	/* a3 = value */
	snippet increment_forever
1:
	addi a3, a3, 1
	j 1b
	snippet_end increment_forever
