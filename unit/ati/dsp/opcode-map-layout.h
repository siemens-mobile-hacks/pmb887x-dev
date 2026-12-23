#pragma once

/* Shared by the Xtensa scanner and the ARM side; offsets inside the scanner memory. */
#define DSP_MAP_LITERALS 0x400
#define DSP_MAP_CODE_LINES 6
#define DSP_MAP_CONTEXT 0xA00
#define DSP_MAP_SLOT 0x900
#define DSP_MAP_BITMAP 0x1000
/* Codes with a set bit are not executed. */
#define DSP_MAP_SKIP 0x2000
#define DSP_MAP_BYTES 0x3000
#define DSP_MAP_DATA_ADDRESS 0x60006000

#define DSP_MAP_REQUEST 0x00
#define DSP_MAP_DONE 0x04
#define DSP_MAP_ENCODING 0x08
#define DSP_MAP_COUNT 0x0C
#define DSP_MAP_INDEX 0x10
#define DSP_MAP_WORD 0x14
#define DSP_MAP_CAUSES 0x18
/* Bits added to every code: the first bytes of the next filler instruction. */
#define DSP_MAP_PADDING 0x1C

#define DSP_MAP_ENCODING_STEP 0x10
