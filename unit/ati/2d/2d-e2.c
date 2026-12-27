#include <pmb887x.h>
#include <string.h>

#include "ati/2d/2d.h"
#include "test.h"

#define SECOND_SOURCE 0x112800U
#define SCALE_UNITY 0x1000U
#define SCALE_SOURCE_SIZE 4U
#define SRC2_NEXT_ROW 4U
#define E2_DSTBLEND_ZERO_INV (W218X_E2_ARITHMETIC_CNTL_DSTBLEND_ZERO | W218X_E2_ARITHMETIC_CNTL_DSTBLEND_INV)
#define E2_SOURCE_ALPHA_BLEND \
	(W218X_E2_ARITHMETIC_CNTL_CLAMP | W218X_E2_ARITHMETIC_CNTL_SRCBLEND_GLOBALALPHA | E2_DSTBLEND_ZERO_INV)
#define E2_SRC2_ALPHA_BLEND \
	(W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2 | W218X_E2_ARITHMETIC_CNTL_SRCBLEND_SRC2ALPHA | \
		E2_DSTBLEND_ZERO_INV)
#define E2_DST_ALPHA_BLEND \
	(W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2 | W218X_E2_ARITHMETIC_CNTL_SRCBLEND_DSTALPHA | \
		E2_DSTBLEND_ZERO_INV)

struct e2_arithmetic_case {
	const char *name;
	uint32_t e2_arithmetic_cntl;
	bool swap_sources;
	uint16_t expected[6];
};

struct e2_alpha_case {
	const char *name;
	uint32_t e2_arithmetic_cntl;
	uint32_t global_alpha;
	const uint16_t *destination;
	uint16_t expected[6];
};

struct e2_weight_case {
	const char *name;
	uint32_t e2_arithmetic_cntl;
	uint32_t global_alpha;
	uint16_t expected[16];
};

struct e2_grey_case {
	const char *name;
	uint32_t e2_arithmetic_cntl;
	uint32_t global_alpha;
	uint16_t expected[4];
};

struct e2_argb_arithmetic_case {
	const char *name;
	uint32_t dst_datatype;
	uint32_t e2_arithmetic_cntl;
	uint16_t expected[6];
};

struct e2_conversion_case {
	const char *name;
	uint32_t opcode;
	const uint16_t *src1;
	const uint16_t *src2;
	uint16_t expected[16];
};

struct argb_blend_case {
	const char *name;
	uint32_t dst_datatype;
	uint32_t e2_arithmetic_cntl;
	uint32_t global_alpha;
	const uint16_t *src2;
	const uint16_t *destination;
	uint16_t expected[8];
};

struct alpha_plane_case {
	const char *name;
	uint16_t brush;
	uint16_t destination;
	uint32_t gmc_extra;
	uint16_t expected[16];
};

static const uint16_t E2_SRC1[6] = { 0x0841, 0xF800, 0x07E0, 0x001F, 0x8410, 0xFFFF };

static const uint16_t E2_SRC2[6] = { 0x0841, 0x1000, 0x0020, 0x0001, 0x8410, 0x0000 };

static const struct e2_arithmetic_case E2_ARITHMETIC_CASES[] = {
	{ "SRC1_ADD_SRC2 with CLAMP saturates each RGB565 channel",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_ADD_SRC2 | W218X_E2_ARITHMETIC_CNTL_CLAMP, false,
		{ 0x1082, 0xF800, 0x07E0, 0x001F, 0xFFFF, 0xFFFF } },
	{ "SRC1_ADD_SRC2 without CLAMP wraps each channel",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_ADD_SRC2, false, { 0x1082, 0x0800, 0x0000, 0x0000, 0x0000, 0xFFFF } },
	{ "SRC1_SUB_SRC2 without CLAMP gives SRC2 - SRC1 per channel, wrapped",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_SUB_SRC2, false, { 0x0000, 0x1800, 0x0040, 0x0002, 0x0000, 0x0821 } },
	{ "SRC1_SUB_SRC2 with CLAMP turns negative channels into 0",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_SUB_SRC2 | W218X_E2_ARITHMETIC_CNTL_CLAMP, false,
		{ 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000 } },
	{ "SRC1_SUB_SRC2 with CLAMP keeps positive channel differences",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_SUB_SRC2 | W218X_E2_ARITHMETIC_CNTL_CLAMP, true,
		{ 0x0000, 0xE800, 0x07C0, 0x001E, 0x0000, 0xFFFF } },
};

static const uint16_t E2_ALPHA_SRC2[6] = { 0xFFFF, 0xF800, 0x07E0, 0x001F, 0x8410, 0x0842 };

static const uint16_t E2_ALPHA_DST[6] = { 0x0000, 0x0000, 0x0000, 0x0000, 0x0841, 0x0000 };

static const uint16_t E2_BLEND_DST[6] = { 0x0000, 0x07FF, 0xF81F, 0xFFE0, 0x0841, 0xFFFF };

static const struct e2_alpha_case E2_ALPHA_CASES[] = {
	{ "GLBALP_ADD_SRC2: SRC2 + GLOBAL_ALPHA bytes 0/1/2 for R/G/B, clamped",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_GLBALP_ADD_SRC2 | W218X_E2_ARITHMETIC_CNTL_CLAMP, 0x0F030201, E2_ALPHA_DST,
		{ 0xFFFF, 0xF843, 0x0FE3, 0x085F, 0x8C53, 0x1085 } },
	{ "GLBALP_SUB_SRC2: SRC2 - GLOBAL_ALPHA per channel, clamped",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_GLBALP_SUB_SRC2 | W218X_E2_ARITHMETIC_CNTL_CLAMP, 0x07070707, E2_ALPHA_DST,
		{ 0xC718, 0xC000, 0x0700, 0x0018, 0x4B29, 0x0000 } },
	{ "DST_CADDBLEND_SRC2, alpha 0: DST + SRC2 / 16",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_CADDBLEND_SRC2 | E2_SOURCE_ALPHA_BLEND, 0, E2_ALPHA_DST,
		{ 0x0861, 0x0800, 0x0060, 0x0001, 0x1082, 0x0000 } },
	{ "DST_CADDBLEND_SRC2, alpha 1/3/7 for R/G/B: DST + SRC2 * (alpha + 1) / 16, truncated",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_CADDBLEND_SRC2 | E2_SOURCE_ALPHA_BLEND, 0x0F070301, E2_ALPHA_DST,
		{ 0x19EF, 0x1800, 0x01E0, 0x000F, 0x1949, 0x0001 } },
	{ "DST_CADDBLEND_SRC2, alpha 0xFF uses bits 3:0: DST + SRC2, clamped",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_CADDBLEND_SRC2 | E2_SOURCE_ALPHA_BLEND, 0xFFFFFFFF, E2_ALPHA_DST,
		{ 0xFFFF, 0xF800, 0x07E0, 0x001F, 0x8C51, 0x0842 } },
	{ "DST_SADDBLEND_SRC2, alpha 0 keeps DST",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2 | E2_SOURCE_ALPHA_BLEND, 0, E2_BLEND_DST,
		{ 0x0000, 0x07FF, 0xF81F, 0xFFE0, 0x0841, 0xFFFF } },
	{ "DST_SADDBLEND_SRC2, alpha 3: SRC2 * 4/16 + DST * 12/16, truncated",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2 | E2_SOURCE_ALPHA_BLEND, 0x03030303, E2_BLEND_DST,
		{ 0x39E7, 0x3DF7, 0xB9F7, 0xBDE7, 0x2124, 0xBDF7 } },
	{ "DST_SADDBLEND_SRC2, alpha 7: the average of SRC2 and DST",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2 | E2_SOURCE_ALPHA_BLEND, 0x07070707, E2_BLEND_DST,
		{ 0x7BEF, 0x7BEF, 0x7BEF, 0x7BEF, 0x4228, 0x8410 } },
	{ "DST_SADDBLEND_SRC2, alpha 0xB: SRC2 * 12/16 + DST * 4/16",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2 | E2_SOURCE_ALPHA_BLEND, 0x0B0B0B0B, E2_BLEND_DST,
		{ 0xBDF7, 0xB9E7, 0x3DE7, 0x39F7, 0x630C, 0x4229 } },
	{ "DST_SADDBLEND_SRC2, alpha 0xF gives SRC2",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2 | E2_SOURCE_ALPHA_BLEND, 0x0F0F0F0F, E2_BLEND_DST,
		{ 0xFFFF, 0xF800, 0x07E0, 0x001F, 0x8410, 0x0842 } },
	{ "DST_CSUBBLEND_SRC2, alpha 7: SRC2 / 2 - DST, clamped",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_CSUBBLEND_SRC2 | E2_SOURCE_ALPHA_BLEND, 0x07070707, E2_ALPHA_DST,
		{ 0x7BEF, 0x7800, 0x03E0, 0x000F, 0x39C7, 0x0021 } },
	{ "SRCBLEND_INV: DST_SADDBLEND_SRC2 with alpha 3 blends like alpha 0xC",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2 | E2_SOURCE_ALPHA_BLEND |
			W218X_E2_ARITHMETIC_CNTL_SRCBLEND_INV, 0x03030303, E2_BLEND_DST,
		{ 0xCE79, 0xC965, 0x2E65, 0x2979, 0x6B4D, 0x31A7 } },
	{ "SRCBLEND_INV: alpha 0 gives SRC2",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2 | E2_SOURCE_ALPHA_BLEND |
			W218X_E2_ARITHMETIC_CNTL_SRCBLEND_INV, 0, E2_BLEND_DST,
		{ 0xFFFF, 0xF800, 0x07E0, 0x001F, 0x8410, 0x0842 } },
	{ "SRCBLEND_INV: alpha 0xF keeps DST",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2 | E2_SOURCE_ALPHA_BLEND |
			W218X_E2_ARITHMETIC_CNTL_SRCBLEND_INV, 0x0F0F0F0F, E2_BLEND_DST,
		{ 0x0000, 0x07FF, 0xF81F, 0xFFE0, 0x0841, 0xFFFF } },
	{ "SRCBLEND_INV: DST_CADDBLEND_SRC2 with alpha 3 adds SRC2 * 13/16, clamped",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_CADDBLEND_SRC2 | E2_SOURCE_ALPHA_BLEND |
			W218X_E2_ARITHMETIC_CNTL_SRCBLEND_INV, 0x03030303, E2_BLEND_DST,
		{ 0xCE79, 0xCFFF, 0xFE7F, 0xFFF9, 0x738E, 0xFFFF } },
};

static const uint16_t E2_WEIGHT_SRC2[16] = {
	0x0000, 0x8210, 0xFBFF, 0x0000, 0x0000, 0x8210, 0xFBFF, 0x4108,
	0xC318, 0xFBFF, 0x8210, 0x2084, 0x0821, 0xF3DE, 0x514A, 0xA294,
};

static const uint16_t E2_WEIGHT_DST[16] = {
	0x0000, 0x0000, 0x0000, 0x8210, 0xFBFF, 0x8210, 0xFBFF, 0xC318,
	0x4108, 0x8210, 0xFBFF, 0x2084, 0xF3DE, 0x0821, 0xA294, 0x514A,
};

static const struct e2_weight_case E2_WEIGHT_CASES[] = {
	{ "DST_CADDBLEND_SRC2, both blends global alpha a: (SRC2 * (a + 1) + DST * (a + 1)) / 16, wrapped",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_CADDBLEND_SRC2 | W218X_E2_ARITHMETIC_CNTL_SRCBLEND_GLOBALALPHA |
			W218X_E2_ARITHMETIC_CNTL_DSTBLEND_GLOBALALPHA,
		0x000F0700, {
			0x0000, 0x0910, 0x09FF, 0x0910, 0x09FF, 0x1200, 0x1BFE, 0x1200,
			0x1200, 0x12EF, 0x12EF, 0x0088, 0x09FF, 0x09FF, 0x09FE, 0x09FE,
		} },
	{ "DST_CADDBLEND_SRC2, both blends global alpha, CLAMP saturates",
		W218X_E2_ARITHMETIC_CNTL_CLAMP | W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_CADDBLEND_SRC2 |
			W218X_E2_ARITHMETIC_CNTL_SRCBLEND_GLOBALALPHA |
			W218X_E2_ARITHMETIC_CNTL_DSTBLEND_GLOBALALPHA,
		0x000F0700, {
			0x0000, 0x0910, 0x09FF, 0x0910, 0x09FF, 0x121F, 0x1BFF, 0x121F,
			0x121F, 0x12FF, 0x12FF, 0x0088, 0x09FF, 0x09FF, 0x09FE, 0x09FE,
		} },
	{ "DST_CADDBLEND_SRC2, both blends zero: each weighs 1/16, (SRC2 + DST) / 16",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_CADDBLEND_SRC2 | W218X_E2_ARITHMETIC_CNTL_SRCBLEND_ZERO |
			W218X_E2_ARITHMETIC_CNTL_DSTBLEND_ZERO,
		0x000F0700, {
			0x0000, 0x0821, 0x0821, 0x0821, 0x0821, 0x1042, 0x1863, 0x1042,
			0x1042, 0x1042, 0x1042, 0x0000, 0x0821, 0x0821, 0x0821, 0x0821,
		} },
	{ "DST_CADDBLEND_SRC2, SRCBLEND zero, DSTBLEND global alpha inverted: (SRC2 + DST * (16 - a)) / 16, clamped",
		W218X_E2_ARITHMETIC_CNTL_CLAMP | W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_CADDBLEND_SRC2 |
			W218X_E2_ARITHMETIC_CNTL_SRCBLEND_ZERO |
			W218X_E2_ARITHMETIC_CNTL_DSTBLEND_GLOBALALPHA | W218X_E2_ARITHMETIC_CNTL_DSTBLEND_INV,
		0x00010B03, {
			0x0000, 0x0821, 0x0821, 0x68AF, 0xC93D, 0x70D0, 0xD97F, 0xA117,
			0x4089, 0x70D0, 0xD15E, 0x1824, 0xC13C, 0x1042, 0x80D3, 0x488A,
		} },
	{ "DST_CSUBBLEND_SRC2, both blends global alpha: (SRC2 * (a + 1) - DST * (a + 1)) / 16 rounded down, wrapped",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_CSUBBLEND_SRC2 | W218X_E2_ARITHMETIC_CNTL_SRCBLEND_GLOBALALPHA |
			W218X_E2_ARITHMETIC_CNTL_DSTBLEND_GLOBALALPHA,
		0x00010B03, {
			0x0000, 0x2182, 0x3AE3, 0xE69E, 0xC51C, 0x0000, 0x0000, 0xE69E,
			0x2182, 0x1961, 0xE69E, 0x0000, 0xC55C, 0x3AA3, 0xEF1E, 0x10E1,
		} },
};

static const uint16_t E2_GREY_SRC1[4] = { 0x0100, 0x80F0, 0x0F7F, 0x40FF };

static const uint16_t E2_GREY_SRC2[4] = { 0x0201, 0x8020, 0xF181, 0x40FF };

static const struct e2_grey_case E2_GREY_CASES[] = {
	{ "SRC1_ADD_SRC2 with CLAMP adds each byte, saturating at 0xFF",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_ADD_SRC2 | W218X_E2_ARITHMETIC_CNTL_CLAMP, 0,
		{ 0x0301, 0xFFFF, 0xFFFF, 0x80FF } },
	{ "SRC1_SUB_SRC2 without CLAMP gives SRC2 - SRC1 per byte, wrapped",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_SUB_SRC2, 0, { 0x0101, 0x0030, 0xE202, 0x0000 } },
	{ "DST_SADDBLEND_SRC2 takes the alpha from GLOBAL_ALPHA byte 0: alpha 7 averages SRC2 and DST",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2 | W218X_E2_ARITHMETIC_CNTL_CLAMP, 0x00000007,
		{ 0x1F1E, 0x5E2E, 0x965E, 0x3E9D } },
	{ "DST_SADDBLEND_SRC2 ignores GLOBAL_ALPHA bytes 1 and 2: alpha 0 keeps DST",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2 | W218X_E2_ARITHMETIC_CNTL_CLAMP, 0x00070700,
		{ 0x3C3C, 0x3C3C, 0x3C3C, 0x3C3C } },
};

static const uint16_t E2_ARGB_SRC1[6] = { 0x1111, 0x8F00, 0x00F8, 0xF0F0, 0x8000, 0x7FFF };

static const uint16_t E2_ARGB_SRC2[6] = { 0x2222, 0x8180, 0x0018, 0x1F1F, 0x8000, 0x0421 };

static const struct e2_argb_arithmetic_case E2_ARGB_ARITHMETIC_CASES[] = {
	{ "ARGB4444 SRC1_SUB_SRC2 with CLAMP stops each nibble at 0",
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_444,
		W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_SUB_SRC2 | W218X_E2_ARITHMETIC_CNTL_CLAMP,
		{ 0x1111, 0x0080, 0x0000, 0x0F0F, 0x0000, 0x0000 } },
	{ "ARGB1555 SRC1_ADD_SRC2 with CLAMP saturates each channel, the alpha bit included",
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_1555,
		W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_ADD_SRC2 | W218X_E2_ARITHMETIC_CNTL_CLAMP,
		{ 0x3333, 0x8FE0, 0x00FF, 0xFFFF, 0x8000, 0x7FFF } },
	{ "ARGB1555 SRC1_SUB_SRC2 gives SRC2 - SRC1 per channel, wrapped",
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_1555, W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_SUB_SRC2,
		{ 0x1131, 0x7680, 0x0320, 0xAE2F, 0x0000, 0x0842 } },
};

static const uint16_t E2_LEVELS[16] = {
	0xFFF0, 0xFFF1, 0xFFF2, 0xFFF3, 0xFFF4, 0xFFF5, 0xFFF6, 0xFFF7,
	0xFFF8, 0xFFF9, 0xFFFA, 0xFFFB, 0xFFFC, 0xFFFD, 0xFFFE, 0xFFFF,
};

static const uint16_t E2_BYTES1[16] = {
	0x0000, 0x0001, 0x0002, 0x0010, 0x0020, 0x0040, 0x0800, 0x1000,
	0x8000, 0xFFFF, 0x1234, 0x5678, 0x9ABC, 0xDEF0, 0x00FF, 0xFF00,
};

static const uint16_t E2_BYTES2[16] = {
	0xFF00, 0x00FF, 0xDEF0, 0x9ABC, 0x5678, 0x1234, 0xFFFF, 0x8000,
	0x1000, 0x0800, 0x0040, 0x0020, 0x0010, 0x0002, 0x0001, 0x0000,
};

static const struct e2_conversion_case E2_CONVERSION_CASES[] = {
	{ "LF_SRC2 writes 0", W218X_E2_ARITHMETIC_CNTL_OPCODE_LF_SRC2, E2_BYTES1, E2_BYTES2, { 0 } },
	{ "SRC1_4BPPCPYWEXP: SRC1 bits 3:0 n give R = B = n >> 2 and G = n, SRC2 is unused",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_4BPPCPYWEXP, E2_LEVELS, E2_BYTES2, {
			0x0000, 0x0020, 0x0040, 0x0060, 0x0881, 0x08A1, 0x08C1, 0x08E1,
			0x1102, 0x1122, 0x1142, 0x1162, 0x1983, 0x19A3, 0x19C3, 0x19E3,
		} },
	{ "DELTA: pixel n = SRC2 byte n - SRC1 byte n, sign-extended to 16 bits",
		W218X_E2_ARITHMETIC_CNTL_OPCODE_DELTA, E2_BYTES1, E2_BYTES2, {
			0x0000, 0x00FF, 0x00FE, 0x0000, 0x00EE, 0x00DE, 0x00AC, 0x009A,
			0x0058, 0x0056, 0xFFF4, 0x0012, 0x00FF, 0x00F7, 0x0000, 0x0070,
		} },
};

static const uint16_t ARGB4444_SRC2[8] = { 0x0FFF, 0x3FFF, 0x7FFF, 0xBFFF, 0xFFFF, 0x7F00, 0x70F0, 0x700F };

static const uint16_t ARGB4444_DST[8] = { 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xF0FF, 0xFF0F, 0x3FF0 };

static const uint16_t ARGB1555_SRC2[8] = { 0x7FFF, 0xFFFF, 0x7C00, 0xFC00, 0x03E0, 0x83E0, 0x001F, 0x801F };

static const uint16_t ARGB1555_DST[8] = { 0x0000, 0x0000, 0x0000, 0x0000, 0x8000, 0x8000, 0x7FFF, 0xFFFF };

static const struct argb_blend_case ARGB_BLEND_CASES[] = {
	{ "ARGB4444 SRC2ALPHA: SRC2 alpha weights every channel, alpha included",
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_444, E2_SRC2_ALPHA_BLEND, 0, ARGB4444_SRC2, ARGB4444_DST,
		{ 0x0000, 0x0333, 0x3777, 0x8BBB, 0xFFFF, 0xB777, 0xB777, 0x5777 } },
	{ "ARGB4444 DSTALPHA: DST alpha weights SRC2",
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_444, E2_DST_ALPHA_BLEND, 0, ARGB4444_SRC2, ARGB4444_DST,
		{ 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x7F00, 0x70F0, 0x4BB3 } },
	{ "ARGB4444 SRC1_ADD_SRC2 adds the alpha channel too, wrapped",
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_444, W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_ADD_SRC2, 0,
		ARGB4444_SRC2, ARGB4444_DST, { 0x0FFF, 0x3FFF, 0x7FFF, 0xBFFF, 0xFFFF, 0x6FFF, 0x6FFF, 0xAFFF } },
	{ "ARGB1555 SRC2ALPHA: alpha bit 1 blends like alpha 8",
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_1555, E2_SRC2_ALPHA_BLEND, 0, ARGB1555_SRC2, ARGB1555_DST,
		{ 0x0000, 0x4631, 0x0000, 0x4400, 0x8000, 0x8220, 0x7FFF, 0xB5BF } },
	{ "ARGB1555 DSTALPHA",
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_1555, E2_DST_ALPHA_BLEND, 0, ARGB1555_SRC2, ARGB1555_DST,
		{ 0x0000, 0x0000, 0x0000, 0x0000, 0x0220, 0x8220, 0x7FFF, 0xB5BF } },
	{ "ARGB1555 SRC1_ADD_SRC2 wraps the alpha bit",
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_1555, W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_ADD_SRC2, 0,
		ARGB1555_SRC2, ARGB1555_DST, { 0x7FFF, 0xFFFF, 0x7C00, 0xFC00, 0x83E0, 0x03E0, 0x7FFE, 0x7FFE } },
	{ "ARGB4444 DST_SADDBLEND_SRC2 takes the alpha of the alpha channel from GLOBAL_ALPHA byte 3",
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_444, W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2,
		15U << W218X_GLOBAL_ALPHA_ALPHA_A_SHIFT, ARGB4444_SRC2, ARGB4444_DST,
		{ 0x0000, 0x3000, 0x7000, 0xB000, 0xF000, 0x70FF, 0x7F0F, 0x7FF0 } },
	{ "ARGB4444 GLBALP_ADD_SRC2 ignores GLOBAL_ALPHA byte 3",
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_444, W218X_E2_ARITHMETIC_CNTL_OPCODE_GLBALP_ADD_SRC2,
		15U << W218X_GLOBAL_ALPHA_ALPHA_A_SHIFT, ARGB4444_SRC2, ARGB4444_DST,
		{ 0x0FFF, 0x3FFF, 0x7FFF, 0xBFFF, 0xFFFF, 0x7F00, 0x70F0, 0x700F } },
	{ "ARGB1555 GLBALP_ADD_SRC2 adds bit 0 of GLOBAL_ALPHA byte 3 to the alpha bit",
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_1555, W218X_E2_ARITHMETIC_CNTL_OPCODE_GLBALP_ADD_SRC2,
		1U << W218X_GLOBAL_ALPHA_ALPHA_A_SHIFT, ARGB1555_SRC2, ARGB1555_DST,
		{ 0xFFFF, 0x7FFF, 0xFC00, 0x7C00, 0x83E0, 0x03E0, 0x801F, 0x001F } },
	{ "RGB565 SRC2ALPHA: no alpha channel, DST is kept",
		W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_565, E2_SRC2_ALPHA_BLEND, 0, ARGB4444_SRC2, ARGB4444_DST,
		{ 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xF0FF, 0xFF0F, 0x3FF0 } },
};

static const struct alpha_plane_case ALPHA_PLANE_CASES[] = {
	{ "alpha 0-F over black: alpha 0 keeps DST, else (SRC2 * (alpha + 1) + DST * (15 - alpha)) / 16, truncated",
		0xFFFF, 0x0000, W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER,
		{ 0x0000, 0x18E3, 0x2965, 0x39E7, 0x4A69, 0x5AEB, 0x6B6D, 0x7BEF,
		0x8C71, 0x9CF3, 0xAD75, 0xBDF7, 0xCE79, 0xDEFB, 0xEF7D, 0xFFFF } },
	{ "black brush over white: DST weight 15 - alpha", 0x0000, 0xFFFF, W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER,
		{ 0xFFFF, 0xDEFB, 0xCE79, 0xBDF7, 0xAD75, 0x9CF3, 0x8C71, 0x7BEF,
		0x6B6D, 0x5AEB, 0x4A69, 0x39E7, 0x2965, 0x18E3, 0x0861, 0x0000 } },
	{ "each RGB565 channel blends on its own", 0xF800, 0x07FF, W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER,
		{ 0x07FF, 0x1EFB, 0x2E79, 0x3DF7, 0x4D75, 0x5CF3, 0x6C71, 0x7BEF,
		0x8B6D, 0x9AEB, 0xAA69, 0xB9E7, 0xC965, 0xD8E3, 0xE861, 0xF800 } },
	{ "both weights apply before truncation", 0x8410, 0x0841, W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER,
		{ 0x0841, 0x10A2, 0x18E3, 0x2124, 0x2965, 0x31A6, 0x39E7, 0x4228,
		0x4A49, 0x528A, 0x5ACB, 0x630C, 0x6B4D, 0x738E, 0x7BCF, 0x8410 } },
	{ "GMC_BYTE_PIX_ORDER = 0 reverses the bits of each host data byte before the nibbles split", 0xFFFF, 0x0000, 0,
		{ 0x8C71, 0x0000, 0xCE79, 0x4A69, 0xAD75, 0x2965, 0xEF7D, 0x6B6D,
		0x9CF3, 0x18E3, 0xDEFB, 0x5AEB, 0xBDF7, 0x39E7, 0xFFFF, 0x7BEF } },
};

static const uint16_t ALPHA_PLANE_SRC2[16] = {
	0xF800, 0x07E0, 0x001F, 0xFFFF, 0xF800, 0x07E0, 0x001F, 0xFFFF,
	0xF800, 0x07E0, 0x001F, 0xFFFF, 0xF800, 0x07E0, 0x001F, 0xFFFF,
};

static const uint16_t SCALE_SOURCE[SCALE_SOURCE_SIZE][SCALE_SOURCE_SIZE] = {
	{ 0x0000, 0x0010, 0x0400, 0x8000 },
	{ 0x0008, 0x0018, 0x0408, 0x8008 },
	{ 0x0200, 0x0210, 0x0600, 0x8200 },
	{ 0x0002, 0x0012, 0x0402, 0x8002 },
};

static void scale_blit(uint32_t dst_datatype, uint32_t opcode, uint32_t width, uint32_t height) {
	uint16_t source[ROWS][PITCH] = { 0 };
	for (uint32_t y = 0; y < SCALE_SOURCE_SIZE; y++)
		memcpy(source[y], SCALE_SOURCE[y], sizeof(SCALE_SOURCE[y]));
	surface_write(SOURCE, source);
	surface_fill(SURFACE, BRUSH_UNTOUCHED);

	uint32_t x_increment = SCALE_SOURCE_SIZE * SCALE_UNITY / width;
	uint32_t y_increment = SCALE_SOURCE_SIZE * SCALE_UNITY / height;
	uint32_t increment = x_increment | (y_increment << W218X_SRC_INC_SRC_YINC_SHIFT);
	uint32_t pitch = dst_datatype == W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_8BPP ? PITCH * sizeof(uint16_t) : PITCH;
	ati_mm_write(W218X_SRC_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC_PITCH, pitch);
	ati_mm_write(W218X_SRC2_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC2_PITCH, pitch);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, pitch);
	uint32_t gmc = (GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE) | dst_datatype;
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc | W218X_DP_GUI_MASTER_CNTL_GMC_DP_OP);
	uint32_t datatype = ati_mm_read(W218X_DP_DATATYPE);
	uint32_t src_datatype = (datatype & W218X_DP_DATATYPE_DP_SRC_DATATYPE) >> W218X_DP_DATATYPE_DP_SRC_DATATYPE_SHIFT;
	uint32_t src2_datatype = src_datatype << W218X_DP_DATATYPE_DP_SRC2_DATATYPE_SHIFT;
	datatype &= ~W218X_DP_DATATYPE_DP_SRC2_DATATYPE;
	ati_mm_write(W218X_DP_DATATYPE, datatype | W218X_DP_DATATYPE_DP_SRC2_TYPE | src2_datatype);
	ati_mm_write(W218X_DP_MIX, W218X_DP_MIX_DP_OP | (ROP3_SRCCOPY << W218X_DP_MIX_DP_ROP3_SHIFT) |
		W218X_DP_MIX_DP_SRC2_SOURCE_MEM_RECTANGULAR | W218X_DP_MIX_DP_SRC_SOURCE_MEM_RECTANGULAR);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_E2_ARITHMETIC_CNTL, opcode | W218X_E2_ARITHMETIC_CNTL_SRCBLEND_ZERO |
		W218X_E2_ARITHMETIC_CNTL_DSTBLEND_ZERO);
	ati_mm_write(W218X_SRC_WIDTH, width + 1);
	ati_mm_write(W218X_SRC_HEIGHT, height);
	ati_mm_write(W218X_SRC_INC, increment);
	ati_mm_write(W218X_SRC2_WIDTH, width + 1);
	ati_mm_write(W218X_SRC2_HEIGHT, height);
	ati_mm_write(W218X_SRC2_INC, increment);
	ati_mm_write(W218X_SRC2_X_Y, SRC2_NEXT_ROW << W218X_SRC2_X_Y_SRC_Y_SHIFT);
	ati_mm_write(W218X_SRC_X_Y, 0);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(width, height));
	test_check("engine becomes idle", engine_wait_idle());
}

static uint16_t average_rgb565(uint16_t a, uint16_t b, uint16_t c, uint16_t d) {
	uint32_t red = ((a >> 11) + (b >> 11) + (c >> 11) + (d >> 11)) / 4;
	uint32_t green = (((a >> 5) & 0x3F) + ((b >> 5) & 0x3F) + ((c >> 5) & 0x3F) + ((d >> 5) & 0x3F)) / 4;
	uint32_t blue = ((a & 0x1F) + (b & 0x1F) + (c & 0x1F) + (d & 0x1F)) / 4;
	return (red << 11) | (green << 5) | blue;
}

static void e2_blit(
	uint32_t dst_datatype,
	uint32_t e2_arithmetic_cntl,
	uint32_t src_offset,
	uint32_t src2_offset,
	uint32_t width
) {
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	uint32_t gmc = (GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE) | dst_datatype;
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc | W218X_DP_GUI_MASTER_CNTL_GMC_DP_OP);
	uint32_t datatype_mask = W218X_DP_DATATYPE_DP_SRC2_DATATYPE | W218X_DP_DATATYPE_DP_SRC_DATATYPE;
	uint32_t datatype = ati_mm_read(W218X_DP_DATATYPE) & ~datatype_mask;
	ati_mm_write(W218X_DP_DATATYPE, datatype | W218X_DP_DATATYPE_DP_SRC2_TYPE |
		W218X_DP_DATATYPE_DP_SRC2_DATATYPE_COLOR_SAME_AS_DST |
		W218X_DP_DATATYPE_DP_SRC_DATATYPE_COLOR_SAME_AS_DST);
	ati_mm_write(W218X_DP_MIX, W218X_DP_MIX_DP_OP | (ROP3_SRCCOPY << W218X_DP_MIX_DP_ROP3_SHIFT) |
		W218X_DP_MIX_DP_SRC2_SOURCE_MEM_RECTANGULAR | W218X_DP_MIX_DP_SRC_SOURCE_MEM_RECTANGULAR);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_E2_ARITHMETIC_CNTL, e2_arithmetic_cntl);
	ati_mm_write(W218X_SRC2_PITCH, PITCH);
	ati_mm_write(W218X_SRC2_OFFSET, src2_offset);
	ati_mm_write(W218X_SRC2_X_Y, 0);
	ati_mm_write(W218X_SRC2_WIDTH, width);
	ati_mm_write(W218X_SRC2_HEIGHT, 1);
	ati_mm_write(W218X_SRC_PITCH, PITCH);
	ati_mm_write(W218X_SRC_OFFSET, src_offset);
	ati_mm_write(W218X_SRC_X_Y, 0);
	ati_mm_write(W218X_SRC_WIDTH, width);
	ati_mm_write(W218X_SRC_HEIGHT, 1);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(width, 1));
	test_check("engine becomes idle", engine_wait_idle());
	ati_mm_write(W218X_DP_DATATYPE, datatype);
}

void test_e2_arithmetic(void) {
	test_category("E2 arithmetic (AhiDrawBlendBlt)");
	for (uint32_t i = 0; i < ARRAY_SIZE(E2_ARITHMETIC_CASES); i++) {
		const struct e2_arithmetic_case *c = &E2_ARITHMETIC_CASES[i];
		surface_fill(SURFACE, BRUSH_UNTOUCHED);
		pixels_write(SOURCE, c->swap_sources ? E2_SRC2 : E2_SRC1, ARRAY_SIZE(E2_SRC1));
		pixels_write(SURFACE, c->swap_sources ? E2_SRC1 : E2_SRC2, ARRAY_SIZE(E2_SRC2));
		e2_blit(W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_565,
			c->e2_arithmetic_cntl, SOURCE, SURFACE, ARRAY_SIZE(E2_SRC1));
		memcpy(expected[0], c->expected, sizeof(c->expected));
		surface_check(c->name);
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(E2_ALPHA_CASES); i++) {
		const struct e2_alpha_case *c = &E2_ALPHA_CASES[i];
		surface_fill(SURFACE, BRUSH_UNTOUCHED);
		pixels_write(SOURCE, E2_ALPHA_SRC2, ARRAY_SIZE(E2_ALPHA_SRC2));
		pixels_write(SURFACE, c->destination, ARRAY_SIZE(E2_ALPHA_SRC2));
		ati_mm_write(W218X_GLOBAL_ALPHA, c->global_alpha);
		e2_blit(W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_565,
			c->e2_arithmetic_cntl, SURFACE, SOURCE, ARRAY_SIZE(E2_ALPHA_SRC2));
		memcpy(expected[0], c->expected, sizeof(c->expected));
		surface_check(c->name);
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(E2_WEIGHT_CASES); i++) {
		const struct e2_weight_case *c = &E2_WEIGHT_CASES[i];
		surface_fill(SURFACE, BRUSH_UNTOUCHED);
		pixels_write(SOURCE, E2_WEIGHT_SRC2, ARRAY_SIZE(c->expected));
		pixels_write(SURFACE, E2_WEIGHT_DST, ARRAY_SIZE(c->expected));
		ati_mm_write(W218X_GLOBAL_ALPHA, c->global_alpha);
		e2_blit(W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_565,
			c->e2_arithmetic_cntl, SURFACE, SOURCE, ARRAY_SIZE(c->expected));
		memcpy(expected[0], c->expected, sizeof(c->expected));
		surface_check(c->name);
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(ARGB_BLEND_CASES); i++) {
		const struct argb_blend_case *c = &ARGB_BLEND_CASES[i];
		surface_fill(SURFACE, BRUSH_UNTOUCHED);
		pixels_write(SOURCE, c->src2, ARRAY_SIZE(c->expected));
		pixels_write(SURFACE, c->destination, ARRAY_SIZE(c->expected));
		ati_mm_write(W218X_GLOBAL_ALPHA, c->global_alpha);
		e2_blit(c->dst_datatype, c->e2_arithmetic_cntl, SURFACE, SOURCE, ARRAY_SIZE(c->expected));
		memcpy(expected[0], c->expected, sizeof(c->expected));
		surface_check(c->name);
	}
}

void test_e2_conversions(void) {
	test_category("E2 LF_SRC2, 4 bpp expansion and DELTA");
	for (uint32_t i = 0; i < ARRAY_SIZE(E2_CONVERSION_CASES); i++) {
		const struct e2_conversion_case *c = &E2_CONVERSION_CASES[i];
		surface_fill(SURFACE, 0x3C3C);
		pixels_write(SOURCE, c->src1, ARRAY_SIZE(c->expected));
		pixels_write(SECOND_SOURCE, c->src2, ARRAY_SIZE(c->expected));
		e2_blit(W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_565,
			c->opcode, SOURCE, SECOND_SOURCE, ARRAY_SIZE(c->expected));
		memcpy(expected[0], c->expected, sizeof(c->expected));
		surface_check(c->name);
	}
}

void test_e2_formats(void) {
	test_category("E2 arithmetic on 8 bpp grey and ARGB");
	for (uint32_t i = 0; i < ARRAY_SIZE(E2_GREY_CASES); i++) {
		const struct e2_grey_case *c = &E2_GREY_CASES[i];
		surface_fill(SURFACE, 0x3C3C);
		pixels_write(SOURCE, E2_GREY_SRC1, ARRAY_SIZE(E2_GREY_SRC1));
		pixels_write(SECOND_SOURCE, E2_GREY_SRC2, ARRAY_SIZE(E2_GREY_SRC2));
		ati_mm_write(W218X_GLOBAL_ALPHA, c->global_alpha);
		e2_blit(W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_8BPP,
			c->e2_arithmetic_cntl, SOURCE, SECOND_SOURCE, sizeof(E2_GREY_SRC1));
		memcpy(expected[0], c->expected, sizeof(c->expected));
		surface_check(c->name);
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(E2_ARGB_ARITHMETIC_CASES); i++) {
		const struct e2_argb_arithmetic_case *c = &E2_ARGB_ARITHMETIC_CASES[i];
		surface_fill(SURFACE, 0x3C3C);
		pixels_write(SOURCE, E2_ARGB_SRC1, ARRAY_SIZE(E2_ARGB_SRC1));
		pixels_write(SECOND_SOURCE, E2_ARGB_SRC2, ARRAY_SIZE(E2_ARGB_SRC2));
		e2_blit(c->dst_datatype, c->e2_arithmetic_cntl, SOURCE, SECOND_SOURCE, ARRAY_SIZE(c->expected));
		memcpy(expected[0], c->expected, sizeof(c->expected));
		surface_check(c->name);
	}
}

void test_scaling(void) {
	test_category("E2 scaling");
	scale_blit(W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_565, W218X_E2_ARITHMETIC_CNTL_OPCODE_STRETCH_SRC2, 8, 8);
	for (uint32_t y = 0; y < 8; y++) {
		for (uint32_t x = 0; x < 8; x++)
			expected[y][x] = SCALE_SOURCE[y / 2][x / 2];
	}
	surface_check("STRETCH_SRC2, increment 0x800: every source pixel doubled in both directions");

	scale_blit(W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_565, W218X_E2_ARITHMETIC_CNTL_OPCODE_STRETCH_SRC2, 2, 2);
	for (uint32_t y = 0; y < 2; y++) {
		for (uint32_t x = 0; x < 2; x++)
			expected[y][x] = SCALE_SOURCE[y * 2][x * 2];
	}
	surface_check("STRETCH_SRC2, increment 0x2000: every second source pixel and row");

	scale_blit(W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_16BPP_565, W218X_E2_ARITHMETIC_CNTL_OPCODE_SCALE_SRC2, 8, 8);
	surface_read(SURFACE, image);
	bool interpolated = true;
	for (uint32_t y = 0; y < 7; y++) {
		for (uint32_t x = 0; x < 7; x++) {
			const uint16_t *top = SCALE_SOURCE[y / 2];
			const uint16_t *bottom = SCALE_SOURCE[(y + 1) / 2];
			uint16_t pixel = average_rgb565(top[x / 2], top[(x + 1) / 2], bottom[x / 2], bottom[(x + 1) / 2]);
			if (image[y][x] != pixel) {
				printf("# (%lu, %lu): expected %04X, actual %04X\n", x, y, pixel, image[y][x]);
				interpolated = false;
			}
		}
	}
	test_check("SCALE_SRC2, increment 0x800: odd pixels and rows average their neighbours per RGB565 channel",
		interpolated);

	scale_blit(W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_8BPP, W218X_E2_ARITHMETIC_CNTL_OPCODE_STRETCH_SRC2, 8, 8);
	for (uint32_t y = 0; y < 8; y++) {
		for (uint32_t x = 0; x < 8; x++)
			((uint8_t *) expected[y])[x] = ((const uint8_t *) SCALE_SOURCE[y / 2])[x / 2];
	}
	surface_check("STRETCH_SRC2 on 8 bpp grey: every source byte doubled in both directions");

	scale_blit(W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_8BPP, W218X_E2_ARITHMETIC_CNTL_OPCODE_SCALE_SRC2, 8, 8);
	surface_read(SURFACE, image);
	interpolated = true;
	for (uint32_t y = 0; y < 7; y++) {
		for (uint32_t x = 0; x < 7; x++) {
			const uint8_t *top = (const uint8_t *) SCALE_SOURCE[y / 2];
			const uint8_t *bottom = (const uint8_t *) SCALE_SOURCE[(y + 1) / 2];
			uint8_t pixel = (top[x / 2] + top[(x + 1) / 2] + bottom[x / 2] + bottom[(x + 1) / 2]) / 4;
			uint8_t actual = ((uint8_t *) image[y])[x];
			if (actual != pixel) {
				printf("# 8 bpp (%lu, %lu): expected %02X, actual %02X\n", x, y, pixel, actual);
				interpolated = false;
			}
		}
	}
	test_check("SCALE_SRC2 on 8 bpp grey: odd pixels and rows average their neighbouring bytes", interpolated);

	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP);
	uint32_t datatype = ati_mm_read(W218X_DP_DATATYPE);
	test_check("a DP_GUI_MASTER_CNTL write keeps DP_SRC2_TYPE in DP_DATATYPE",
		datatype & W218X_DP_DATATYPE_DP_SRC2_TYPE);
	ati_mm_write(W218X_DP_DATATYPE, datatype & ~(W218X_DP_DATATYPE_DP_SRC2_TYPE | W218X_DP_DATATYPE_DP_SRC2_DATATYPE));
}

static void alpha_plane_configure(uint16_t brush, uint16_t destination, uint32_t gmc_extra) {
	surface_fill(SURFACE, destination);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	uint32_t replaced = W218X_DP_GUI_MASTER_CNTL_GMC_ROP3 | W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE |
		W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE;
	uint32_t gmc = (GMC_MONO_SRCCOPY & ~replaced) |
		W218X_DP_GUI_MASTER_CNTL_GMC_DP_OP |
		(ROP3_PATCOPY << W218X_DP_GUI_MASTER_CNTL_GMC_ROP3_SHIFT) |
		W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_SOLIDCOLOR |
		W218X_DP_GUI_MASTER_CNTL_GMC_SRC_DATATYPE_4BPP;
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc | gmc_extra);
	uint32_t datatype = ati_mm_read(W218X_DP_DATATYPE) &
		~(W218X_DP_DATATYPE_DP_SRC2_TYPE | W218X_DP_DATATYPE_DP_SRC2_DATATYPE);
	ati_mm_write(W218X_DP_DATATYPE, datatype | W218X_DP_DATATYPE_DP_SRC2_DATATYPE_COLOR_SAME_AS_DST);
	ati_mm_write(W218X_DP_MIX, W218X_DP_MIX_DP_OP |
		(ROP3_PATCOPY << W218X_DP_MIX_DP_ROP3_SHIFT) |
		W218X_DP_MIX_DP_SRC_SOURCE_HOSTDATA_BIT |
		W218X_DP_MIX_DP_SRC2_SOURCE_MEM_RECTANGULAR);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_E2_ARITHMETIC_CNTL, W218X_E2_ARITHMETIC_CNTL_OPCODE_DST_SADDBLEND_SRC2 |
		W218X_E2_ARITHMETIC_CNTL_SRCBLEND_ALPHA1PLANE);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, brush);
}

static void alpha_plane_execute(void) {
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(16, 1));
	ati_mm_write(W218X_HOST_DATA(0), 0x76543210);
	ati_mm_write(W218X_HOST_DATA_LAST, 0xFEDCBA98);
	test_check("engine becomes idle", engine_wait_idle());
}

void test_alpha_plane(void) {
	test_category("Per-pixel 4 bpp alpha (AhiDrawAlphaBlt)");
	ati_mm_write(W218X_GLOBAL_ALPHA, 0);
	for (uint32_t i = 0; i < ARRAY_SIZE(ALPHA_PLANE_CASES); i++) {
		const struct alpha_plane_case *c = &ALPHA_PLANE_CASES[i];
		alpha_plane_configure(c->brush, c->destination, c->gmc_extra);
		alpha_plane_execute();
		memcpy(expected[0], c->expected, sizeof(c->expected));
		surface_check(c->name);
	}
}

void test_alpha_plane_memory_source(void) {
	alpha_plane_configure(0x1234, 0x0000, W218X_DP_GUI_MASTER_CNTL_GMC_BYTE_PIX_ORDER);
	pixels_write(SOURCE, ALPHA_PLANE_SRC2, ARRAY_SIZE(ALPHA_PLANE_SRC2));
	ati_mm_write(W218X_DP_DATATYPE, ati_mm_read(W218X_DP_DATATYPE) | W218X_DP_DATATYPE_DP_SRC2_TYPE);
	ati_mm_write(W218X_DP_MIX, W218X_DP_MIX_DP_OP |
		(ROP3_SRCCOPY << W218X_DP_MIX_DP_ROP3_SHIFT) |
		W218X_DP_MIX_DP_SRC_SOURCE_HOSTDATA_BIT |
		W218X_DP_MIX_DP_SRC2_SOURCE_MEM_RECTANGULAR);
	ati_mm_write(W218X_SRC2_PITCH, PITCH);
	ati_mm_write(W218X_SRC2_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC2_WIDTH, 16);
	ati_mm_write(W218X_SRC2_HEIGHT, 1);
	ati_mm_write(W218X_SRC2_X_Y, 0);
	alpha_plane_execute();
	static const uint16_t BLENDED[16] = {
		0x0000, 0x00E0, 0x0005, 0x39E7, 0x4800, 0x02E0, 0x000D, 0x7BEF,
		0x8800, 0x04E0, 0x0015, 0xBDF7, 0xC800, 0x06E0, 0x001D, 0xFFFF,
	};
	memcpy(expected[0], BLENDED, sizeof(BLENDED));
	surface_check("SRCCOPY with DP_SRC2_TYPE = 1 blends each SRC2 memory pixel, the brush is unused");
	ati_mm_write(W218X_DP_DATATYPE, ati_mm_read(W218X_DP_DATATYPE) & ~W218X_DP_DATATYPE_DP_SRC2_TYPE);
}

void test_pm4_next_char(void) {
	test_category("PM4 NEXT_CHAR");
	const struct alpha_plane_case *c = &ALPHA_PLANE_CASES[0];
	alpha_plane_configure(c->brush, c->destination, c->gmc_extra);
	static const uint32_t BODY[] = {
		(2 << 16) | 3,
		(2 << 16) | 16,
		0x76543210,
		0xFEDCBA98,
		0x89ABCDEF,
		0x01234567,
	};
	pm4_packet_put(PM4_NEXT_CHAR, BODY, ARRAY_SIZE(BODY));
	test_check("packet completes", cp_ring_commit(TIMEOUT_US));
	for (uint32_t x = 0; x < 16; x++) {
		expected[2][3 + x] = c->expected[x];
		expected[3][3 + x] = c->expected[15 - x];
	}
	surface_check("DST_Y_X (Y in bits 31:16), DST_HEIGHT_WIDTH and 4 bpp alpha as host dwords");
}
