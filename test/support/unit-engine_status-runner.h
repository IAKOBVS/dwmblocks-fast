int test_nfail;
#include "test/support/unit-engine_status-fixture.h"
#include "test/unit/engine_status/dwmblocks-fast/test_comparator.c"
#include "test/unit/engine_status/dwmblocks-fast/test_init_layout.c"
#include "test/unit/engine_status/dwmblocks-fast/test_status_builder.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_comparator_test_status_test_comparator();
	case_test_init_layout_test_status_test_init_layout();
	case_test_status_builder_test_status_test_status_builder();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-engine_status");
	return failed ? 1 : 0;
}
