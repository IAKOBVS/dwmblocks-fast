int test_nfail;
#include "test/support/unit-blocks_ram-fixture.h"
#include "test/unit/blocks_ram/ram/test_b_meminfo_read.c"
#include "test/unit/blocks_ram/ram/test_b_ram_init.c"
#include "test/unit/blocks_ram/ram/test_b_read_ram_usage_available.c"
#include "test/unit/blocks_ram/ram/test_b_read_ram_usage_percent.c"
#include "test/unit/blocks_ram/ram/test_ram_writers.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_b_meminfo_read_test_blocks_ram_test_b_meminfo_read();
	case_test_b_ram_init_test_blocks_ram_test_b_ram_init();
	case_test_b_read_ram_usage_available_test_blocks_ram_test_b_read_ram_usage_available();
	case_test_b_read_ram_usage_percent_test_blocks_ram_test_b_read_ram_usage_percent();
	case_test_ram_writers_test_blocks_ram_test_ram_writers();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-blocks_ram");
	return failed ? 1 : 0;
}
