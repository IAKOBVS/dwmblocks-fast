/* Spec contracts: spec_B_SIGNAL spec_DIE spec_G_SIGNAL_MAX spec_SIGMINUS spec_g_handler_restart spec_g_handler_sig spec_g_handler_sig_dummy spec_g_handler_term spec_g_init_signals spec_g_restart spec_g_sig_block spec_g_sigaction spec_g_signal_mask spec_sigset_empty spec_sigset_rt */
static void case_test_g_sigaction_test_signals_test_g_sigaction(void){
	printf("  [signals 5] g_sigaction installation and failure paths        ... ");
	signal_reset();
	TEST_CHECK_EQ(g_sigaction(SIGTERM, g_handler_term), 0, "handler installed");
	TEST_CHECK_EQ(test_sig_action_calls, 1, "one sigaction call");
	TEST_CHECK_EQ(test_sig_fill_calls, 1, "signal mask filled");
	TEST_CHECK_EQ(test_sig_action_sigs[0], SIGTERM, "target signal recorded");
	TEST_CHECK(test_sig_action_handlers[0] == g_handler_term,
	           "handler pointer recorded");
	TEST_CHECK_EQ(test_sig_action_flags[0], SA_RESTART, "SA_RESTART set");
	sigset_t full;
	memset(&full, 0xff, sizeof(full));
	TEST_CHECK(memcmp(&test_sig_action_masks[0], &full, sizeof(full)) == 0,
	           "all signals blocked during handler");

	for (int pass = 0; pass < 2; ++pass) {
		signal_reset();
		test_sig_silent_fail = pass;
		test_sig_fail_fill = 1;
		TEST_CHECK_EQ(g_sigaction(SIGTERM, g_handler_term), -1,
		              "sigfillset failure returns -1 via DIE");
	}

	for (int pass = 0; pass < 2; ++pass) {
		signal_reset();
		test_sig_silent_fail = pass;
		test_sig_fail_action = SIGINT;
		TEST_CHECK_EQ(g_sigaction(SIGINT, g_handler_restart), -1,
		              "sigaction failure returns -1 via DIE");
	}
}
