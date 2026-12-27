#include "monitor-layout.h"

#define DSP_ALIAS_OFFSET DSP_CW1_BASE
#define DSP_ALIAS_CACHED 1
#define DSP_CACHE_LINE_BYTES 64
#define DSP_DATA_CACHE_BYTES 0x4000
#define DSP_IDLE_DELAY 32

/*
 * Region 0 shows the same memory as the code window. Code that runs through it with a cached attribute
 * leaves the memory bus to the host.
 */
	.macro cached_alias_enable first_literal, lines
	l32r a2, \first_literal
	movi a3, \lines
9:
	ihi a2, 0
	addi a2, a2, DSP_CACHE_LINE_BYTES
	addi a3, a3, -1
	bnez a3, 9b
	movi a2, 0
	movi a3, DSP_ALIAS_CACHED
	witlb a3, a2
	isync
	.endm

	.macro wait_request request, done
8:
	movi a2, DSP_IDLE_DELAY
9:
	addi a2, a2, -1
	bnez a2, 9b
	l32i a2, a0, \request
	l32i a3, a0, \done
	beq a2, a3, 8b
	.endm
