.syntax unified
.arm
.text

.macro move_workload name, body:vararg
.align 5
.global \name
.type \name, %function
\name:
	mov	r2, #0
1:
	.rept 8
	\body
	.endr
	subs	r0, r0, #1
	bne	1b
	bx	lr
.endm

.macro move_workload_spaced name, next, body:vararg
.align 5
.global \name
.type \name, %function
\name:
	mov	r2, #0
1:
	.rept 8
	\body
	\next
	nop
	nop
	.endr
	subs	r0, r0, #1
	bne	1b
	bx	lr
.endm

move_workload move_timing_nop, nop
move_workload move_timing_umcr, mcr p8, 0, r2, c7, c0, 0
move_workload move_timing_umrc, mrc p8, 0, r3, c7, c0, 0
move_workload move_timing_umbbr, mcr p8, 0, r2, c0, c0, 1
move_workload move_timing_umrbb, mrc p8, 0, r3, c0, c0, 1
move_workload move_timing_ubbld, ldcl p8, c8, [r1]
move_workload move_timing_usald, ldcl p8, c9, [r1]
move_workload_spaced move_timing_umcr_nop, nop, mcr p8, 0, r2, c7, c0, 0
move_workload_spaced move_timing_umrc_nop, nop, mrc p8, 0, r3, c7, c0, 0
move_workload_spaced move_timing_ubbld_nop, nop, ldcl p8, c8, [r1]
move_workload_spaced move_timing_usald_nop, nop, ldcl p8, c9, [r1]
move_workload_spaced move_timing_umrc_use, "add r3, r3, #1", mrc p8, 0, r3, c7, c0, 0
move_workload_spaced move_timing_umrc_umcr, "mcr p8, 0, r2, c4, c0, 0", mrc p8, 0, r3, c7, c0, 0
move_workload_spaced move_timing_umrc_umrc, "mrc p8, 0, r12, c4, c0, 0", mrc p8, 0, r3, c7, c0, 0
