int test_nfail;
#include "test/support/unit-signals-fixture.h"
#include "test/unit/signals/dwmblocks-fast/test_g_init_signals.c"
#include "test/unit/signals/dwmblocks-fast/test_g_sig_block.c"
#include "test/unit/signals/dwmblocks-fast/test_g_sigaction.c"
#include "test/unit/signals/dwmblocks-fast/test_handler_restart.c"
#include "test/unit/signals/dwmblocks-fast/test_handler_sig.c"
#include "test/unit/signals/dwmblocks-fast/test_handler_sig_dummy.c"
#include "test/unit/signals/dwmblocks-fast/test_handler_term.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_g_init_signals_test_signals_test_g_init_signals();
	case_test_g_sig_block_test_signals_test_g_sig_block();
	case_test_g_sigaction_test_signals_test_g_sigaction();
	case_test_handler_restart_test_signals_test_handler_restart();
	case_test_handler_sig_test_signals_test_handler_sig();
	case_test_handler_sig_dummy_test_signals_test_handler_sig_dummy();
	case_test_handler_term_test_signals_test_handler_term();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-signals");
	return failed ? 1 : 0;
}
