#include <stopwatch.h>

#define MULT_SHIFT 17
#define STM_CAP_CAPTURED_HIGH 0x00FFFFFF

static stopwatch_t base_ns;
static uint64_t base_ticks;
static uint64_t ns_mult;

static uint64_t stm_read_ticks(void) {
	uint64_t ticks = STM_TIM0;
	return ticks | ((uint64_t) (STM_CAP & STM_CAP_CAPTURED_HIGH) << 32);
}

static uint64_t stm_ticks_to_ns(uint64_t ticks) {
	return (ticks * ns_mult) >> MULT_SHIFT;
}

void stopwatch_init(void) {
	stopwatch_update();
}

void stopwatch_update(void) {
	bool irq_was_disabled = cpu_enable_irq(false);
	uint64_t ticks = stm_read_ticks();
	uint32_t hz = cpu_get_stm_freq();

	base_ns += stm_ticks_to_ns(ticks - base_ticks);
	base_ticks = ticks;
	ns_mult = hz ? ((NS_PER_S << MULT_SHIFT) + hz / 2) / hz : 0;
	cpu_enable_irq(!irq_was_disabled);
}

void stopwatch_usleep(uint32_t us) {
	stopwatch_t end = stopwatch_get() + us * NS_PER_US;

	while (stopwatch_get() <= end);
}

void stopwatch_usleep_wd(uint32_t us) {
	stopwatch_t end = stopwatch_get() + us * NS_PER_US;

	while (stopwatch_get() <= end)
		wdt_serve();
}

stopwatch_t stopwatch_get(void) {
	return base_ns + stm_ticks_to_ns(stm_read_ticks() - base_ticks);
}

stopwatch_t stopwatch_elapsed_ns(stopwatch_t start) {
	return stopwatch_get() - start;
}

uint32_t stopwatch_elapsed_us(stopwatch_t start) {
	return (uint32_t) (stopwatch_elapsed_ns(start) / NS_PER_US);
}

uint32_t stopwatch_elapsed_ms(stopwatch_t start) {
	return (uint32_t) (stopwatch_elapsed_ns(start) / NS_PER_MS);
}

uint32_t stopwatch_elapsed_s(stopwatch_t start) {
	return (uint32_t) (stopwatch_elapsed_ns(start) / NS_PER_S);
}
