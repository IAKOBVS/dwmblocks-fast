/* Spec contracts: spec_B_SIGNAL spec_DIE spec_G_SIGNAL_MAX spec_SIGMINUS spec_g_handler_restart spec_g_handler_sig spec_g_handler_sig_dummy spec_g_handler_term spec_g_init_signals spec_g_restart spec_g_sig_block spec_g_sigaction spec_g_signal_mask spec_sigset_empty spec_sigset_rt */
static void case_test_handler_restart_test_signals_test_handler_restart(void){
	printf("  [signals 2] g_handler_restart saturates mask and flag        ... ");
	signal_reset();
	g_handler_restart(SIGHUP);
	TEST_CHECK_EQ(g_signal_mask, (sig_atomic_t)~(sig_atomic_t)0,
	              "all signal bits pending");
	TEST_CHECK_EQ(g_restart, 1, "restart requested");
	g_handler_restart(SIGHUP);
	TEST_CHECK_EQ(g_restart, 1, "repeated restart remains set");
}
