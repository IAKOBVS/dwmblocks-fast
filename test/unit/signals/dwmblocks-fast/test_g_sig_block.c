/* Spec contracts: spec_B_SIGNAL spec_DIE spec_G_SIGNAL_MAX spec_SIGMINUS spec_g_handler_restart spec_g_handler_sig spec_g_handler_sig_dummy spec_g_handler_term spec_g_init_signals spec_g_restart spec_g_sig_block spec_g_sigaction spec_g_signal_mask spec_sigset_empty spec_sigset_rt */
static void case_test_g_sig_block_test_signals_test_g_sig_block(void){
	printf("  [signals 6] g_sig_block forwards the blocked signal set       ... ");
	signal_reset();
	TEST_CHECK_EQ(sigemptyset(&sigset_rt), 0, "set initialized");
	TEST_CHECK_EQ(sigaddset(&sigset_rt, SIGTERM), 0, "signal added");
	g_sig_block();
	TEST_CHECK_EQ(test_sig_procmask_calls, 1, "one sigprocmask call");
	TEST_CHECK_EQ(test_sig_last_how, SIG_BLOCK, "SIG_BLOCK used");
	TEST_CHECK(memcmp(&test_sig_last_set, &sigset_rt, sizeof(sigset_t)) == 0,
	           "sigset_rt forwarded");
}
