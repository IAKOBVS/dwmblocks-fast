/* Spec contracts: spec_B_SIGNAL spec_DIE spec_G_SIGNAL_MAX spec_SIGMINUS spec_g_handler_restart spec_g_handler_sig spec_g_handler_sig_dummy spec_g_handler_term spec_g_init_signals spec_g_restart spec_g_sig_block spec_g_sigaction spec_g_signal_mask spec_sigset_empty spec_sigset_rt */
/* Run each failure twice: once with the mock setting errno and once
 * silently, covering both arms of DIE's errno diagnostic. */
#define EXPECT_INIT_FAIL(setup, msg)                                    \
	for (int pass_ = 0; pass_ < 2; ++pass_) {                       \
		signal_reset();                                         \
		test_sig_silent_fail = pass_;                            \
		setup;                                                  \
		TEST_CHECK_EQ(g_init_signals(), -1, msg);                \
	}
static void case_test_g_init_signals_test_signals_test_g_init_signals(void){
	printf("  [signals 7] g_init_signals installs handlers and blocks      ... ");
	signal_reset();
	test_engine_reset();
	g_getcmds_init();
	TEST_CHECK_EQ(g_init_signals(), 0, "signal setup succeeds");
	TEST_CHECK_EQ(test_sig_empty_calls, 2, "both signal sets emptied");
	TEST_CHECK(handler_installed(SIGTERM, g_handler_term), "SIGTERM handler installed");
	TEST_CHECK(handler_installed(SIGINT, g_handler_term), "SIGINT handler installed");
	TEST_CHECK(handler_installed(SIGHUP, g_handler_restart), "SIGHUP handler installed");
	TEST_CHECK_EQ(test_sig_procmask_calls, 1, "signals blocked once");
#if HAVE_RT_SIGNALS
	TEST_CHECK(handler_installed(SIGRTMIN, g_handler_sig_dummy),
	           "RT dummy handler installed");
#endif
	int block_handlers = 0;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		if (B_SIGNAL(i) == 0)
			continue;
		int target = (int)SIGMINUS + (int)B_SIGNAL(i);
		if (handler_installed(target, g_handler_sig))
			++block_handlers;
	}
	TEST_CHECK(block_handlers > 0, "at least one block signal handler installed");

	EXPECT_INIT_FAIL(test_sig_fail_empty = 1,
	                 "sigemptyset failure propagates");
	EXPECT_INIT_FAIL(test_sig_fail_fill = 1,
	                 "sigfillset failure propagates");
	EXPECT_INIT_FAIL(test_sig_fail_add = 1,
	                 "sigaddset failure propagates");
	EXPECT_INIT_FAIL(test_sig_fail_action = SIGTERM,
	                 "sigaction failure propagates");
	EXPECT_INIT_FAIL(test_sig_fail_empty_at = 2,
	                 "second sigemptyset failure propagates");
	EXPECT_INIT_FAIL(test_sig_fail_add_at = SIGRTMAX - SIGRTMIN + 2,
	                 "block signal sigaddset failure propagates");

	int block_sig = 0;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		if (B_SIGNAL(i) > 0) {
			block_sig = (int)SIGMINUS + (int)B_SIGNAL(i);
			break;
		}
	}
	TEST_CHECK(block_sig > 0, "a block uses a signal");
	for (int pass_ = 0; pass_ < 2; ++pass_) {
		signal_reset();
		test_sig_silent_fail = pass_;
		test_sig_fail_action = block_sig;
		test_sig_fail_action_handler = g_handler_sig;
		TEST_CHECK_EQ(g_init_signals(), -1,
		              "block target sigaction failure propagates");
	}
	EXPECT_INIT_FAIL(test_sig_fail_action = SIGINT,
	                 "SIGINT handler failure propagates");
	EXPECT_INIT_FAIL(test_sig_fail_action = SIGHUP,
	                 "SIGHUP handler failure propagates");

#if HAVE_RT_SIGNALS
	/* The RT dummy handler install is the first sigaction in the loop; a
	 * failure there must propagate before any block handler is touched. */
	for (int pass_ = 0; pass_ < 2; ++pass_) {
		signal_reset();
		test_sig_silent_fail = pass_;
		test_sig_fail_action = SIGRTMIN;
		test_sig_fail_action_handler = g_handler_sig_dummy;
		TEST_CHECK_EQ(g_init_signals(), -1,
		              "RT dummy sigaction failure propagates");
	}
	B_SIGNAL(0) = G_SIGNAL_MAX + 1;
	for (int pass_ = 0; pass_ < 2; ++pass_) {
		signal_reset();
		errno = pass_ ? 0 : EIO;
		TEST_CHECK_EQ(g_init_signals(), -1, "target above SIGRTMAX rejected");
	}
#endif
}
#undef EXPECT_INIT_FAIL
