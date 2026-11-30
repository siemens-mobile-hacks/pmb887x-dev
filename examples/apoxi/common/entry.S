.arm

.section .text.apoxi_app_run, "ax", %progbits
.global apoxi_app_run
.type apoxi_app_run, %function
apoxi_app_run:
	b .Lirq_entry
.size apoxi_app_run, . - apoxi_app_run

.section .irq_entry, "ax", %progbits
.Lirq_entry:
	str sp, [pc, #:pc_g0:.Lsaved_irq_sp-8]
	ldr sp, .Lstack_offset
.Lset_sp:
	add sp, pc, sp
	bic sp, sp, #7
	push {r0-r3, r12, lr}
	bl apoxi_app_handle_irq
	pop {r0-r3, r12, lr}
	ldr sp, [pc, #:pc_g0:.Lsaved_irq_sp-8]
	subs pc, lr, #4
.Lstack_offset:
	.word .Lstack_top - (.Lset_sp + 8)

.section .irq_stack, "aw", %nobits
.balign 4
.Lsaved_irq_sp:
	.space 4
	.space 4096 + 4
.Lstack_top:

.section .note.GNU-stack, "", %progbits
