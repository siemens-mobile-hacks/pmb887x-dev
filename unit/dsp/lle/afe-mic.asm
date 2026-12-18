// AFE microphone capture: the ARM selects BCON and VTXCTRL, the DSP copies transmit-ring samples to shared memory.
// Shared 0x20 request id, 0x21 finished request id, 0x22 VTXCTRL, 0x23 samples to skip, 0x24 samples to capture,
// 0x25 BCON; 0x30 skip counter, 0x31 capture counter, 0x32 last WRADDR; samples from 0x100.
segment p 0100
mov 0x$0001 a0l
mov a0l [0x$TEAK_MCS_CFR]
dint
set 0x$000C st0
set 0x$0040 st2
clr a0 always
mov a0l [0x$TEAK_INT_EINTB0]
mov 0x$FFFF a0l
mov a0l [0x$TEAK_INT_RINTB0]

clr a0 always
mov a0l [0x$TEAK_AFE_BCON]
mov a0l [0x$TEAK_AFE_VRXCTRL1]
mov a0l [0x$TEAK_AFE_VRXCTRL2]
mov a0l [0x$TEAK_AFE_VTXCTRL]
mov a0l [0x$TEAK_AFE_RINGCTRL]
mov a0l [0x$TEAK_AFE_INTPTR]
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0020)]
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0021)]
mov 0x$1111 a0l
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0000)]
br 0x0000$0200 always

// Apply a new request; restarting BCON resets the ring pointers.
segment p 0200
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0020)] a0
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0021)] a1
cmp a1 a0
br 0x0000$0200 eq
clr a1 always
mov a1l [0x$TEAK_AFE_BCON]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0022)] a1
mov a1l [0x$TEAK_AFE_VTXCTRL]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0023)] a1
mov a1l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0030)]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0024)] a1
mov a1l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0031)]
clr a1 always
mov a1l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0032)]
mov 0x$0120 a1l
mov a1l [0x$TEAK_AFE_INTPTR]
mov 0x$TEAK_AFE_RAM_BASE r0
mov 0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0100) r1
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0025)] a1
mov a1l [0x$TEAK_AFE_BCON]
br 0x0000$0240 always

// Wait until WRADDR leaves the last position: the sample at that position is complete.
segment p 0240
mov [0x$TEAK_AFE_RWADDR] a1
and 0x$3F00 a1
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0032)] a0
cmp a0 a1
br 0x0000$0240 eq
mov a1l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0032)]
mov 0x$0040 a1l
mov a1l [0x$TEAK_INT_RINTB0]
mov [r0++] a0l
mov r0 a1l
and 0x$003F a1
or 0x$TEAK_AFE_RAM_BASE a1
mov a1l r0
br 0x0000$0280 always

// Skip the settling samples, then store the requested number of samples.
segment p 0280
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0030)] a1
cmp 0x0000u8 a1
br 0x0000$02C0 eq
dec a1 always
mov a1l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0030)]
br 0x0000$0240 always

segment p 02C0
mov a0l [r1++]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0031)] a1
dec a1 always
mov a1l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0031)]
cmp 0x0000u8 a1
br 0x0000$0240 neq
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0020)] a0
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0021)]
br 0x0000$0200 always
