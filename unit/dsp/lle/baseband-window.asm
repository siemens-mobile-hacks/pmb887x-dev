// Records each change of the baseband flags, status, and write pointer while the program acknowledges the flags
// at once, late, or never. r1, r2, r3 = recorded flags, status, pointer; r4 = flags to acknowledge at once;
// r5 = status bits that trigger the late acknowledge.
segment p 0006
br 0x0000$0006 always

segment p 0100
mov 0x$0001 a0l
mov a0l [0x$TEAK_MCS_CFR]
dint
clr a0 always
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0000)]
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0010)]
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0014)]
mov 0x$A55A a0l
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x000F)]
br 0x0000$0200 always

segment p 0200
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0010)] a0
br 0x0000$0200 eq
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0011)] a0
mov a0l [0x$TEAK_BB_INT_POINTER]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0012)] a0
mov a0l r4
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0013)] a0
mov a0l r5
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0016)] a0
mov a0l r1
mov [0x$TEAK_BB_CTRL] a0
and r1 a0
mov a0l [0x$TEAK_BB_CTRL]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0017)] a0
mov a0l [0x$TEAK_BB_BRFILTER_CTRL]
mov 0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0100) r0
mov 0x$1C00 a0l
mov a0l [0x$TEAK_INT_RINTA0]
mov a0l [0x$TEAK_INT_EINTA0]
clr a0 always
mov a0l r1
mov a0l r2
mov [0x$TEAK_BB_WR_POINTER] a0
mov a0l r3
mov 0x$A55A a0l
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0014)]
br 0x0000$0240 always

segment p 0240
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0010)] a0
br 0x0000$0300 eq
mov [0x$TEAK_INT_FINTA0] a0
and 0x$1C00 a0
cmp r1 a0
br 0x0000$0280 neq
mov [0x$TEAK_BB_STATUS] a0
cmp r2 a0
br 0x0000$0280 neq
mov [0x$TEAK_BB_WR_POINTER] a0
cmp r3 a0
br 0x0000$0280 neq
br 0x0000$0240 always

segment p 0280
mov [0x$TEAK_INT_FINTA0] a0
and 0x$1C00 a0
mov a0l r1
mov a0l [r0++]
mov [0x$TEAK_BB_STATUS] a0
mov a0l r2
mov a0l [r0++]
mov [0x$TEAK_BB_WR_POINTER] a0
mov a0l r3
mov a0l [r0++]
mov r0 a0
cmp 0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0400) a0
br 0x0000$0300 eq
mov r1 a0
and r4 a0
mov a0l [0x$TEAK_INT_RINTA0]
mov r2 a0
and r5 a0
br 0x0000$0240 eq
mov 0x$1C00 a0l
mov a0l [0x$TEAK_INT_RINTA0]
clr a0 always
mov a0l r5
br 0x0000$0240 always

segment p 0300
clr a0 always
mov a0l [0x$TEAK_INT_EINTA0]
mov r0 a0
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0015)]
mov 0x$5AA5 a0l
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0000)]
br 0x0000$0340 always

segment p 0340
br 0x0000$0340 always
