/* Spec contracts: spec_B_ARG spec_B_FUNC spec_B_INTERVAL spec_B_SIGNAL spec_B_SLEEP spec_B_TOSTATUS spec_G_STATUSBLOCKLEN spec_LEN spec_MIN spec_b_blocks spec_b_init spec_b_intervals spec_b_signals spec_b_sleeps spec_b_statusblocks_len spec_b_statuses spec_b_tostatus_idxs spec_g_block_ty spec_g_blocks spec_g_getcmd spec_g_getcmds spec_g_getcmds_init spec_g_getcmds_sig spec_g_internal_getcmds spec_g_last_ns spec_g_mono_ns spec_g_next_deadline spec_g_rem_ns spec_g_restart spec_g_sched_ns spec_g_sleep_till spec_g_status_changed spec_g_status_changed_len spec_g_status_idx spec_g_status_mainloop spec_g_status_start_idx spec_g_ticks_advance spec_g_time spec_g_wake_min */
static void case_test_mainloop_test_scheduler_test_mainloop(void){
	printf("  [sched 10] mainloop tick / signal / restart / error           ... ");
	engine_init();
	clock_reset(0);
	TEST_CHECK_EQ(g_status_mainloop(), 0, "tick pass completes");
	TEST_CHECK(test_clock_gettime_calls >= 2, "clock sampled for start and tick");
	TEST_CHECK_EQ(test_x11_change_count, 1, "status published once");
	TEST_CHECK_EQ(test_x11_flush_count, 1, "X connection flushed once");
	TEST_CHECK_EQ(test_x11_change_prop, XA_WM_NAME, "WM_NAME updated");
	TEST_CHECK_EQ(test_x11_change_format, 8, "XA_STRING 8-bit format");
	TEST_CHECK_EQ(test_x11_change_mode, PropModeReplace, "property replaced");
	TEST_CHECK_EQ(g_status_changed, 0, "change count cleared after publish");
	TEST_CHECK_EQ(g_status_changed_len, 0, "length-change count cleared after publish");
	TEST_CHECK(g_sched_ns == g_next_deadline(), "deadline recomputed after pass");

	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		B_SLEEP(i) = 0;
	snprintf(test_engine_writers[0].text, sizeof(test_engine_writers[0].text), "X%u", 0u);
	TEST_CHECK_EQ(g_status_mainloop(), 0,
	              "same-length changed content takes the compare path");

	engine_init();
	g_signal_mask = (sig_atomic_t)(1u << 1);
	TEST_CHECK_EQ(g_status_mainloop(), 0, "signal pass completes");
	TEST_CHECK_EQ(g_signal_mask, 0, "signal mask atomically cleared");
	TEST_CHECK_EQ(test_x11_change_count, 1, "signal-driven status published");

	engine_init();
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		B_SIGNAL(i) = 0;
	B_SIGNAL(0) = 1;
	B_SIGNAL(1) = 3;
	memset(test_engine_writers, 0, sizeof(test_engine_writers));
	g_signal_mask = (sig_atomic_t)((1u << 1) | (1u << 3) | (1u << 5));
	TEST_CHECK_EQ(g_status_mainloop(), 0, "multi-bit signal pass completes");
	TEST_CHECK_EQ(g_signal_mask, 0, "multi-bit mask cleared");
	TEST_CHECK_EQ(test_engine_writers[writer_idx_for_func(B_FUNC(0))].calls, 1,
	              "signal 1 rendered its block");
	TEST_CHECK_EQ(test_engine_writers[writer_idx_for_func(B_FUNC(1))].calls, 1,
	              "signal 3 rendered its block");
	unsigned int unmatched_calls = 0;
	for (unsigned int i = 2; i < LEN(g_blocks); ++i)
		unmatched_calls += (unsigned int)test_engine_writers[writer_idx_for_func(B_FUNC(i))].calls;
	TEST_CHECK_EQ(unmatched_calls, 0, "unmatched blocks stay idle");

	engine_init();
	B_SLEEP(0) = 99;
	g_signal_mask = (sig_atomic_t)~(sig_atomic_t)0;
	g_restart = 1;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		memset(&test_engine_writers[i], 0, sizeof(test_engine_writers[i]));
	TEST_CHECK_EQ(g_status_mainloop(), 0, "restart pass completes");
	TEST_CHECK_EQ(g_restart, 0, "restart flag cleared");
	TEST_CHECK_EQ(B_SLEEP(0), 0, "b_init reset countdowns on restart");
	TEST_CHECK_EQ(g_wake_min, 0, "b_init reset wake_min on restart");
	TEST_CHECK_EQ(test_x11_change_count, 0, "restart pass publishes nothing");
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		TEST_CHECK_EQ(test_engine_writers[i].calls, 0,
		              "restart skips renderer passes");

	engine_init();
	unsigned int fail_idx = writer_idx_for_func(B_FUNC(0));
	test_engine_writers[fail_idx].return_null = 1;
	errno = EIO;
	TEST_CHECK_EQ(g_status_mainloop(), -1, "tick renderer failure propagates");

	engine_init();
	fail_idx = writer_idx_for_func(B_FUNC(0));
	test_engine_writers[fail_idx].return_null = 1;
	errno = 0;
	TEST_CHECK_EQ(g_status_mainloop(), -1,
	              "tick renderer failure without errno propagates");

	/* A renderer must return a pointer to the NUL inside its row; both a
	 * pointer past the row and one before it are rejected. */
	engine_init();
	fail_idx = writer_idx_for_func(B_FUNC(0));
	test_engine_writers[fail_idx].return_bad = 1;
	errno = EIO;
	TEST_CHECK_EQ(g_status_mainloop(), -1,
	              "renderer end past the row propagates");

	engine_init();
	fail_idx = writer_idx_for_func(B_FUNC(0));
	test_engine_writers[fail_idx].return_bad = -1;
	errno = EIO;
	TEST_CHECK_EQ(g_status_mainloop(), -1,
	              "renderer end before the row propagates");

	engine_init();
	unsigned int sig_fail_idx = writer_idx_for_func(B_FUNC(0));
	test_engine_writers[sig_fail_idx].return_null = 1;
	B_SIGNAL(0) = 1;
	g_signal_mask = (sig_atomic_t)(1u << 1);
	errno = EIO;
	TEST_CHECK_EQ(g_status_mainloop(), -1, "signal renderer failure propagates");

	engine_init();
	sig_fail_idx = writer_idx_for_func(B_FUNC(0));
	test_engine_writers[sig_fail_idx].return_null = 1;
	B_SIGNAL(0) = 1;
	g_signal_mask = (sig_atomic_t)(1u << 1);
	errno = 0;
	TEST_CHECK_EQ(g_status_mainloop(), -1,
	              "signal renderer failure without errno propagates");

	engine_init();
	g_write_dst = G_WRITE_STDOUT;
	test_sched_write_fail = 1;
	TEST_CHECK_EQ(g_status_mainloop(), -1, "status write failure propagates");

	engine_init();
	g_write_dst = G_WRITE_STDOUT;
	test_sched_write_fail = 1;
	test_sched_write_silent = 1;
	errno = 0;
	TEST_CHECK_EQ(g_status_mainloop(), -1,
	              "status write failure without errno propagates");
}
