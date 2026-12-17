int test_nfail;
#include "test/support/integration-x11-fixture.h"
#include "test/integration/x11/dwmblocks-fast/test_x11_wm_name.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_x11_wm_name_test_integration_x11_test_x11_wm_name();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("integration-x11");
	return failed ? 1 : 0;
}
