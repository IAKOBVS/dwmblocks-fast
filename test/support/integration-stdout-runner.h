int test_nfail;
#include "test/support/integration-stdout-fixture.h"
#include "test/integration/stdout/dwmblocks-fast/test_stdout_epipe.c"
#include "test/integration/stdout/dwmblocks-fast/test_stdout_line.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_stdout_epipe_test_integration_stdout_test_stdout_epipe();
	case_test_stdout_line_test_integration_stdout_test_stdout_line();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("integration-stdout");
	return failed ? 1 : 0;
}
