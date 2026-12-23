#include "snippet.inc"

	/* a2 = INTENABLE, a3 = INTSET, a4 = PS; result: a5 = INTERRUPT before the interrupt is allowed */
	snippet software_interrupt
	wsr a3, intset
	rsync
	rsr a5, interrupt
	wsr a2, intenable
	wsr a4, ps
	rsync
	or a1, a1, a1
	snippet_end software_interrupt

	/* a2 = INTCLEAR; result: a3 = INTERRUPT */
	snippet interrupt_clear
	wsr a2, intclear
	rsync
	rsr a3, interrupt
	snippet_end interrupt_clear

	snippet interrupt_release_all
	movi a2, -1
	wsr a2, intclear
	rsr a2, ccount
	wsr a2, ccompare0
	wsr a2, ccompare1
	rsync
	rsr a3, interrupt
	snippet_end interrupt_release_all

	/* a2 = delay in clocks; results: a5, a6 = INTERRUPT before and after the match, a7 = after a CCOMPARE write */
	.macro timer_pending register
	rsr a3, ccount
	add a4, a3, a2
	wsr a4, \register
	rsync
	rsr a5, interrupt
1:
	rsr a3, ccount
	sub a3, a3, a4
	bltz a3, 1b
	or a1, a1, a1
	rsr a6, interrupt
	wsr a4, \register
	rsync
	rsr a7, interrupt
	.endm

	snippet timer0_pending
	timer_pending ccompare0
	snippet_end timer0_pending

	snippet timer1_pending
	timer_pending ccompare1
	snippet_end timer1_pending

	/* a2 = INTENABLE, a3 = delay in clocks; a7 stays 0 when the interrupt comes before the next instruction */
	snippet timer0_wait
	wsr a2, intenable
	movi a7, 0
	rsr a5, ccount
	add a5, a5, a3
	wsr a5, ccompare0
	isync
	waiti 0
	movi a7, 1
	snippet_end timer0_wait

	/* Makes both timers and the software interrupt pending; a2 = INTENABLE, a3 = INTSET, a4 = PS; result: a6 = INTERRUPT */
	snippet all_pending
	rsr a5, ccount
	addi a5, a5, 40
	wsr a5, ccompare0
	wsr a5, ccompare1
	wsr a3, intset
	rsync
1:
	rsr a6, ccount
	sub a6, a6, a5
	bltz a6, 1b
	or a1, a1, a1
	rsr a6, interrupt
	wsr a2, intenable
	wsr a4, ps
	rsync
	or a1, a1, a1
	snippet_end all_pending
