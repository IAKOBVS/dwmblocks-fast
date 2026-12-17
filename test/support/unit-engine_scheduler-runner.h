int test_nfail;
#include "test/support/unit-engine_scheduler-fixture.h"
#include "test/unit/engine_scheduler/dwmblocks-fast/test_b_init.c"
#include "test/unit/engine_scheduler/dwmblocks-fast/test_g_getcmd.c"
#include "test/unit/engine_scheduler/dwmblocks-fast/test_g_getcmds_init.c"
#include "test/unit/engine_scheduler/dwmblocks-fast/test_mainloop.c"
#include "test/unit/engine_scheduler/dwmblocks-fast/test_next_deadline.c"
#include "test/unit/engine_scheduler/dwmblocks-fast/test_signal_pass.c"
#include "test/unit/engine_scheduler/dwmblocks-fast/test_sleep_till.c"
#include "test/unit/engine_scheduler/dwmblocks-fast/test_tick_failures.c"
#include "test/unit/engine_scheduler/dwmblocks-fast/test_tick_pass.c"
#include "test/unit/engine_scheduler/dwmblocks-fast/test_ticks_and_clock.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_b_init_test_scheduler_test_b_init();
	case_test_g_getcmd_test_scheduler_test_g_getcmd();
	case_test_g_getcmds_init_test_scheduler_test_g_getcmds_init();
	case_test_mainloop_test_scheduler_test_mainloop();
	case_test_next_deadline_test_scheduler_test_next_deadline();
	case_test_signal_pass_test_scheduler_test_signal_pass();
	case_test_sleep_till_test_scheduler_test_sleep_till();
	case_test_tick_failures_test_scheduler_test_tick_failures();
	case_test_tick_pass_test_scheduler_test_tick_pass();
	case_test_ticks_and_clock_test_scheduler_test_ticks_and_clock();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-engine_scheduler");
	return failed ? 1 : 0;
}
