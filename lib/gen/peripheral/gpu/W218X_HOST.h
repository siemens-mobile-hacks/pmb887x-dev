#pragma once

#include <bitops.h> // IWYU pragma: export

// W218X_HOST
// ATI Imageon W218x host port: the bus cycle with AD[0] high selects the configuration register index
/* Index and bus access mode */
#define	W218X_HOST_INDEX					0x00
#define	W218X_HOST_INDEX_INDEX				GENMASK(3, 0)	 // Configuration register index bits 3:0
#define	W218X_HOST_INDEX_INDEX_SHIFT		0
#define	W218X_HOST_INDEX_BAM				GENMASK(6, 4)	 // Bus access mode of the following data cycles
#define	W218X_HOST_INDEX_BAM_SHIFT			4
#define	W218X_HOST_INDEX_BAM_DWORD			0x0
#define	W218X_HOST_INDEX_BAM_BYTE			0x10
#define	W218X_HOST_INDEX_BAM_PREFETCH		0x20
#define	W218X_HOST_INDEX_BAM_RECTANGLE		0x30
#define	W218X_HOST_INDEX_BAM_WRAP			0x40
#define	W218X_HOST_INDEX_BAM_SUSTAIN		0x50
#define	W218X_HOST_INDEX_BAM_WORD			0x70
#define	W218X_HOST_INDEX_INDEX4_RD_DATA_RDY	BIT(7)			 // Write: configuration register index bit 4 (ati-host reaches SCRATCH at 0x10); read: RD_DATA_RDY
