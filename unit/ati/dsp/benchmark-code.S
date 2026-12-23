#include "snippet.inc"

#define SLOT_LINES 8
#define CACHE_LINE_BYTES 64
#define FRAME_BYTES 48
#define CALLER_FRAME_BYTES 64

	.macro hifi_mac immediate, operands, step
	.byte (((\step) << 4) | 3), (((\operands) << 4) | 9), \immediate
	.endm

	/* a2 = slot in the cached alias; the kernel runs there and returns with ret. */
	.macro kernel name
	.balign CACHE_LINE_BYTES, 0
	snippet \name
	mov a14, a2
	movi a15, SLOT_LINES
\name\()_lines:
	ihi a14, 0
	addi a14, a14, CACHE_LINE_BYTES
	addi a15, a15, -1
	bnez a15, \name\()_lines
	isync
	addi a14, a2, CACHE_LINE_BYTES
	callx0 a14
	j \name\()_return
	.balign CACHE_LINE_BYTES, 0
	.endm

	.macro kernel_end name
	ret
	.balign 4, 0
\name\()_return:
	snippet_end \name
	.endm

	/* a3 = passes, a5 = data, a6 = bytes, a7 = reversed CRC-32 polynomial; result: a4 = CRC of the last pass. */
	kernel crc32
crc32_pass:
	movi a4, -1
	mov a8, a5
	mov a9, a6
crc32_byte:
	l8ui a10, a8, 0
	addi a8, a8, 1
	xor a4, a4, a10
	movi a11, 8
	loop a11, crc32_bits_end
	extui a12, a4, 0, 1
	srli a4, a4, 1
	xor a13, a4, a7
	movnez a4, a13, a12
crc32_bits_end:
	addi a9, a9, -1
	bnez a9, crc32_byte
	addi a3, a3, -1
	bnez a3, crc32_pass
	movi a10, -1
	xor a4, a4, a10
	kernel_end crc32

	/* a1 = stack, a3 = n; result: a4 = Fibonacci number n. */
	kernel fibonacci
	windows_enable
	addi a5, a1, CALLER_FRAME_BYTES
	addi a6, a1, -16
	s32i a5, a6, 4
	mov a10, a3
	call8 fibonacci_function
	mov a4, a10
	ret
	.balign 4, 0
fibonacci_function:
	entry a1, FRAME_BYTES
	blti a2, 2, fibonacci_leaf
	addi a10, a2, -1
	call8 fibonacci_function
	mov a3, a10
	addi a10, a2, -2
	call8 fibonacci_function
	add a2, a3, a10
fibonacci_leaf:
	retw
	kernel_end fibonacci

	/* a3 = passes, a5 = data, a6 = groups of four items; the result is in ACC. */
	kernel hifi_mac_sum
hifi_mac_sum_pass:
	nop.n
	mov a9, a5
	loop a6, mac_group_end
	hifi_mac 0xEE, 1, 1 /* ACC += D0_L * C0_L */
	hifi_mac 0xAE, 0, 10 /* ACC += D0_H * C0_H, D1 is loaded from a9, a9 += 4 */
	hifi_mac 0xEE, 3, 1 /* ACC += D1_L * C1_L */
	hifi_mac 0x8E, 2, 10 /* ACC += D1_H * C1_H, D0 is loaded from a9, a9 += 4 */
mac_group_end:
	addi a3, a3, -1
	bnez a3, hifi_mac_sum_pass
	kernel_end hifi_mac_sum
