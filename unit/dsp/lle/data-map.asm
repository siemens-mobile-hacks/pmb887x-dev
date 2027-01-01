// Reads each address of a list twice, each time after another word on the data bus.
segment p 0100
mov 0x$0001 a0l
mov a0l [0x$TEAK_MCS_CFR]
dint
mov 0x$0000 st0
mov 0x$0000 st1
mov 0x$0000 st2
mov 0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0100) r0
mov 0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0200) r2
br 0x0000$0140 always

segment p 0140
mov [r0++] a0
mov a0l r1
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0080)] a1
mov [r1] a1
mov a1l [r2++]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0081)] a1
mov [r1] a1
mov a1l [r2++]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0082)] a0
dec a0 always
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0082)]
br 0x0000$0140 neq
mov 0x$A55A a0l
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0083)]
br 0x0000$0180 always

segment p 0180
br 0x0000$0180 always
