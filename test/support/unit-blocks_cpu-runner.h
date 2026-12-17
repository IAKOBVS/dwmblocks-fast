int test_nfail;
#include "test/support/unit-blocks_cpu-fixture.h"
#include "test/unit/blocks_cpu/cpu/test_b_cpu_energy_diff.c"
#include "test/unit/blocks_cpu/cpu/test_b_cpu_init.c"
#include "test/unit/blocks_cpu/cpu/test_b_read_cpu_usage.c"
#include "test/unit/blocks_cpu/cpu/test_b_read_cpu_usage_power.c"
#include "test/unit/blocks_cpu/cpu/test_cpu_writers.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_b_cpu_energy_diff_test_blocks_cpu_test_b_cpu_energy_diff();
	case_test_b_cpu_init_test_blocks_cpu_test_b_cpu_init();
	case_test_b_read_cpu_usage_test_blocks_cpu_test_b_read_cpu_usage();
	case_test_b_read_cpu_usage_power_test_blocks_cpu_test_b_read_cpu_usage_power();
	case_test_cpu_writers_test_blocks_cpu_test_cpu_writers();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-blocks_cpu");
	return failed ? 1 : 0;
}
