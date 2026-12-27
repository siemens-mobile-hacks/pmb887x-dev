#include "snippet.inc"

#define CACHE_WAYS 4
#define DATA_WAY_BYTES 0x1000
#define CODE_WAY_BYTES 0x800

	/* The index instructions choose the way by address bits; clobbers a5. */
	.macro for_each_way instruction, way_bytes
	mov.n a5, a2
	.rept CACHE_WAYS
	\instruction a5, 0
	addmi a5, a5, \way_bytes
	.endr
	.endm

	/* a2 = region address, a3 = attribute; results: a4 = data attribute, a5 = instruction attribute read back */
	snippet region_set
	wdtlb a3, a2
	dsync
	witlb a3, a2
	isync
	rdtlb1 a4, a2
	ritlb1 a5, a2
	snippet_end region_set

	/* a2 = region address; results: a4, a5 = entries, a6, a7 = probes, a8, a9 = attributes after idtlb, iitlb */
	snippet region_probe
	rdtlb0 a4, a2
	ritlb0 a5, a2
	pdtlb a6, a2
	pitlb a7, a2
	idtlb a2
	dsync
	iitlb a2
	isync
	rdtlb1 a8, a2
	ritlb1 a9, a2
	snippet_end region_probe

	/* a2 = address, a3 = value; result in a4 */
	snippet load
	l32i a4, a2, 0
	snippet_end load

	snippet store
	s32i a3, a2, 0
	memw
	snippet_end store

	snippet store_and_write_back
	s32i a3, a2, 0
	dhwb a2, 0
	memw
	snippet_end store_and_write_back

	snippet store_and_write_back_index
	s32i a3, a2, 0
	for_each_way diwb, DATA_WAY_BYTES
	memw
	snippet_end store_and_write_back_index

	snippet store_and_flush
	s32i a3, a2, 0
	dhwbi a2, 0
	memw
	snippet_end store_and_flush

	snippet store_and_flush_index
	s32i a3, a2, 0
	for_each_way diwbi, DATA_WAY_BYTES
	memw
	snippet_end store_and_flush_index

	snippet invalidate_and_load
	dhi a2, 0
	dsync
	l32i a4, a2, 0
	snippet_end invalidate_and_load

	snippet invalidate_index_and_load
	for_each_way dii, DATA_WAY_BYTES
	dsync
	l32i a4, a2, 0
	snippet_end invalidate_index_and_load

	snippet unlock_and_load
	dhu a2, 0
	ihu a2, 0
	for_each_way diu, DATA_WAY_BYTES
	for_each_way iiu, CODE_WAY_BYTES
	l32i a4, a2, 0
	snippet_end unlock_and_load

	.irp instruction, dpfr, dpfw, dpfro, dpfwo, ipf
	snippet \instruction\()_and_load
	dhi a2, 0
	dsync
	\instruction a2, 0
	l32i a4, a2, 0
	snippet_end \instruction\()_and_load
	.endr

	/* a3 = value stored to the locked line; result: a4 = the word before it */
	snippet lock_load_and_store
	for_each_way diu, DATA_WAY_BYTES
	for_each_way dii, DATA_WAY_BYTES
	dsync
	dpfl a2, 0
	l32i a4, a2, 0
	s32i a3, a2, 0
	dhwb a2, 0
	memw
	dhu a2, 0
	snippet_end lock_load_and_store

	/* Measured: ipfl loads the line rotated by 8 bytes, so it is unlocked and dropped before the call. */
	snippet lock_unlock_and_call
	for_each_way iiu, CODE_WAY_BYTES
	for_each_way iii, CODE_WAY_BYTES
	isync
	ipfl a2, 0
	isync
	ihu a2, 0
	ihi a2, 0
	isync
	callx0 a2
	snippet_end lock_unlock_and_call

	snippet call
	callx0 a2
	snippet_end call

	snippet invalidate_and_call
	ihi a2, 0
	isync
	callx0 a2
	snippet_end invalidate_and_call

	snippet invalidate_index_and_call
	for_each_way iii, CODE_WAY_BYTES
	isync
	callx0 a2
	snippet_end invalidate_index_and_call

	/* The DSP writes the code itself: a2 = address, a3 = first word of the function */
	snippet store_code_and_call
	s32i a3, a2, 0
	dhwb a2, 0
	memw
	ihi a2, 0
	isync
	callx0 a2
	snippet_end store_code_and_call

	/* Functions called through the tested region. */
	snippet return_5a
	movi.n a4, 0x5A
	ret.n
	snippet_end return_5a

	snippet return_33
	movi.n a4, 0x33
	ret.n
	snippet_end return_33

	/* a2 = first address, a3 = number of loads, a5 = distance between them */
	snippet load_lines
1:
	l32i a4, a2, 0
	add a2, a2, a5
	addi a3, a3, -1
	bnez a3, 1b
	snippet_end load_lines

	snippet prefetch_and_lock
	dpfl a2, 0
	memw
	snippet_end prefetch_and_lock

	snippet unlock
	dhu a2, 0
	memw
	snippet_end unlock

	snippet invalidate
	dhi a2, 0
	dsync
	snippet_end invalidate

	/* a2 = first function, a3 = number of calls, a5 = distance between the functions */
	snippet call_lines
1:
	callx0 a2
	add a2, a2, a5
	addi a3, a3, -1
	bnez a3, 1b
	snippet_end call_lines

	snippet invalidate_code
	ihi a2, 0
	isync
	snippet_end invalidate_code
