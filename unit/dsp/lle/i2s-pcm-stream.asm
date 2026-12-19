// I2S PCM transmit stream through the full 64-word ring.
//
// The MCU writes a configuration and sets the command word to 1. The runner
// programs the interface while it is powered down, then repeats a transfer:
// I2SON resets the pointers and the stop positions, the runner copies the
// transmit ring contents, starts both PCM directions, and waits for the
// automatic stop after the whole ring. It writes 2 to the command word at the
// end. Restarting without I2SON left the Bluetooth PCM input of an E71 silent.
//
// Shared RAM:
//   0x0000 ready marker
//   0x0001 command word
//   0x0010..0x0017 CTRL, CSEL, NUM0, DEN0, NUM1, DEN1, TXCONF, RXCONF addresses
//   0x0018 transmit ring address
//   0x0020 CTRL start value
//   0x0021..0x0027 CSEL, NUM0, DEN0, NUM1, DEN1, TXCONF, RXCONF values
//   0x002A transfer count
//   0x0030 remaining transfers
//   0x0100..0x013F transmit ring contents
segment p 0100
mov 0x$0001 a0l
mov a0l [0x$TEAK_MCS_CFR]
dint
set 0x$000C st0
set 0x$0040 st2
clr a0 always
mov a0l [0x$TEAK_INT_EINTB0]
mov 0x$A55A a0l
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0000)]
br 0x0000$0200 always

segment p 0200
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0001)] a0
cmp 0x$0001 a0
br 0x0000$0200 neq

// Program the interface while it is powered down.
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0010)] a0
mov a0l r0
clr a0 always
mov a0l [r0]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0011)] a0
mov a0l r0
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0021)] a0
mov a0l [r0]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0012)] a0
mov a0l r0
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0022)] a0
mov a0l [r0]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0013)] a0
mov a0l r0
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0023)] a0
mov a0l [r0]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0014)] a0
mov a0l r0
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0024)] a0
mov a0l [r0]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0015)] a0
mov a0l r0
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0025)] a0
mov a0l [r0]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0016)] a0
mov a0l r0
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0026)] a0
mov a0l [r0]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0017)] a0
mov a0l r0
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0027)] a0
mov a0l [r0]
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x002A)] a0
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0030)]
br 0x0000$0300 always

// Reset the pointers with I2SON, fill the transmit ring, and start both PCM directions.
segment p 0300
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0010)] a0
mov a0l r0
clr a0 always
mov a0l [r0]
mov 0x$0001 a0l
mov a0l [r0]
mov 0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0100) a0l
mov a0l r0
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0018)] a0
mov a0l r1
call 0x0000$0400 always
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0010)] a0
mov a0l r0
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0020)] a0
mov a0l [r0]
br 0x0000$0340 always

// Wait for the automatic stop after the whole ring.
segment p 0340
mov [r0] a0
and 0x$0006 a0
br 0x0000$0340 neq
mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0030)] a0
dec a0 always
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0030)]
br 0x0000$0300 neq

mov [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0010)] a0
mov a0l r0
clr a0 always
mov a0l [r0]
mov 0x$0002 a0l
mov a0l [0x$TEAK_ADDR(TEAK_SHARED_RAM_BASE, 0x0001)]
br 0x0000$0200 always

// Copy 64 words from [r0] to [r1].
segment p 0400
bkrep 0x003fu8 0x0000$0403
mov [r0++] a0l
mov a0l [r1++]
ret always
