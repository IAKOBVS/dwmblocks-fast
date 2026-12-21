int test_nfail;
#include "test/support/unit-blocks_time-fixture.h"
#include "test/unit/blocks_time/time/test_b_read_time.c"
#include "test/unit/blocks_time/time/test_b_time_init.c"
#include "test/unit/blocks_time/time/test_b_write_date.c"
#include "test/unit/blocks_time/time/test_b_write_time.c"
#include "test/unit/blocks_time/time/test_b_write_time_asserts.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_b_read_time_test_blocks_time_test_b_read_time();
	case_test_b_time_init_test_blocks_time_test_b_time_init();
	case_test_b_write_date_test_blocks_time_test_b_write_date();
	case_test_b_write_time_test_blocks_time_test_b_write_time();
	case_test_b_write_time_asserts_test_blocks_time_test_b_write_time_asserts();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-blocks_time");
	return failed ? 1 : 0;
}
