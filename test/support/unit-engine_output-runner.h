int test_nfail;
#include "test/support/unit-engine_output-fixture.h"
#include "test/unit/engine_output/dwmblocks-fast/test_init_x11.c"
#include "test/unit/engine_output/dwmblocks-fast/test_status_get_fast.c"
#include "test/unit/engine_output/dwmblocks-fast/test_status_get_slow.c"
#include "test/unit/engine_output/dwmblocks-fast/test_status_write.c"
#include "test/unit/engine_output/dwmblocks-fast/test_status_write_stdout.c"
#include "test/unit/engine_output/dwmblocks-fast/test_status_write_x11.c"
#include "test/unit/engine_output/dwmblocks-fast/test_xstore_name_len.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_init_x11_test_output_test_init_x11();
	case_test_status_get_fast_test_output_test_status_get_fast();
	case_test_status_get_fast_empty_test_output_test_status_get_fast_empty();
	case_test_status_get_fast_offset_test_output_test_status_get_fast_offset();
	case_test_status_get_fast_wide_test_output_test_status_get_fast_wide();
	case_test_status_get_slow_test_output_test_status_get_slow();
	case_test_status_get_slow_middle_test_output_test_status_get_slow_middle();
	case_test_status_write_test_output_test_status_write();
	case_test_status_write_stdout_test_output_test_status_write_stdout();
	case_test_status_write_stdout_max_test_output_test_status_write_stdout_max();
	case_test_status_write_x11_test_output_test_status_write_x11();
	case_test_xstore_name_len_test_output_test_xstore_name_len();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-engine_output");
	return failed ? 1 : 0;
}
