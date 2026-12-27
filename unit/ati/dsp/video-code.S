#include "snippet.inc"

	/*
	 * a2 = DONE_COUNT, a3 = DONE_FIFO, a4 = BUF_STATUS, a5 = log, a6 = frames, a7 = buffer 0, a8 = bytes from one
	 * buffer to the next, a9 = words of a frame, a10 = clocks before the release. The log gets the buffer number and
	 * the checksum of every frame: each word is added by XOR after a rotation by one bit to the left.
	 */
	snippet video_consume
1:
	l32i a11, a2, 0
	beqz a11, 1b
	l32i a11, a3, 0
	extui a11, a11, 0, 2
	s32i a11, a5, 0
	mov a12, a7
	beqz a11, 3f
	mov a13, a11
2:
	add a12, a12, a8
	addi a13, a13, -1
	bnez a13, 2b
3:
	movi a13, 0
	mov a14, a9
	ssai 31
4:
	l32i a15, a12, 0
	src a13, a13, a13
	xor a13, a13, a15
	addi a12, a12, 4
	addi a14, a14, -1
	bnez a14, 4b
	s32i a13, a5, 4
	addi a5, a5, 8
	rsr a12, ccount
5:
	rsr a13, ccount
	sub a13, a13, a12
	bltu a13, a10, 5b
	movi a12, 1
	ssl a11
	sll a12, a12
	s32i a12, a4, 0
	addi a6, a6, -1
	bnez a6, 1b
	snippet_end video_consume
