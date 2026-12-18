int test_nfail;
#include "test/support/integration-signals-fixture.h"
#include "test/integration/signals/dwmblocks-fast/test_edge_cases.c"
#include "test/integration/signals/dwmblocks-fast/test_fork_kill_stress.c"
#include "test/integration/signals/dwmblocks-fast/test_mock_edge.c"
#include "test/integration/signals/dwmblocks-fast/test_process_signal_burst.c"
#include "test/integration/signals/dwmblocks-fast/test_process_term_signals.c"
#include "test/integration/signals/dwmblocks-fast/test_read_line_timeout.c"
#include "test/integration/signals/dwmblocks-fast/test_rapid_resignal.c"
#include "test/integration/signals/dwmblocks-fast/test_real_handler_delivery.c"
#include "test/integration/signals/dwmblocks-fast/test_reset_rt_handlers.c"
#include "test/integration/signals/dwmblocks-fast/test_signal_delivery.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	sigset_t old_block;
	sigset_t block_all;
	sigfillset(&block_all);
	sigdelset(&block_all, SIGTERM);
	sigdelset(&block_all, SIGINT);
	sigprocmask(SIG_SETMASK, &block_all, &old_block);
	failed += case_test_edge_cases_test_stress_test_edge_cases();
	failed += case_test_fork_kill_stress_test_stress_test_fork_kill_stress();
	stress_mock_init();
	failed += case_test_mock_edge_test_stress_test_mock_edge();
	case_test_process_signal_burst_test_integration_signals_test_process_signal_burst();
	case_test_process_term_signals_test_integration_signals_test_process_term_signals();
	case_test_read_line_timeout_test_integration_signals_test_read_line_timeout();
	failed += case_test_rapid_resignal_test_stress_test_rapid_resignal();
	case_test_real_handler_delivery_test_integration_signals_test_real_handler_delivery();
	failed += case_test_reset_rt_handlers_test_stress_test_reset_rt_handlers();
	failed += case_test_signal_delivery_test_stress_test_signal_delivery();
	sigprocmask(SIG_SETMASK, &old_block, NULL);
	if (test_nfail)
		failed = 1;
	TEST_REPORT("integration-signals");
	return failed ? 1 : 0;
}
