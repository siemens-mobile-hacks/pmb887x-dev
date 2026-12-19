.section .rodata.brf6150_init_script, "a"
.align 2

.global brf6150_init_script
.type brf6150_init_script, %object
brf6150_init_script:
	.incbin "rom/bt/brf6150/init-v007.bts"
.global brf6150_init_script_end
brf6150_init_script_end:
