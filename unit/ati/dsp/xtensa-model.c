#include "ati/dsp/xtensa-model.h"

#include "ati/dsp/hifi-model.h"

#define ARRAY_LENGTH(array) (sizeof(array) / sizeof((array)[0]))
#define SIGN_BIT 0x80000000U
#define RETURN_ADDRESS_MASK 0x3FFFFFFFU
#define DEBUG_LEVEL 3U
#define EXCM_LEVEL 1U
#define ENTRY_REGISTER_LIMIT 3U
#define LEVEL1_INTERRUPTS (DSP_INTERRUPT_TIMER0 | DSP_INTERRUPT_SOFTWARE)
#define LEVEL2_INTERRUPTS DSP_INTERRUPT_TIMER1
#define BREAKPOINT_COUNT 2U
#define DBREAK_ON_LOAD (1U << 30)
#define DBREAK_ON_STORE (1U << 31)
#define DBREAK_MASK 0x3FU

#define R XTENSA_USES_R
#define S XTENSA_USES_S
#define T XTENSA_USES_T
#define QRST(op2, op1) (((op2) << 20) | ((op1) << 16))
#define ST0(r) ((r) << 12)
#define TLB(r) (QRST(5, 0) | ((r) << 12))
#define ST1(r) (QRST(4, 0) | ((r) << 12))
#define IMP(r) (QRST(15, 1) | ((r) << 12))
#define LSAI(r) (((r) << 12) | 2)
#define CACHE(t) (LSAI(7) | ((t) << 4))
#define CACHE4(t, op1) (CACHE(t) | ((op1) << 16))
#define BRANCH(r) (((r) << 12) | 7)
#define NARROW(op0) (op0)
#define ST2(t) (((t) << 4) | 0xC)
#define S3(t) (0xF000 | ((t) << 4) | 0xD)

#define MASK_RRR 0xFF000FU
#define MASK_RRR_R 0xFFF00FU
#define MASK_RRR_RS 0xFFFF0FU
#define MASK_RRR_S 0xFF0F0FU
#define MASK_ALL 0xFFFFFFU
#define MASK_RRI8 0x00F00FU
#define MASK_CACHE 0x00F0FFU
#define MASK_CACHE4 0x0FF0FFU
#define MASK_NARROW 0x000FU
#define MASK_NARROW_ALL 0xFFFFU

enum xtensa_operation {
	OP_ILL, OP_RET, OP_RETW, OP_JX, OP_CALLX, OP_MOVSP, OP_NOTHING, OP_RFE, OP_RFDE, OP_RFWO, OP_RFWU, OP_RFI,
	OP_BREAK, OP_BREAK_N, OP_RSR, OP_WSR, OP_XSR, OP_RUR, OP_WUR, OP_SYSCALL, OP_RSIL, OP_WAITI,
	OP_AND, OP_OR, OP_XOR, OP_ADD, OP_ADDX, OP_SUB, OP_SUBX, OP_NEG, OP_ABS,
	OP_SSR, OP_SSL, OP_SSA8L, OP_SSA8B, OP_SSAI, OP_ROTW, OP_NSA, OP_NSAU,
	OP_SLLI, OP_SRAI, OP_SRLI, OP_SRC, OP_SRL, OP_SLL, OP_SRA, OP_EXTUI,
	OP_SEXT, OP_MIN, OP_MAX, OP_MINU, OP_MAXU, OP_MOVEQZ, OP_MOVNEZ, OP_MOVLTZ, OP_MOVGEZ,
	OP_L32E, OP_S32E, OP_L32R, OP_L8UI, OP_L16UI, OP_L32I, OP_S8I, OP_S16I, OP_S32I, OP_L16SI,
	OP_MOVI, OP_ADDI, OP_ADDMI,
	OP_CALL, OP_J, OP_BEQZ, OP_BNEZ, OP_BLTZ, OP_BGEZ, OP_BEQI, OP_BNEI, OP_BLTI, OP_BGEI, OP_BLTUI, OP_BGEUI,
	OP_ENTRY, OP_LOOP, OP_LOOPNEZ, OP_LOOPGTZ,
	OP_BNONE, OP_BEQ, OP_BLT, OP_BLTU, OP_BALL, OP_BBC, OP_BBCI,
	OP_BANY, OP_BNE, OP_BGE, OP_BGEU, OP_BNALL, OP_BBS, OP_BBSI,
	OP_L32I_N, OP_S32I_N, OP_ADDI_N, OP_MOVI_N, OP_BEQZ_N, OP_BNEZ_N, OP_MOV_N,
	OP_NOT_MODELLED,
};

#define ALU XTENSA_CLASS_ALU
#define MEMORY XTENSA_CLASS_MEMORY
#define FLOW XTENSA_CLASS_BRANCH
#define LOOPS XTENSA_CLASS_LOOP
#define WINDOW XTENSA_CLASS_WINDOW
#define EXCEPTION XTENSA_CLASS_EXCEPTION
#define SYNC XTENSA_CLASS_SYNC
#define CACHE_LINE XTENSA_CLASS_CACHE
#define CACHE_TAG XTENSA_CLASS_CACHE_TAG
#define MMU XTENSA_CLASS_TLB
#define SPECIAL XTENSA_CLASS_SPECIAL
#define WAIT XTENSA_CLASS_WAIT

/*
 * Tables 7-192 to 7-240 of the Xtensa ISA Reference Manual for the options of this core.
 * Measured: the core ignores fields that the manual requires to be 0: t of syscall, simcall, waiti, ssr, ssl, ssa8l,
 * ssa8b, sll, iitlb and idtlb, bits 3:1 of t of ssai, and s of rotw, srl, sra and nop.n.
 */
const struct xtensa_instruction XTENSA_INSTRUCTIONS[] = {
	{ "ill", 0x000000, MASK_ALL, OP_ILL, 0, EXCEPTION },
	{ "ret", 0x000080, MASK_ALL, OP_RET, 0, FLOW },
	{ "retw", 0x000090, MASK_ALL, OP_RETW, 0, WINDOW },
	{ "jx", 0x0000A0, 0xFFF0FF, OP_JX, S, FLOW },
	{ "callx", 0x0000C0, 0xFFF0CF, OP_CALLX, S, WINDOW },
	{ "movsp", ST0(1), MASK_RRR_R, OP_MOVSP, S | T, WINDOW },
	{ "isync", ST0(2) | 0x00, MASK_ALL, OP_NOTHING, 0, SYNC },
	{ "rsync", ST0(2) | 0x10, MASK_ALL, OP_NOTHING, 0, SYNC },
	{ "esync", ST0(2) | 0x20, MASK_ALL, OP_NOTHING, 0, SYNC },
	{ "dsync", ST0(2) | 0x30, MASK_ALL, OP_NOTHING, 0, SYNC },
	{ "excw", ST0(2) | 0x80, MASK_ALL, OP_NOTHING, 0, SYNC },
	{ "memw", ST0(2) | 0xC0, MASK_ALL, OP_NOTHING, 0, SYNC },
	{ "rfe", ST0(3) | 0x000, MASK_ALL, OP_RFE, 0, EXCEPTION },
	{ "rfde", ST0(3) | 0x200, MASK_ALL, OP_RFDE, 0, EXCEPTION },
	{ "rfwo", ST0(3) | 0x400, MASK_ALL, OP_RFWO, 0, WINDOW },
	{ "rfwu", ST0(3) | 0x500, MASK_ALL, OP_RFWU, 0, WINDOW },
	{ "rfi", ST0(3) | 0x10, 0xFFF0FF, OP_RFI, 0, EXCEPTION },
	{ "break", ST0(4), MASK_RRR_R, OP_BREAK, 0, EXCEPTION },
	{ "syscall", ST0(5), MASK_RRR_RS, OP_SYSCALL, 0, EXCEPTION },
	{ "simcall", ST0(5) | 0x100, MASK_RRR_RS, OP_NOTHING, 0, SYNC },
	{ "rsil", ST0(6), MASK_RRR_R, OP_RSIL, T, EXCEPTION },
	{ "waiti", ST0(7), MASK_RRR_R, OP_WAITI, 0, WAIT },
	{ "and", QRST(1, 0), MASK_RRR, OP_AND, R | S | T, ALU },
	{ "or", QRST(2, 0), MASK_RRR, OP_OR, R | S | T, ALU },
	{ "xor", QRST(3, 0), MASK_RRR, OP_XOR, R | S | T, ALU },
	{ "ssr", ST1(0), MASK_RRR_R, OP_SSR, S, ALU },
	{ "ssl", ST1(1), MASK_RRR_R, OP_SSL, S, ALU },
	{ "ssa8l", ST1(2), MASK_RRR_R, OP_SSA8L, S, ALU },
	{ "ssa8b", ST1(3), MASK_RRR_R, OP_SSA8B, S, ALU },
	{ "ssai", ST1(4), MASK_RRR_R, OP_SSAI, 0, ALU },
	{ "rotw", ST1(8), MASK_RRR_R, OP_ROTW, 0, WINDOW },
	{ "nsa", ST1(14), MASK_RRR_R, OP_NSA, S | T, ALU },
	{ "nsau", ST1(15), MASK_RRR_R, OP_NSAU, S | T, ALU },
	{ "ritlb0", TLB(3), MASK_RRR_R, OP_NOT_MODELLED, S | T, MMU },
	{ "iitlb", TLB(4), MASK_RRR_R, OP_NOT_MODELLED, S, MMU },
	{ "pitlb", TLB(5), MASK_RRR_R, OP_NOT_MODELLED, S | T, MMU },
	{ "witlb", TLB(6), MASK_RRR_R, OP_NOT_MODELLED, S | T, MMU },
	{ "ritlb1", TLB(7), MASK_RRR_R, OP_NOT_MODELLED, S | T, MMU },
	{ "rdtlb0", TLB(11), MASK_RRR_R, OP_NOT_MODELLED, S | T, MMU },
	{ "idtlb", TLB(12), MASK_RRR_R, OP_NOT_MODELLED, S, MMU },
	{ "pdtlb", TLB(13), MASK_RRR_R, OP_NOT_MODELLED, S | T, MMU },
	{ "wdtlb", TLB(14), MASK_RRR_R, OP_NOT_MODELLED, S | T, MMU },
	{ "rdtlb1", TLB(15), MASK_RRR_R, OP_NOT_MODELLED, S | T, MMU },
	{ "neg", QRST(6, 0), MASK_RRR_S, OP_NEG, R | T, ALU },
	{ "abs", QRST(6, 0) | 0x100, MASK_RRR_S, OP_ABS, R | T, ALU },
	{ "add", QRST(8, 0), MASK_RRR, OP_ADD, R | S | T, ALU },
	{ "addx", QRST(8, 0), 0xCF000F, OP_ADDX, R | S | T, ALU },
	{ "sub", QRST(12, 0), MASK_RRR, OP_SUB, R | S | T, ALU },
	{ "subx", QRST(12, 0), 0xCF000F, OP_SUBX, R | S | T, ALU },
	{ "slli", QRST(0, 1), 0xEF000F, OP_SLLI, R | S, ALU },
	{ "srai", QRST(2, 1), 0xEF000F, OP_SRAI, R | T, ALU },
	{ "srli", QRST(4, 1), MASK_RRR, OP_SRLI, R | T, ALU },
	{ "xsr", QRST(6, 1), MASK_RRR, OP_XSR, T, SPECIAL },
	{ "src", QRST(8, 1), MASK_RRR, OP_SRC, R | S | T, ALU },
	{ "srl", QRST(9, 1), MASK_RRR, OP_SRL, R | T, ALU },
	{ "sll", QRST(10, 1), MASK_RRR, OP_SLL, R | S, ALU },
	{ "sra", QRST(11, 1), MASK_RRR, OP_SRA, R | T, ALU },
	{ "lict", IMP(0), MASK_RRR_R, OP_NOT_MODELLED, S | T, CACHE_TAG },
	{ "sict", IMP(1), MASK_RRR_R, OP_NOT_MODELLED, S | T, CACHE_TAG },
	{ "licw", IMP(2), MASK_RRR_R, OP_NOT_MODELLED, S | T, CACHE_TAG },
	{ "sicw", IMP(3), MASK_RRR_R, OP_NOT_MODELLED, S | T, CACHE_TAG },
	{ "ldct", IMP(8), MASK_RRR_R, OP_NOT_MODELLED, S | T, CACHE_TAG },
	{ "sdct", IMP(9), MASK_RRR_R, OP_NOT_MODELLED, S | T, CACHE_TAG },
	{ "rsr", QRST(0, 3), MASK_RRR, OP_RSR, T, SPECIAL },
	{ "wsr", QRST(1, 3), MASK_RRR, OP_WSR, T, SPECIAL },
	{ "rur", QRST(14, 3), MASK_RRR, OP_RUR, R, SPECIAL },
	{ "wur", QRST(15, 3), MASK_RRR, OP_WUR, T, SPECIAL },
	{ "sext", QRST(2, 3), MASK_RRR, OP_SEXT, R | S, ALU },
	{ "min", QRST(4, 3), MASK_RRR, OP_MIN, R | S | T, ALU },
	{ "max", QRST(5, 3), MASK_RRR, OP_MAX, R | S | T, ALU },
	{ "minu", QRST(6, 3), MASK_RRR, OP_MINU, R | S | T, ALU },
	{ "maxu", QRST(7, 3), MASK_RRR, OP_MAXU, R | S | T, ALU },
	{ "moveqz", QRST(8, 3), MASK_RRR, OP_MOVEQZ, R | S | T, ALU },
	{ "movnez", QRST(9, 3), MASK_RRR, OP_MOVNEZ, R | S | T, ALU },
	{ "movltz", QRST(10, 3), MASK_RRR, OP_MOVLTZ, R | S | T, ALU },
	{ "movgez", QRST(11, 3), MASK_RRR, OP_MOVGEZ, R | S | T, ALU },
	{ "extui", QRST(0, 4), 0x0E000F, OP_EXTUI, R | T, ALU },
	{ "l32e", QRST(0, 9), MASK_RRR, OP_L32E, S | T, MEMORY },
	{ "s32e", QRST(4, 9), MASK_RRR, OP_S32E, S | T, MEMORY },
	{ "l32r", 0x000001, 0x00000F, OP_L32R, T, MEMORY },
	{ "l8ui", LSAI(0), MASK_RRI8, OP_L8UI, S | T, MEMORY },
	{ "l16ui", LSAI(1), MASK_RRI8, OP_L16UI, S | T, MEMORY },
	{ "l32i", LSAI(2), MASK_RRI8, OP_L32I, S | T, MEMORY },
	{ "s8i", LSAI(4), MASK_RRI8, OP_S8I, S | T, MEMORY },
	{ "s16i", LSAI(5), MASK_RRI8, OP_S16I, S | T, MEMORY },
	{ "s32i", LSAI(6), MASK_RRI8, OP_S32I, S | T, MEMORY },
	{ "dpfr", CACHE(0), MASK_CACHE, OP_NOTHING, S, CACHE_LINE },
	{ "dpfw", CACHE(1), MASK_CACHE, OP_NOTHING, S, CACHE_LINE },
	{ "dpfro", CACHE(2), MASK_CACHE, OP_NOTHING, S, CACHE_LINE },
	{ "dpfwo", CACHE(3), MASK_CACHE, OP_NOTHING, S, CACHE_LINE },
	{ "dhwb", CACHE(4), MASK_CACHE, OP_NOTHING, S, CACHE_LINE },
	{ "dhwbi", CACHE(5), MASK_CACHE, OP_NOTHING, S, CACHE_LINE },
	{ "dhi", CACHE(6), MASK_CACHE, OP_NOTHING, S, CACHE_LINE },
	{ "dii", CACHE(7), MASK_CACHE, OP_NOTHING, S, CACHE_LINE },
	{ "dpfl", CACHE4(8, 0), MASK_CACHE4, OP_NOT_MODELLED, S, CACHE_TAG },
	{ "dhu", CACHE4(8, 2), MASK_CACHE4, OP_NOTHING, S, CACHE_LINE },
	{ "diu", CACHE4(8, 3), MASK_CACHE4, OP_NOTHING, S, CACHE_LINE },
	{ "diwb", CACHE4(8, 4), MASK_CACHE4, OP_NOTHING, S, CACHE_LINE },
	{ "diwbi", CACHE4(8, 5), MASK_CACHE4, OP_NOTHING, S, CACHE_LINE },
	{ "ipf", CACHE(12), MASK_CACHE, OP_NOTHING, S, CACHE_LINE },
	{ "ipfl", CACHE4(13, 0), MASK_CACHE4, OP_NOT_MODELLED, S, CACHE_TAG },
	{ "ihu", CACHE4(13, 2), MASK_CACHE4, OP_NOTHING, S, CACHE_LINE },
	{ "iiu", CACHE4(13, 3), MASK_CACHE4, OP_NOTHING, S, CACHE_LINE },
	{ "ihi", CACHE(14), MASK_CACHE, OP_NOTHING, S, CACHE_LINE },
	{ "iii", CACHE(15), MASK_CACHE, OP_NOTHING, S, CACHE_LINE },
	{ "l16si", LSAI(9), MASK_RRI8, OP_L16SI, S | T, MEMORY },
	{ "movi", LSAI(10), MASK_RRI8, OP_MOVI, T, ALU },
	{ "addi", LSAI(12), MASK_RRI8, OP_ADDI, S | T, ALU },
	{ "addmi", LSAI(13), MASK_RRI8, OP_ADDMI, S | T, ALU },
	{ "call", 0x000005, 0x00000F, OP_CALL, 0, WINDOW },
	{ "j", 0x000006, 0x00003F, OP_J, 0, FLOW },
	{ "beqz", 0x000016, 0x0000FF, OP_BEQZ, S, FLOW },
	{ "bnez", 0x000056, 0x0000FF, OP_BNEZ, S, FLOW },
	{ "bltz", 0x000096, 0x0000FF, OP_BLTZ, S, FLOW },
	{ "bgez", 0x0000D6, 0x0000FF, OP_BGEZ, S, FLOW },
	{ "beqi", 0x000026, 0x0000FF, OP_BEQI, S, FLOW },
	{ "bnei", 0x000066, 0x0000FF, OP_BNEI, S, FLOW },
	{ "blti", 0x0000A6, 0x0000FF, OP_BLTI, S, FLOW },
	{ "bgei", 0x0000E6, 0x0000FF, OP_BGEI, S, FLOW },
	{ "entry", 0x000036, 0x0000FF, OP_ENTRY, 0, WINDOW },
	{ "loop", 0x008076, 0x00F0FF, OP_LOOP, S, LOOPS },
	{ "loopnez", 0x009076, 0x00F0FF, OP_LOOPNEZ, S, LOOPS },
	{ "loopgtz", 0x00A076, 0x00F0FF, OP_LOOPGTZ, S, LOOPS },
	{ "bltui", 0x0000B6, 0x0000FF, OP_BLTUI, S, FLOW },
	{ "bgeui", 0x0000F6, 0x0000FF, OP_BGEUI, S, FLOW },
	{ "bnone", BRANCH(0), MASK_RRI8, OP_BNONE, S | T, FLOW },
	{ "beq", BRANCH(1), MASK_RRI8, OP_BEQ, S | T, FLOW },
	{ "blt", BRANCH(2), MASK_RRI8, OP_BLT, S | T, FLOW },
	{ "bltu", BRANCH(3), MASK_RRI8, OP_BLTU, S | T, FLOW },
	{ "ball", BRANCH(4), MASK_RRI8, OP_BALL, S | T, FLOW },
	{ "bbc", BRANCH(5), MASK_RRI8, OP_BBC, S | T, FLOW },
	{ "bbci", BRANCH(6), 0x00E00F, OP_BBCI, S, FLOW },
	{ "bany", BRANCH(8), MASK_RRI8, OP_BANY, S | T, FLOW },
	{ "bne", BRANCH(9), MASK_RRI8, OP_BNE, S | T, FLOW },
	{ "bge", BRANCH(10), MASK_RRI8, OP_BGE, S | T, FLOW },
	{ "bgeu", BRANCH(11), MASK_RRI8, OP_BGEU, S | T, FLOW },
	{ "bnall", BRANCH(12), MASK_RRI8, OP_BNALL, S | T, FLOW },
	{ "bbs", BRANCH(13), MASK_RRI8, OP_BBS, S | T, FLOW },
	{ "bbsi", BRANCH(14), 0x00E00F, OP_BBSI, S, FLOW },
	{ "l32i.n", NARROW(0x8), MASK_NARROW, OP_L32I_N, S | T, MEMORY },
	{ "s32i.n", NARROW(0x9), MASK_NARROW, OP_S32I_N, S | T, MEMORY },
	{ "add.n", NARROW(0xA), MASK_NARROW, OP_ADD, R | S | T, ALU },
	{ "addi.n", NARROW(0xB), MASK_NARROW, OP_ADDI_N, R | S, ALU },
	{ "movi.n", ST2(0), 0x008F, OP_MOVI_N, S, ALU },
	{ "beqz.n", ST2(8), 0x00CF, OP_BEQZ_N, S, FLOW },
	{ "bnez.n", ST2(12), 0x00CF, OP_BNEZ_N, S, FLOW },
	{ "mov.n", NARROW(0xD), 0xF00F, OP_MOV_N, S | T, ALU },
	{ "ret.n", S3(0), MASK_NARROW_ALL, OP_RET, 0, FLOW },
	{ "retw.n", S3(1), MASK_NARROW_ALL, OP_RETW, 0, WINDOW },
	{ "break.n", S3(2), 0xF0FF, OP_BREAK_N, 0, EXCEPTION },
	{ "nop.n", S3(3), 0xF0FF, OP_NOTHING, 0, SYNC },
	{ "ill.n", S3(6), MASK_NARROW_ALL, OP_ILL, 0, EXCEPTION },
};

/* The core ignores writes to the bits outside the mask. */
struct special_register {
	uint8_t number;
	uint16_t offset;
	uint32_t mask;
};

#define SPECIAL_REGISTER(number, name, mask) { number, offsetof(struct xtensa_state, name), mask }

static const struct special_register SPECIAL_REGISTERS[] = {
	SPECIAL_REGISTER(XTENSA_SR_LBEG, lbeg, UINT32_MAX),
	SPECIAL_REGISTER(XTENSA_SR_LEND, lend, UINT32_MAX),
	SPECIAL_REGISTER(XTENSA_SR_LCOUNT, lcount, UINT32_MAX),
	SPECIAL_REGISTER(XTENSA_SR_SAR, sar, 0x3F),
	SPECIAL_REGISTER(XTENSA_SR_WINDOWBASE, windowbase, 0x7),
	SPECIAL_REGISTER(XTENSA_SR_WINDOWSTART, windowstart, 0xFF),
	SPECIAL_REGISTER(XTENSA_SR_IBREAKENABLE, ibreakenable, 0x3),
	SPECIAL_REGISTER(XTENSA_SR_IBREAKA0, ibreaka[0], UINT32_MAX),
	SPECIAL_REGISTER(XTENSA_SR_IBREAKA1, ibreaka[1], UINT32_MAX),
	SPECIAL_REGISTER(XTENSA_SR_DBREAKA0, dbreaka[0], UINT32_MAX),
	SPECIAL_REGISTER(XTENSA_SR_DBREAKA1, dbreaka[1], UINT32_MAX),
	SPECIAL_REGISTER(XTENSA_SR_DBREAKC0, dbreakc[0], 0xC000003F),
	SPECIAL_REGISTER(XTENSA_SR_DBREAKC1, dbreakc[1], 0xC000003F),
	SPECIAL_REGISTER(XTENSA_SR_EPC1, epc1, UINT32_MAX),
	SPECIAL_REGISTER(XTENSA_SR_EPC2, epc2, UINT32_MAX),
	SPECIAL_REGISTER(XTENSA_SR_EPC3, epc3, UINT32_MAX),
	SPECIAL_REGISTER(XTENSA_SR_DEPC, depc, UINT32_MAX),
	SPECIAL_REGISTER(XTENSA_SR_EPS2, eps2, 0x70FFF),
	SPECIAL_REGISTER(XTENSA_SR_EPS3, eps3, 0x70FFF),
	SPECIAL_REGISTER(XTENSA_SR_INTENABLE, intenable, 0x1F),
	SPECIAL_REGISTER(XTENSA_SR_PS, ps, 0x70FFF),
	SPECIAL_REGISTER(XTENSA_SR_EXCCAUSE, exccause, 0x3F),
	SPECIAL_REGISTER(XTENSA_SR_ICOUNT, icount, UINT32_MAX),
	SPECIAL_REGISTER(XTENSA_SR_ICOUNTLEVEL, icountlevel, 0xF),
	SPECIAL_REGISTER(XTENSA_SR_EXCVADDR, excvaddr, UINT32_MAX),
};

const size_t XTENSA_INSTRUCTION_COUNT = ARRAY_LENGTH(XTENSA_INSTRUCTIONS);

static const int32_t SIGNED_CONSTANTS[] = { -1, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 16, 32, 64, 128, 256 };
static const uint32_t UNSIGNED_CONSTANTS[] = { 32768, 65536, 2, 3, 4, 5, 6, 7, 8, 10, 12, 16, 32, 64, 128, 256 };

struct instruction_fields {
	uint32_t code;
	uint32_t t;
	uint32_t s;
	uint32_t r;
	uint32_t op1;
	uint32_t op2;
	uint32_t imm8;
};

uint32_t xtensa_code_get_size(uint32_t code) {
	return (code & 8) != 0 ? 2 : 3;
}

const struct xtensa_instruction *xtensa_code_decode(uint32_t code) {
	for (size_t i = 0; i < XTENSA_INSTRUCTION_COUNT; i++) {
		if ((code & XTENSA_INSTRUCTIONS[i].mask) == XTENSA_INSTRUCTIONS[i].code)
			return &XTENSA_INSTRUCTIONS[i];
	}
	return NULL;
}

static uint32_t sign_extend(uint32_t value, uint32_t bits) {
	uint32_t sign = 1U << (bits - 1);
	return ((value & ((sign << 1) - 1)) ^ sign) - sign;
}

static uint32_t *ar_get(struct xtensa_model *model, uint32_t number) {
	return &model->state.ar[(model->state.windowbase * 4 + number) % XTENSA_PHYSICAL_AR_COUNT];
}

static bool window_is_started(const struct xtensa_state *state, uint32_t base) {
	return (state->windowstart & (1U << (base % XTENSA_WINDOW_COUNT))) != 0;
}

static uint32_t interrupt_get_level(const struct xtensa_state *state) {
	uint32_t level = state->ps & DSP_PS_INTLEVEL;
	if ((state->ps & DSP_PS_EXCM) != 0 && level < EXCM_LEVEL)
		return EXCM_LEVEL;
	return level;
}

static void vector_enter(struct xtensa_model *model, uint32_t vector) {
	model->state.ps |= DSP_PS_EXCM;
	model->state.pc = vector;
	model->is_stopped = true;
}

static void exception_raise(struct xtensa_model *model, uint32_t cause) {
	struct xtensa_state *state = &model->state;
	uint32_t pc = state->pc;
	state->exccause = cause;
	if ((state->ps & DSP_PS_EXCM) != 0) {
		state->depc = pc;
		vector_enter(model, DSP_STATE_DOUBLE);
		return;
	}
	state->epc1 = pc;
	vector_enter(model, (state->ps & DSP_PS_UM) != 0 ? DSP_STATE_USER : DSP_STATE_KERNEL);
}

static void debug_raise(struct xtensa_model *model, uint32_t cause) {
	struct xtensa_state *state = &model->state;
	state->epc3 = state->pc;
	state->eps3 = state->ps;
	state->debugcause = cause;
	state->ps = (state->ps & ~DSP_PS_INTLEVEL) | DEBUG_LEVEL;
	vector_enter(model, DSP_STATE_DEBUG);
}

static void window_set_owner(struct xtensa_state *state, uint32_t base) {
	state->ps = (state->ps & ~XTENSA_PS_OWB) | (base << XTENSA_PS_OWB_SHIFT);
}

static bool window_can_change(const struct xtensa_state *state) {
	return (state->ps & (XTENSA_PS_WOE | DSP_PS_EXCM)) == XTENSA_PS_WOE;
}

/* Distance to the nearest live window among the used panes of four registers; 0 if there is none. */
static uint32_t window_find_conflict(const struct xtensa_state *state, uint32_t panes) {
	for (uint32_t distance = 1; distance <= panes; distance++) {
		if (window_is_started(state, state->windowbase + distance))
			return distance;
	}
	return 0;
}

static uint32_t overflow_get_vector(const struct xtensa_state *state, uint32_t owner) {
	if (window_is_started(state, owner + 1))
		return DSP_STATE_OVERFLOW4;
	return window_is_started(state, owner + 2) ? DSP_STATE_OVERFLOW8 : DSP_STATE_OVERFLOW12;
}

/* Section 4.7.1.3; panes is the highest used register number divided by 4. */
static bool window_check(struct xtensa_model *model, uint32_t panes) {
	struct xtensa_state *state = &model->state;
	uint32_t distance = window_find_conflict(state, panes);
	if (distance == 0 || !window_can_change(state))
		return true;
	uint32_t owner = state->windowbase + distance;
	window_set_owner(state, state->windowbase);
	state->epc1 = state->pc;
	state->windowbase = owner % XTENSA_WINDOW_COUNT;
	vector_enter(model, overflow_get_vector(state, owner));
	return false;
}

static bool code_read_byte(struct xtensa_model *model, uint32_t address, uint32_t *value) {
	uint32_t offset = address - model->code_address;
	if (offset < XTENSA_CODE_BYTES) {
		*value = model->code[offset];
		return true;
	}
	*value = 0;
	return false;
}

static bool code_fetch(struct xtensa_model *model, uint32_t *code) {
	uint32_t bytes[3] = { 0 };
	if (!code_read_byte(model, model->state.pc, &bytes[0]))
		return false;
	for (uint32_t i = 1; i < xtensa_code_get_size(bytes[0]); i++) {
		if (!code_read_byte(model, model->state.pc + i, &bytes[i]))
			return false;
	}
	*code = bytes[0] | (bytes[1] << 8) | (bytes[2] << 16);
	return true;
}

/* The hardware compares only the first byte of an access, the manual any of them. */
static bool data_is_watched(const struct xtensa_state *state, uint32_t address, uint32_t access) {
	for (uint32_t i = 0; i < BREAKPOINT_COUNT; i++) {
		uint32_t mask = state->dbreakc[i] | ~DBREAK_MASK;
		if ((state->dbreakc[i] & access) != 0 && state->dbreaka[i] == (address & mask))
			return true;
	}
	return false;
}

/* The core ignores the address bits below the access size. */
static uint8_t *data_access(struct xtensa_model *model, uint32_t address, uint32_t size, uint32_t access) {
	uint32_t aligned = address & ~(size - 1);
	if (interrupt_get_level(&model->state) < DEBUG_LEVEL && data_is_watched(&model->state, aligned, access)) {
		debug_raise(model, DSP_DEBUG_DBREAK);
		return NULL;
	}
	if (aligned - DSP_STATE_DATA_BASE < XTENSA_DATA_WORDS * 4)
		return (uint8_t *) model->data + (aligned - DSP_STATE_DATA_BASE);
	uint32_t code_address = model->code_address - DSP_STATE_CODE_BASE + DSP_NCW1_BASE;
	if (aligned - model->code_address < XTENSA_CODE_BYTES)
		return &model->code[aligned - model->code_address];
	if (aligned - code_address < XTENSA_CODE_BYTES)
		return &model->code[aligned - code_address];
	model->is_unpredictable = true;
	return NULL;
}

static bool data_load(struct xtensa_model *model, uint32_t address, uint32_t size, uint32_t *value) {
	const uint8_t *data = data_access(model, address, size, DBREAK_ON_LOAD);
	if (data == NULL)
		return false;
	*value = 0;
	for (uint32_t i = 0; i < size; i++)
		*value |= (uint32_t) data[i] << (i * 8);
	return true;
}

static void data_store(struct xtensa_model *model, uint32_t address, uint32_t size, uint32_t value) {
	uint8_t *data = data_access(model, address, size, DBREAK_ON_STORE);
	for (uint32_t i = 0; data != NULL && i < size; i++)
		data[i] = value >> (i * 8);
}

static uint32_t count_leading_zeros(uint32_t value) {
	return value == 0 ? 32 : __builtin_clz(value);
}

static uint32_t shift_right(uint32_t high, uint32_t low, uint32_t amount) {
	return (((uint64_t) high << 32) | low) >> amount;
}

static bool alu_execute(struct xtensa_model *model, uint32_t operation, const struct instruction_fields *f) {
	struct xtensa_state *state = &model->state;
	uint32_t s = *ar_get(model, f->s);
	uint32_t t = *ar_get(model, f->t);
	uint32_t *result = ar_get(model, f->r);
	uint32_t t_sign = (t & SIGN_BIT) != 0 ? UINT32_MAX : 0;
	uint32_t scale = f->op2 & 3;
	switch (operation) {
		case OP_AND:
			*result = s & t;
			return true;
		case OP_OR:
			*result = s | t;
			return true;
		case OP_XOR:
			*result = s ^ t;
			return true;
		case OP_ADD:
			*result = s + t;
			return true;
		case OP_ADDX:
			*result = (s << scale) + t;
			return true;
		case OP_SUB:
			*result = s - t;
			return true;
		case OP_SUBX:
			*result = (s << scale) - t;
			return true;
		case OP_NEG:
			*result = -t;
			return true;
		case OP_ABS:
			*result = t_sign != 0 ? -t : t;
			return true;
		case OP_SSR:
			state->sar = s & 31;
			return true;
		case OP_SSL:
			state->sar = 32 - (s & 31);
			return true;
		case OP_SSA8L:
			state->sar = (s & 3) * 8;
			return true;
		case OP_SSA8B:
			state->sar = 32 - (s & 3) * 8;
			return true;
		case OP_SSAI:
			state->sar = ((f->t & 1) << 4) | f->s;
			return true;
		case OP_NSA:
			*ar_get(model, f->t) = count_leading_zeros((s & SIGN_BIT) != 0 ? ~s : s) - 1;
			return true;
		case OP_NSAU:
			*ar_get(model, f->t) = count_leading_zeros(s);
			return true;
		case OP_SLLI:
			*result = shift_right(s, 0, ((f->op2 & 1) << 4) | f->t);
			return true;
		case OP_SRAI:
			*result = shift_right(t_sign, t, ((f->op2 & 1) << 4) | f->s);
			return true;
		case OP_SRLI:
			*result = t >> f->s;
			return true;
		case OP_SRC:
			*result = shift_right(s, t, state->sar);
			return true;
		case OP_SRL:
			*result = shift_right(0, t, state->sar);
			return true;
		case OP_SLL:
			*result = shift_right(s, 0, state->sar);
			return true;
		case OP_SRA:
			*result = shift_right(t_sign, t, state->sar);
			return true;
		case OP_EXTUI:
			*result = (t >> (((f->op1 & 1) << 4) | f->s)) & ((2U << f->op2) - 1);
			return true;
		case OP_SEXT:
			*result = sign_extend(s, f->t + 8);
			return true;
		case OP_MIN:
			*result = (int32_t) s < (int32_t) t ? s : t;
			return true;
		case OP_MAX:
			*result = (int32_t) s < (int32_t) t ? t : s;
			return true;
		case OP_MINU:
			*result = s < t ? s : t;
			return true;
		case OP_MAXU:
			*result = s < t ? t : s;
			return true;
		case OP_MOVEQZ:
			*result = t == 0 ? s : *result;
			return true;
		case OP_MOVNEZ:
			*result = t != 0 ? s : *result;
			return true;
		case OP_MOVLTZ:
			*result = t_sign != 0 ? s : *result;
			return true;
		case OP_MOVGEZ:
			*result = t_sign == 0 ? s : *result;
			return true;
		case OP_MOVI:
			*ar_get(model, f->t) = sign_extend((f->s << 8) | f->imm8, 12);
			return true;
		case OP_ADDI:
			*ar_get(model, f->t) = s + sign_extend(f->imm8, 8);
			return true;
		case OP_ADDMI:
			*ar_get(model, f->t) = s + (sign_extend(f->imm8, 8) << 8);
			return true;
		case OP_ADDI_N:
			*result = s + (f->t == 0 ? UINT32_MAX : f->t);
			return true;
		case OP_MOVI_N: {
			uint32_t value = ((f->t & 7) << 4) | f->r;
			*ar_get(model, f->s) = value >= 96 ? value - 128 : value;
			return true;
		}
		case OP_MOV_N:
			*ar_get(model, f->t) = s;
			return true;
	}
	return false;
}

static uint32_t memory_get_address(struct xtensa_model *model, uint32_t operation, const struct instruction_fields *f) {
	uint32_t s = *ar_get(model, f->s);
	switch (operation) {
		case OP_L32R:
			return ((model->state.pc + 3) & ~3U) + (0xFFFC0000U | ((f->code >> 8) << 2));
		case OP_L32E:
		case OP_S32E:
			return s - 64 + f->r * 4;
		case OP_L8UI:
		case OP_S8I:
			return s + f->imm8;
		case OP_L16UI:
		case OP_L16SI:
		case OP_S16I:
			return s + f->imm8 * 2;
		case OP_L32I_N:
		case OP_S32I_N:
			return s + f->r * 4;
	}
	return s + f->imm8 * 4;
}

static void memory_execute(struct xtensa_model *model, uint32_t operation, const struct instruction_fields *f) {
	uint32_t address = memory_get_address(model, operation, f);
	uint32_t *t = ar_get(model, f->t);
	uint32_t value;
	switch (operation) {
		case OP_L32E:
		case OP_L32R:
		case OP_L32I:
		case OP_L32I_N:
			data_load(model, address, 4, t);
			return;
		case OP_L8UI:
			data_load(model, address, 1, t);
			return;
		case OP_L16UI:
			data_load(model, address, 2, t);
			return;
		case OP_L16SI:
			if (data_load(model, address, 2, &value))
				*t = sign_extend(value, 16);
			return;
		case OP_S8I:
			data_store(model, address, 1, *t);
			return;
		case OP_S16I:
			data_store(model, address, 2, *t);
			return;
		case OP_S32E:
		case OP_S32I:
		case OP_S32I_N:
			data_store(model, address, 4, *t);
			return;
	}
}

static bool branch_is_taken(struct xtensa_model *model, uint32_t operation, const struct instruction_fields *f) {
	uint32_t s = *ar_get(model, f->s);
	uint32_t t = *ar_get(model, f->t);
	int32_t constant = SIGNED_CONSTANTS[f->r];
	uint32_t bit = ((f->r & 1) << 4) | f->t;
	switch (operation) {
		case OP_BEQZ:
		case OP_BEQZ_N:
			return s == 0;
		case OP_BNEZ:
		case OP_BNEZ_N:
			return s != 0;
		case OP_BLTZ:
			return (int32_t) s < 0;
		case OP_BGEZ:
			return (int32_t) s >= 0;
		case OP_BEQI:
			return (int32_t) s == constant;
		case OP_BNEI:
			return (int32_t) s != constant;
		case OP_BLTI:
			return (int32_t) s < constant;
		case OP_BGEI:
			return (int32_t) s >= constant;
		case OP_BLTUI:
			return s < UNSIGNED_CONSTANTS[f->r];
		case OP_BGEUI:
			return s >= UNSIGNED_CONSTANTS[f->r];
		case OP_BNONE:
			return (s & t) == 0;
		case OP_BANY:
			return (s & t) != 0;
		case OP_BALL:
			return (~s & t) == 0;
		case OP_BNALL:
			return (~s & t) != 0;
		case OP_BEQ:
			return s == t;
		case OP_BNE:
			return s != t;
		case OP_BLT:
			return (int32_t) s < (int32_t) t;
		case OP_BGE:
			return (int32_t) s >= (int32_t) t;
		case OP_BLTU:
			return s < t;
		case OP_BGEU:
			return s >= t;
		case OP_BBC:
			return ((s >> (t & 31)) & 1) == 0;
		case OP_BBS:
			return ((s >> (t & 31)) & 1) != 0;
		case OP_BBCI:
			return ((s >> bit) & 1) == 0;
		case OP_BBSI:
			return ((s >> bit) & 1) != 0;
	}
	return false;
}

static uint32_t branch_get_target(uint32_t pc, uint32_t operation, const struct instruction_fields *f) {
	switch (operation) {
		case OP_J:
			return pc + 4 + sign_extend(f->code >> 6, 18);
		case OP_BEQZ:
		case OP_BNEZ:
		case OP_BLTZ:
		case OP_BGEZ:
			return pc + 4 + sign_extend(f->code >> 12, 12);
		case OP_BEQZ_N:
		case OP_BNEZ_N:
			return pc + 4 + (((f->t & 3) << 4) | f->r);
	}
	return pc + 4 + sign_extend(f->imm8, 8);
}

static void call_execute(struct xtensa_model *model, uint32_t target, uint32_t increment) {
	struct xtensa_state *state = &model->state;
	if (!window_check(model, increment))
		return;
	uint32_t return_address = state->pc + 3;
	if (increment != 0) {
		return_address = (return_address & RETURN_ADDRESS_MASK) | (increment << 30);
		state->ps = (state->ps & ~XTENSA_PS_CALLINC) | (increment << XTENSA_PS_CALLINC_SHIFT);
	}
	*ar_get(model, increment * 4) = return_address;
	state->pc = target;
}

/* Measured: no window check here, the manual has one. The call has already checked these registers. */
static void entry_execute(struct xtensa_model *model, const struct instruction_fields *f) {
	struct xtensa_state *state = &model->state;
	uint32_t increment = (state->ps & XTENSA_PS_CALLINC) >> XTENSA_PS_CALLINC_SHIFT;
	if (f->s > ENTRY_REGISTER_LIMIT || !window_can_change(state)) {
		exception_raise(model, DSP_CAUSE_ILLEGAL);
		return;
	}
	*ar_get(model, increment * 4 + f->s) = *ar_get(model, f->s) - (f->code >> 12) * 8;
	state->windowbase = (state->windowbase + increment) % XTENSA_WINDOW_COUNT;
	state->windowstart |= 1U << state->windowbase;
	state->pc += 3;
}

/*
 * Measured: a live window in the 12 registers above the current ones turns the underflow vector into an overflow
 * one.
 */
static void window_return(struct xtensa_model *model) {
	static const uint16_t UNDERFLOW_VECTORS[] = {
		0, DSP_STATE_UNDERFLOW4, DSP_STATE_UNDERFLOW8, DSP_STATE_UNDERFLOW12
	};
	struct xtensa_state *state = &model->state;
	uint32_t return_address = *ar_get(model, 0);
	uint32_t increment = return_address >> 30;
	uint32_t owner = state->windowbase;
	uint32_t caller = 1;
	while (caller <= 3 && !window_is_started(state, owner - caller))
		caller++;
	if (increment == 0 || (caller <= 3 && caller != increment) || !window_can_change(state)) {
		exception_raise(model, DSP_CAUSE_ILLEGAL);
		return;
	}
	uint32_t conflict = window_find_conflict(state, 3);
	state->windowbase = (owner - increment) % XTENSA_WINDOW_COUNT;
	if (window_is_started(state, state->windowbase)) {
		state->windowstart &= ~(1U << owner);
		state->pc = (state->pc & ~RETURN_ADDRESS_MASK) | (return_address & RETURN_ADDRESS_MASK);
		return;
	}
	state->epc1 = state->pc;
	window_set_owner(state, owner);
	vector_enter(model, conflict == 0 ? UNDERFLOW_VECTORS[increment] : overflow_get_vector(state, owner + conflict));
}

static void move_stack_pointer(struct xtensa_model *model, const struct instruction_fields *f) {
	struct xtensa_state *state = &model->state;
	bool caller_is_live = false;
	for (uint32_t distance = 1; distance <= 3; distance++)
		caller_is_live |= window_is_started(state, state->windowbase - distance);
	if (!caller_is_live) {
		exception_raise(model, DSP_CAUSE_ALLOCA);
		return;
	}
	*ar_get(model, f->t) = *ar_get(model, f->s);
	state->pc += 3;
}

static void window_handler_return(struct xtensa_state *state, bool is_overflow) {
	uint32_t window = 1U << state->windowbase;
	state->windowstart = is_overflow ? state->windowstart & ~window : state->windowstart | window;
	state->windowbase = ((state->ps & XTENSA_PS_OWB) >> XTENSA_PS_OWB_SHIFT) % XTENSA_WINDOW_COUNT;
	state->ps &= ~DSP_PS_EXCM;
	state->pc = state->epc1;
}

static void interrupt_return(struct xtensa_model *model, uint32_t level) {
	struct xtensa_state *state = &model->state;
	switch (level) {
		case 2:
			state->pc = state->epc2;
			state->ps = state->eps2;
			return;
		case 3:
			state->pc = state->epc3;
			state->ps = state->eps3;
			return;
	}
	model->is_unpredictable = true;
}

static bool control_execute(struct xtensa_model *model, uint32_t operation, const struct instruction_fields *f) {
	struct xtensa_state *state = &model->state;
	uint32_t s = *ar_get(model, f->s);
	switch (operation) {
		case OP_ILL:
			exception_raise(model, DSP_CAUSE_ILLEGAL);
			return true;
		case OP_SYSCALL:
			exception_raise(model, DSP_CAUSE_SYSCALL);
			return true;
		case OP_RET:
			state->pc = *ar_get(model, 0);
			return true;
		case OP_JX:
			state->pc = s;
			return true;
		case OP_CALLX:
			call_execute(model, s, f->t & 3);
			return true;
		case OP_CALL:
			call_execute(model, (state->pc & ~3U) + 4 + (sign_extend(f->code >> 6, 18) << 2), f->t & 3);
			return true;
		case OP_ENTRY:
			entry_execute(model, f);
			return true;
		case OP_RETW:
			window_return(model);
			return true;
		case OP_MOVSP:
			move_stack_pointer(model, f);
			return true;
		case OP_RFE:
			state->ps &= ~DSP_PS_EXCM;
			state->pc = state->epc1;
			return true;
		case OP_RFDE:
			state->pc = state->depc;
			return true;
		case OP_RFWO:
		case OP_RFWU:
			window_handler_return(state, operation == OP_RFWO);
			return true;
		case OP_RFI:
			interrupt_return(model, f->s);
			return true;
	}
	return false;
}

static void loop_start(struct xtensa_model *model, uint32_t operation, const struct instruction_fields *f) {
	struct xtensa_state *state = &model->state;
	uint32_t count = *ar_get(model, f->s);
	bool is_skipped = (operation == OP_LOOPNEZ && count == 0) || (operation == OP_LOOPGTZ && (int32_t) count <= 0);
	state->lcount = count - 1;
	state->lbeg = state->pc + 3;
	state->lend = state->pc + 4 + f->imm8;
	state->pc = is_skipped ? state->lend : state->lbeg;
}

/* Registers that exist but depend on time, interrupts or the state monitor. */
static bool special_register_is_unmodelled(uint32_t number) {
	switch (number) {
		case XTENSA_SR_CONFIGID0:
		case XTENSA_SR_EPC4:
		case XTENSA_SR_EPS4:
		case XTENSA_SR_CONFIGID1:
		case XTENSA_SR_EXCSAVE4:
		case XTENSA_SR_INTERRUPT:
		case XTENSA_SR_INTCLEAR:
		case XTENSA_SR_DEBUGCAUSE:
		case XTENSA_SR_CCOUNT:
		case XTENSA_SR_CCOMPARE0:
		case XTENSA_SR_CCOMPARE1:
			return true;
	}
	return false;
}

/* A read of the number gives INTERRUPT, a write sets software interrupts. */
static void interrupt_register_execute(struct xtensa_state *state, uint32_t operation, uint32_t *t) {
	if (operation == OP_RSR) {
		*t = state->interrupt;
	} else {
		state->interrupt |= *t & DSP_INTERRUPT_SOFTWARE;
	}
}

/* The state monitor leaves its own values in these registers, so only a value of the program is predictable. */
static void excsave_execute(struct xtensa_model *model, uint32_t operation, uint32_t index, uint32_t *t) {
	uint32_t written = *t;
	if (operation != OP_WSR) {
		if ((model->excsave_written & (1U << index)) == 0) {
			model->is_unpredictable = true;
			return;
		}
		*t = model->excsave[index];
	}
	if (operation != OP_RSR) {
		model->excsave[index] = written;
		model->excsave_written |= 1U << index;
	}
}

static void special_register_execute(
	struct xtensa_model *model,
	uint32_t operation,
	const struct instruction_fields *f
) {
	uint32_t number = (f->code >> 8) & 0xFF;
	uint32_t *t = ar_get(model, f->t);
	uint32_t written = *t;
	const struct special_register *reg = SPECIAL_REGISTERS;
	while (reg < SPECIAL_REGISTERS + ARRAY_LENGTH(SPECIAL_REGISTERS) && reg->number != number)
		reg++;
	if (reg == SPECIAL_REGISTERS + ARRAY_LENGTH(SPECIAL_REGISTERS)) {
		if (number == XTENSA_SR_INTERRUPT && operation != OP_XSR) {
			interrupt_register_execute(&model->state, operation, t);
		} else if (number == XTENSA_SR_INTCLEAR && operation == OP_WSR) {
			model->state.interrupt &= ~*t;
		} else if (number >= XTENSA_SR_EXCSAVE1 && number < XTENSA_SR_EXCSAVE4) {
			excsave_execute(model, operation, number - XTENSA_SR_EXCSAVE1, t);
		} else if (special_register_is_unmodelled(number)) {
			model->is_unpredictable = true;
		} else if (operation != OP_WSR) {
			*t = 0;
		}
		return;
	}
	uint32_t *value = (uint32_t *) ((uint8_t *) &model->state + reg->offset);
	if (operation != OP_WSR)
		*t = *value;
	if (operation != OP_RSR)
		*value = written & reg->mask;
}

static void user_register_execute(struct xtensa_model *model, uint32_t operation, const struct instruction_fields *f) {
	uint32_t number = operation == OP_RUR ? (f->s << 4) | f->t : (f->code >> 8) & 0xFF;
	uint32_t *ar = ar_get(model, operation == OP_RUR ? f->r : f->t);
	size_t i = 0;
	while (i < DSP_HIFI_REGISTER_COUNT && HIFI_USER_REGISTERS[i] != number)
		i++;
	if (model->hifi == NULL) {
		model->is_unpredictable = true;
	} else if (i == DSP_HIFI_REGISTER_COUNT) {
		exception_raise(model, DSP_CAUSE_ILLEGAL);
	} else if (operation == OP_RUR) {
		*ar = model->hifi->ur[number];
	} else {
		model->hifi->ur[number] = *ar & (UINT32_MAX >> (32 - HIFI_USER_REGISTER_WIDTHS[i]));
	}
}

static void simple_execute(struct xtensa_model *model, uint32_t operation, const struct instruction_fields *f) {
	struct xtensa_state *state = &model->state;
	if (operation == OP_ROTW) {
		state->windowbase = (state->windowbase + f->t) % XTENSA_WINDOW_COUNT;
	} else if (operation == OP_RSIL) {
		*ar_get(model, f->t) = state->ps;
		state->ps = (state->ps & ~DSP_PS_INTLEVEL) | f->s;
	} else if (operation == OP_RSR || operation == OP_WSR || operation == OP_XSR) {
		special_register_execute(model, operation, f);
	} else if (operation == OP_RUR || operation == OP_WUR) {
		user_register_execute(model, operation, f);
	} else if (!alu_execute(model, operation, f)) {
		memory_execute(model, operation, f);
	}
}

static uint32_t instruction_get_used_panes(
	const struct xtensa_instruction *instruction,
	const struct instruction_fields *f
) {
	uint32_t highest = 0;
	if ((instruction->uses & XTENSA_USES_R) != 0)
		highest = f->r;
	if ((instruction->uses & XTENSA_USES_S) != 0 && f->s > highest)
		highest = f->s;
	if ((instruction->uses & XTENSA_USES_T) != 0 && f->t > highest)
		highest = f->t;
	return highest / 4;
}

/* The first instruction of a loop has to lie inside one aligned 32-bit word. */
static bool loop_start_is_aligned(struct xtensa_model *model, uint32_t lbeg) {
	uint32_t first_byte;
	return code_read_byte(model, lbeg, &first_byte) && lbeg % 4 + xtensa_code_get_size(first_byte) <= 4;
}

/* Returns the address of the next instruction and counts a pass of the loop that ends here. */
static uint32_t loop_get_next_pc(struct xtensa_model *model, uint32_t next_pc) {
	struct xtensa_state *state = &model->state;
	if (next_pc != state->lend || state->lcount == 0 || (state->ps & DSP_PS_EXCM) != 0)
		return next_pc;
	model->is_unpredictable |= !loop_start_is_aligned(model, state->lbeg);
	state->lcount--;
	return state->lbeg;
}

static void hifi_execute(struct xtensa_model *model, uint32_t code) {
	if (hifi_is_legal(code) && !window_check(model, hifi_get_highest_register(code) / 4))
		return;
	if (model->hifi == NULL || !hifi_is_legal(code)) {
		model->is_unpredictable = true;
		return;
	}
	uint32_t next_pc = loop_get_next_pc(model, model->state.pc + 3);
	for (uint32_t i = 0; i < DSP_AR_COUNT; i++)
		model->hifi->ar[i] = *ar_get(model, i);
	hifi_model_execute(model->hifi, code);
	for (uint32_t i = 0; i < DSP_AR_COUNT; i++)
		*ar_get(model, i) = model->hifi->ar[i];
	model->state.pc = next_pc;
}

static void instruction_execute(struct xtensa_model *model, uint32_t code) {
	struct xtensa_state *state = &model->state;
	if (hifi_has_code(code)) {
		hifi_execute(model, code);
		return;
	}
	const struct xtensa_instruction *instruction = xtensa_code_decode(code);
	if (instruction == NULL) {
		exception_raise(model, DSP_CAUSE_ILLEGAL);
		return;
	}
	if (instruction->operation == OP_NOT_MODELLED || instruction->operation == OP_WAITI) {
		model->is_unpredictable = true;
		return;
	}
	const struct instruction_fields f = {
		code, (code >> 4) & 15, (code >> 8) & 15, (code >> 12) & 15, (code >> 16) & 15, code >> 20, code >> 16
	};
	if (!window_check(model, instruction_get_used_panes(instruction, &f)))
		return;
	uint32_t next_pc = state->pc + xtensa_code_get_size(code);
	bool ends_loop = next_pc == state->lend && state->lcount != 0 && (state->ps & DSP_PS_EXCM) == 0;
	if (instruction->class == XTENSA_CLASS_LOOP) {
		model->is_unpredictable |= ends_loop;
		loop_start(model, instruction->operation, &f);
		return;
	}
	if (control_execute(model, instruction->operation, &f)) {
		model->is_unpredictable |= ends_loop && !model->is_stopped;
		return;
	}
	bool is_taken = instruction->operation == OP_J || branch_is_taken(model, instruction->operation, &f);
	if (is_taken) {
		model->is_unpredictable |= ends_loop;
		state->pc = branch_get_target(state->pc, instruction->operation, &f);
		return;
	}
	bool changes_special = instruction->class == XTENSA_CLASS_SPECIAL;
	simple_execute(model, instruction->operation, &f);
	if (model->is_stopped)
		return;
	model->is_unpredictable |= ends_loop && changes_special;
	state->pc = ends_loop ? loop_get_next_pc(model, next_pc) : next_pc;
}

static bool interrupt_take(struct xtensa_model *model) {
	struct xtensa_state *state = &model->state;
	uint32_t pending = state->interrupt & state->intenable;
	uint32_t level = interrupt_get_level(state);
	if ((pending & LEVEL2_INTERRUPTS) != 0 && level < 2) {
		state->epc2 = state->pc;
		state->eps2 = state->ps;
		state->ps = (state->ps & ~DSP_PS_INTLEVEL) | 2;
		vector_enter(model, DSP_STATE_LEVEL2);
		return true;
	}
	if ((pending & LEVEL1_INTERRUPTS) != 0 && level < 1) {
		exception_raise(model, DSP_CAUSE_LEVEL1_INTERRUPT);
		return true;
	}
	return false;
}

/* All debug events of one instruction are reported together. */
static uint32_t debug_get_cause(const struct xtensa_state *state, uint32_t code, bool is_counted) {
	uint32_t cause = 0;
	if (is_counted && state->icount == UINT32_MAX)
		cause |= DSP_DEBUG_ICOUNT;
	for (uint32_t i = 0; i < BREAKPOINT_COUNT; i++) {
		if ((state->ibreakenable & (1U << i)) != 0 && state->ibreaka[i] == state->pc)
			cause |= DSP_DEBUG_IBREAK;
	}
	const struct xtensa_instruction *instruction = xtensa_code_decode(code);
	if (instruction != NULL && instruction->operation == OP_BREAK)
		cause |= DSP_DEBUG_BREAK;
	if (instruction != NULL && instruction->operation == OP_BREAK_N)
		cause |= DSP_DEBUG_BREAK_NARROW;
	return cause;
}

/* Section 4.4.1.11 gives the order: interrupts, debug events, then the instruction itself. */
void xtensa_model_step(struct xtensa_model *model) {
	struct xtensa_state *state = &model->state;
	uint32_t code;
	model->steps++;
	if (interrupt_take(model))
		return;
	bool is_counted = interrupt_get_level(state) < state->icountlevel;
	if (!code_fetch(model, &code)) {
		model->is_unpredictable = true;
		return;
	}
	uint32_t debug_cause = debug_get_cause(state, code, is_counted);
	if (debug_cause != 0 && interrupt_get_level(state) < DEBUG_LEVEL) {
		debug_raise(model, debug_cause);
		return;
	}
	instruction_execute(model, code);
	if (is_counted && !model->is_stopped)
		state->icount++;
}

bool xtensa_model_run(struct xtensa_model *model, uint32_t max_steps) {
	model->is_stopped = false;
	model->is_unpredictable = false;
	model->steps = 0;
	while (!model->is_stopped && !model->is_unpredictable && model->steps < max_steps)
		xtensa_model_step(model);
	return model->is_stopped && !model->is_unpredictable;
}
