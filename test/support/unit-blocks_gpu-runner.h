int test_nfail;
#include "test/support/unit-blocks_gpu-fixture.h"
#include "test/unit/blocks_gpu/gpu-nvidia/test_b_gpu_init.c"
#include "test/unit/blocks_gpu/gpu-nvidia/test_b_write_gpus.c"
#include "test/unit/blocks_gpu/gpu-nvidia/test_gpu_writers.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_b_gpu_init_test_blocks_gpu_test_b_gpu_init();
	case_test_b_write_gpus_test_blocks_gpu_test_b_write_gpus();
	case_test_gpu_writers_test_blocks_gpu_test_gpu_writers();
	case_test_gpu_writers_corrupt_test_blocks_gpu_test_gpu_writers_corrupt();
	case_test_gpu_writers_recreated_test_blocks_gpu_test_gpu_writers_recreated();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-blocks_gpu");
	return failed ? 1 : 0;
}
