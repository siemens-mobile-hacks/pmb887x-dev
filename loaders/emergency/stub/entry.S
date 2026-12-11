.arm
.section .stub.entry, "ax"

.global emergency_hook
.type emergency_hook, %function
emergency_hook:
	push	{r4, lr}
	bl	stub_is_menu_requested
	cmp	r0, #0
	movne	r0, sp
	ldrne	r12, =stub_start_menu
	bxne	r12
	pop	{r4, lr}
	ldr	r12, =0xA0001030
	bx	r12

.global stub_enter_sdram
.type stub_enter_sdram, %function
stub_enter_sdram:
	ldr	sp, =_stub_stack_top
	ldr	r12, =stub_run_loader
	bx	r12

.global stub_return_to_bootcore
.type stub_return_to_bootcore, %function
stub_return_to_bootcore:
	mov	sp, r0
	pop	{r4, lr}
	ldr	r12, =0xA0001030
	bx	r12

.ltorg
