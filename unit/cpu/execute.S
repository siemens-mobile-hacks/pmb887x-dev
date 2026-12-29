.syntax unified
.arm

.equ CONTEXT_R15, 60
.equ CONTEXT_CPSR, 64
.equ CONTEXT_EXIT, 68
.equ CONTEXT_FAULT_STATUS, 72
.equ CONTEXT_FAULT_ADDRESS, 76
.equ CONTEXT_CALLER_SP, 80
.equ CONTEXT_CALLER_CPSR, 84
.equ CONTEXT_SUPERVISOR_SP, 88

.text
.global cpu_execute_slot
cpu_execute_slot:
	nop
	swi	#0

.align 2
@ An exception return unmasks interrupts and restores the J bit only when all registers are loaded.
.global cpu_context_enter
.type cpu_context_enter, %function
cpu_context_enter:
	push	{r4-r11, lr}
	str	sp, [r0, #CONTEXT_CALLER_SP]
	mrs	r1, cpsr
	str	r1, [r0, #CONTEXT_CALLER_CPSR]
	ldr	r2, =cpu_execute_context
	str	r0, [r2]
	msr	cpsr_c, #0xD3
	str	sp, [r0, #CONTEXT_SUPERVISOR_SP]
	mov	sp, r0
	ldr	r1, [sp, #CONTEXT_CPSR]
	msr	spsr_cxsf, r1
	ldr	lr, [sp, #CONTEXT_R15]
	ldm	sp, {r0-r14}^
	nop
	ldr	sp, [sp, #CONTEXT_SUPERVISOR_SP]
	movs	pc, lr

.macro exit_handler name, exit, return_offset, fault_status_opcode
.global \name
\name:
	push	{r0, r1}
	ldr	r0, =cpu_execute_context
	ldr	r0, [r0]
	add	r1, r0, #8
	stmia	r1, {r2-r14}^
	nop
	pop	{r2, r3}
	stmia	r0, {r2, r3}
	sub	lr, lr, #\return_offset
	str	lr, [r0, #CONTEXT_R15]
	mrs	r2, spsr
	str	r2, [r0, #CONTEXT_CPSR]
	mov	r2, #\exit
	str	r2, [r0, #CONTEXT_EXIT]
	mrc	p15, 0, r2, c5, c0, \fault_status_opcode
	str	r2, [r0, #CONTEXT_FAULT_STATUS]
	mrc	p15, 0, r2, c6, c0, 0
	str	r2, [r0, #CONTEXT_FAULT_ADDRESS]
	ldr	r2, [r0, #CONTEXT_CALLER_CPSR]
	msr	cpsr_cxsf, r2
	ldr	sp, [r0, #CONTEXT_CALLER_SP]
	pop	{r4-r11, pc}
.endm

exit_handler cpu_exit_undefined, 1, 4, 0
exit_handler cpu_exit_swi, 2, 4, 0
exit_handler cpu_exit_prefetch_abort, 3, 4, 1
exit_handler cpu_exit_data_abort, 4, 8, 0
exit_handler cpu_exit_irq, 5, 4, 0
exit_handler cpu_exit_fiq, 6, 4, 0
.ltorg

.bss
.align 2
cpu_execute_context:
	.space 4
