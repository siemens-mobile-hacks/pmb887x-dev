.section .rodata
.balign 8
.global serial_recovery_start
.global serial_recovery_end
serial_recovery_start:
	.incbin RECOVERY_ELF
serial_recovery_end:
