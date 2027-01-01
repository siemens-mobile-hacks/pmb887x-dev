// Raises and clears the flags that the MCU selects. A turn has the same length with and without a flag.
segment p 0100
mov 0x$0001 a0l
mov a0l [0x$TEAK_MCS_CFR]
clr a0 always
br 0x0000$0120 always

segment p 0120
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0401)] a1
mov a1l [0x$TEAK_MCS_CFSET]
rep 0x00f3u8
nop
mov a1l [0x$TEAK_MCS_CFR]
rep 0x00f3u8
nop
inc a0 always
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0400)]
br 0x0000$0120 always
