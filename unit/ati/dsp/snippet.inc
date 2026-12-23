#include "monitor-layout.h"

#define PS_WOE_SHIFT 18

/* One code fragment for the monitor slot; build_images.pl turns it into DSP_CODE_<NAME>. */
	.macro snippet name
	.balign 4, 0
	.global \name
\name:
	.endm

	.macro snippet_end name
	.global \name\()_end
\name\()_end:
	.endm

	/* Clobbers a4. */
	.macro windows_enable
	movi a4, 1 << (PS_WOE_SHIFT - 16)
	slli a4, a4, 16
	addi a4, a4, DSP_PS_MONITOR
	wsr a4, ps
	rsync
	.endm

	.text
