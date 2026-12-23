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
