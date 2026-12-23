#include "snippet.inc"

	/* a2 = counter address */
	snippet count_forever
	movi a3, 0
1:
	addi a3, a3, 1
	s32i a3, a2, 0
	memw
	j 1b
	snippet_end count_forever
