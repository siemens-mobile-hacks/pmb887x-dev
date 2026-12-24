#include "snippet.inc"

	/* a2 = address, a3 = value to store, result in a4 */
	snippet load32
	l32i a4, a2, 0
	snippet_end load32

	snippet load16
	l16ui a4, a2, 0
	snippet_end load16

	snippet load16_signed
	l16si a4, a2, 0
	snippet_end load16_signed

	snippet load8
	l8ui a4, a2, 0
	snippet_end load8

	snippet store32
	s32i a3, a2, 0
	memw
	snippet_end store32

	snippet store16
	s16i a3, a2, 0
	memw
	snippet_end store16

	snippet store8
	s8i a3, a2, 0
	memw
	snippet_end store8

	snippet call
	callx0 a2
	snippet_end call

	/* Called through every window. */
	snippet return_5a
	movi.n a4, 0x5A
	ret.n
	snippet_end return_5a

	/* Called at every position around a page boundary. */
	snippet return_5a_wide
	movi a4, 0x5A
	ret
	snippet_end return_5a_wide
