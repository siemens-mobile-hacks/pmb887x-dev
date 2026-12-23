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

	.text
