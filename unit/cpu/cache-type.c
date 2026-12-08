#include <pmb887x.h>

#include "test.h"

#ifdef PMB8876
#define CTR_RESET	0x1D112152	/* write-back format C, Harvard, 8 KB DCache, 16 KB ICache, 4-way, 8 words per line */
#else
#define CTR_RESET	0x1D112112	/* write-back format C, Harvard, 8 KB DCache, 8 KB ICache, 4-way, 8 words per line */
#endif

int main(void) {
	test_start("ARM926 cache type");

	uint32_t ctr;
	__asm__ volatile("mrc p15, 0, %0, c0, c0, 1" : "=r" (ctr));
	test_eq_u32("Cache Type Register", CTR_RESET, ctr);

	return test_finish();
}
