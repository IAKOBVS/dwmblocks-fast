int test_nfail;
#include "test/support/unit-blocks_proc-fixture.h"
#include "test/unit/blocks_proc/obs/test_b_write_obs_on.c"
#include "test/unit/blocks_proc/obs/test_b_write_obs_recording.c"
#include "test/unit/blocks_proc/webcam/test_b_write_webcam_on.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_b_write_obs_on_test_blocks_proc_test_b_write_obs_on();
	case_test_b_write_obs_recording_test_blocks_proc_test_b_write_obs_recording();
	case_test_b_write_webcam_on_test_blocks_proc_test_b_write_webcam_on();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-blocks_proc");
	return failed ? 1 : 0;
}
