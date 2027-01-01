// Stops the core some milliseconds after the request of the MCU, with the timer 2 left to wake it.
segment p 000E
br 0x0000$0200 always

segment p 0100
mov 0x$0001 a0l
mov a0l [0x$TEAK_MCS_CFR]
dint
mov 0x000e icr
set 0x$000C st0
set 0x$0040 st2
clr a0 always
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0400)]
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0402)]
mov 0x$0008 a0l
mov a0l [0x$TEAK_INT_RINT1]
mov a0l [0x$TEAK_INT_EINT1]
eint
mov 0x$A55A a0l
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0401)]
br 0x0000$0140 always

segment p 0140
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0400)] a0
br 0x0000$0140 eq
clr a1 always
br 0x0000$0160 always

segment p 0160
rep 0x00f3u8
nop
inc a1 always
cmp 0x$0200 a1
br 0x0000$0160 neq
clr a0 always
mov a0l [0x$TEAK_TMR2_CNT]
mov 0x$2000 a0l
mov a0l [0x$TEAK_TMR2_MAX]
mov 0x$TEAK_TMR2_CTRL_DT2ACT a0l
mov a0l [0x$TEAK_TMR2_CTRL]
mov a0l [0x$TEAK_DSP_CTRL]
nop
nop
nop
nop
br 0x0000$0180 always

segment p 0180
br 0x0000$0180 always

segment p 0200
mov 0x$0008 a0l
mov a0l [0x$TEAK_INT_RINT1]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0402)] a0
inc a0 always
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0402)]
clr a0 always
mov a0l [0x$TEAK_TMR2_CTRL]
retic true
