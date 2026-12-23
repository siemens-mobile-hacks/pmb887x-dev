#include "snippet.inc"

	/* a2 and a3 = operands; result in a4 */
	snippet add
	add a4, a2, a3
	snippet_end add

	snippet add_n
	add.n a4, a2, a3
	snippet_end add_n

	snippet addx2
	addx2 a4, a2, a3
	snippet_end addx2

	snippet addx4
	addx4 a4, a2, a3
	snippet_end addx4

	snippet addx8
	addx8 a4, a2, a3
	snippet_end addx8

	snippet sub
	sub a4, a2, a3
	snippet_end sub

	snippet subx2
	subx2 a4, a2, a3
	snippet_end subx2

	snippet subx4
	subx4 a4, a2, a3
	snippet_end subx4

	snippet subx8
	subx8 a4, a2, a3
	snippet_end subx8

	snippet neg
	neg a4, a3
	snippet_end neg

	snippet abs
	abs a4, a3
	snippet_end abs

	snippet and
	and a4, a2, a3
	snippet_end and

	snippet or
	or a4, a2, a3
	snippet_end or

	snippet xor
	xor a4, a2, a3
	snippet_end xor

	snippet addi_min
	addi a4, a2, -128
	snippet_end addi_min

	snippet addi_max
	addi a4, a2, 127
	snippet_end addi_max

	snippet addmi_min
	addmi a4, a2, -32768
	snippet_end addmi_min

	snippet addmi_max
	addmi a4, a2, 32512
	snippet_end addmi_max

	snippet addi_n_minus_1
	addi.n a4, a2, -1
	snippet_end addi_n_minus_1

	snippet addi_n_15
	addi.n a4, a2, 15
	snippet_end addi_n_15

	snippet mov_n
	mov.n a4, a2
	snippet_end mov_n

	snippet movi_min
	movi a4, -2048
	snippet_end movi_min

	snippet movi_max
	movi a4, 2047
	snippet_end movi_max

	snippet movi_n_min
	movi.n a4, -32
	snippet_end movi_n_min

	snippet movi_n_max
	movi.n a4, 95
	snippet_end movi_n_max

	snippet extui_0_16
	extui a4, a2, 0, 16
	snippet_end extui_0_16

	snippet extui_31_1
	extui a4, a2, 31, 1
	snippet_end extui_31_1

	snippet extui_12_8
	extui a4, a2, 12, 8
	snippet_end extui_12_8

	snippet slli_1
	slli a4, a2, 1
	snippet_end slli_1

	snippet slli_31
	slli a4, a2, 31
	snippet_end slli_31

	snippet slli_17
	slli a4, a2, 17
	snippet_end slli_17

	snippet srli_0
	srli a4, a2, 0
	snippet_end srli_0

	snippet srli_15
	srli a4, a2, 15
	snippet_end srli_15

	snippet srai_0
	srai a4, a2, 0
	snippet_end srai_0

	snippet srai_16
	srai a4, a2, 16
	snippet_end srai_16

	snippet srai_31
	srai a4, a2, 31
	snippet_end srai_31

	snippet sll
	sll a4, a2
	snippet_end sll

	snippet srl
	srl a4, a2
	snippet_end srl

	snippet sra
	sra a4, a2
	snippet_end sra

	snippet src
	src a4, a2, a3
	snippet_end src

	snippet ssl
	ssl a2
	rsr a4, sar
	snippet_end ssl

	snippet ssr
	ssr a2
	rsr a4, sar
	snippet_end ssr

	snippet ssa8l
	ssa8l a2
	rsr a4, sar
	snippet_end ssa8l

	snippet ssa8b
	ssa8b a2
	rsr a4, sar
	snippet_end ssa8b

	snippet ssai
	ssai 17
	rsr a4, sar
	snippet_end ssai

	snippet xsr
	xsr a2, sar
	mov a4, a2
	snippet_end xsr

	snippet nsa
	nsa a4, a2
	snippet_end nsa

	snippet nsau
	nsau a4, a2
	snippet_end nsau

	snippet min
	min a4, a2, a3
	snippet_end min

	snippet max
	max a4, a2, a3
	snippet_end max

	snippet minu
	minu a4, a2, a3
	snippet_end minu

	snippet maxu
	maxu a4, a2, a3
	snippet_end maxu

	snippet sext_7
	sext a4, a2, 7
	snippet_end sext_7

	snippet sext_22
	sext a4, a2, 22
	snippet_end sext_22

	snippet moveqz
	movi a4, 0x5A
	moveqz a4, a2, a3
	snippet_end moveqz

	snippet movnez
	movi a4, 0x5A
	movnez a4, a2, a3
	snippet_end movnez

	snippet movltz
	movi a4, 0x5A
	movltz a4, a2, a3
	snippet_end movltz

	snippet movgez
	movi a4, 0x5A
	movgez a4, a2, a3
	snippet_end movgez

	snippet beq
	movi a4, 1
	beq a2, a3, 1f
	movi a4, 0
1:
	snippet_end beq

	snippet bne
	movi a4, 1
	bne a2, a3, 1f
	movi a4, 0
1:
	snippet_end bne

	snippet blt
	movi a4, 1
	blt a2, a3, 1f
	movi a4, 0
1:
	snippet_end blt

	snippet bge
	movi a4, 1
	bge a2, a3, 1f
	movi a4, 0
1:
	snippet_end bge

	snippet bltu
	movi a4, 1
	bltu a2, a3, 1f
	movi a4, 0
1:
	snippet_end bltu

	snippet bgeu
	movi a4, 1
	bgeu a2, a3, 1f
	movi a4, 0
1:
	snippet_end bgeu

	snippet bany
	movi a4, 1
	bany a2, a3, 1f
	movi a4, 0
1:
	snippet_end bany

	snippet bnone
	movi a4, 1
	bnone a2, a3, 1f
	movi a4, 0
1:
	snippet_end bnone

	snippet ball
	movi a4, 1
	ball a2, a3, 1f
	movi a4, 0
1:
	snippet_end ball

	snippet bnall
	movi a4, 1
	bnall a2, a3, 1f
	movi a4, 0
1:
	snippet_end bnall

	snippet bbc
	movi a4, 1
	bbc a2, a3, 1f
	movi a4, 0
1:
	snippet_end bbc

	snippet bbs
	movi a4, 1
	bbs a2, a3, 1f
	movi a4, 0
1:
	snippet_end bbs

	snippet bbci_0
	movi a4, 1
	bbci a2, 0, 1f
	movi a4, 0
1:
	snippet_end bbci_0

	snippet bbsi_31
	movi a4, 1
	bbsi a2, 31, 1f
	movi a4, 0
1:
	snippet_end bbsi_31

	snippet beqi_minus_1
	movi a4, 1
	beqi a2, -1, 1f
	movi a4, 0
1:
	snippet_end beqi_minus_1

	snippet bnei_256
	movi a4, 1
	bnei a2, 256, 1f
	movi a4, 0
1:
	snippet_end bnei_256

	snippet blti_1
	movi a4, 1
	blti a2, 1, 1f
	movi a4, 0
1:
	snippet_end blti_1

	snippet bgei_128
	movi a4, 1
	bgei a2, 128, 1f
	movi a4, 0
1:
	snippet_end bgei_128

	snippet bltui_32768
	movi a4, 1
	bltui a2, 32768, 1f
	movi a4, 0
1:
	snippet_end bltui_32768

	snippet bgeui_65536
	movi a4, 1
	bgeui a2, 65536, 1f
	movi a4, 0
1:
	snippet_end bgeui_65536

	snippet beqz
	movi a4, 1
	beqz a2, 1f
	movi a4, 0
1:
	snippet_end beqz

	snippet bnez
	movi a4, 1
	bnez a2, 1f
	movi a4, 0
1:
	snippet_end bnez

	snippet bltz
	movi a4, 1
	bltz a2, 1f
	movi a4, 0
1:
	snippet_end bltz

	snippet bgez
	movi a4, 1
	bgez a2, 1f
	movi a4, 0
1:
	snippet_end bgez

	snippet beqz_n
	movi a4, 1
	beqz.n a2, 1f
	movi a4, 0
1:
	snippet_end beqz_n

	snippet bnez_n
	movi a4, 1
	bnez.n a2, 1f
	movi a4, 0
1:
	snippet_end bnez_n

	snippet s32i_l32i_1020
	movi a5, 1
	slli a5, a5, 31
	s32i a2, a5, 1020
	l32i a4, a5, 1020
	snippet_end s32i_l32i_1020

	snippet s32i_n_l32i_n_60
	movi a5, 1
	slli a5, a5, 31
	s32i.n a2, a5, 60
	l32i.n a4, a5, 60
	snippet_end s32i_n_l32i_n_60

	snippet s16i_l16ui_510
	movi a5, 1
	slli a5, a5, 31
	s16i a2, a5, 510
	l16ui a4, a5, 510
	snippet_end s16i_l16ui_510

	snippet s16i_l16si_510
	movi a5, 1
	slli a5, a5, 31
	s16i a2, a5, 510
	l16si a4, a5, 510
	snippet_end s16i_l16si_510

	snippet s8i_l8ui_255
	movi a5, 1
	slli a5, a5, 31
	s8i a2, a5, 255
	l8ui a4, a5, 255
	snippet_end s8i_l8ui_255

	snippet s32e_l32e_minus_64
	movi a5, 1
	slli a5, a5, 31
	addi a5, a5, 64
	s32e a2, a5, -64
	l32e a4, a5, -64
	snippet_end s32e_l32e_minus_64

	snippet l32r
	j 1f
	.balign 4, 0
2:
	.word 0x89ABCDEF
1:
	l32r a4, 2b
	snippet_end l32r

	snippet call0_ret
	j 1f
	.balign 4, 0
2:
	add a4, a2, a3
	ret
1:
	call0 2b
	snippet_end call0_ret
