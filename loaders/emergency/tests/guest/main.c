#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "test.h"

static intptr_t failure[5];

void run_tests(void);

void __assert_func(const char *file, int line, const char *function, const char *expression) {
	test_check(expression, false);
	printf("# %s:%d in %s\n", file, line, function);
	__builtin_longjmp(failure, 1);
}

int main(void) {
	test_start(TEST_NAME);
	if (!__builtin_setjmp(failure))
		run_tests();
	return test_finish();
}
