int test_nfail;
#include "test/support/unit-engine_main-fixture.h"
#include "test/unit/engine_main/dwmblocks-fast/test_main_args.c"
#include "test/unit/engine_main/dwmblocks-fast/test_main_default.c"
#include "test/unit/engine_main/dwmblocks-fast/test_main_epipe.c"
#include "test/unit/engine_main/dwmblocks-fast/test_main_failures.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_main_args_test_main_test_main_args();
	case_test_main_default_test_main_test_main_default();
	case_test_main_epipe_test_main_test_main_epipe();
	case_test_main_failures_test_main_test_main_failures();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-engine_main");
	return failed ? 1 : 0;
}
