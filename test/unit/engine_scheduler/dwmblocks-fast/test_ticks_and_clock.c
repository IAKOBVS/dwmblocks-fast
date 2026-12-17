/* Spec contracts: spec_B_ARG spec_B_FUNC spec_B_INTERVAL spec_B_SIGNAL spec_B_SLEEP spec_B_TOSTATUS spec_G_STATUSBLOCKLEN spec_LEN spec_MIN spec_b_blocks spec_b_init spec_b_intervals spec_b_signals spec_b_sleeps spec_b_statusblocks_len spec_b_statuses spec_b_tostatus_idxs spec_g_block_ty spec_g_blocks spec_g_getcmd spec_g_getcmds spec_g_getcmds_init spec_g_getcmds_sig spec_g_internal_getcmds spec_g_last_ns spec_g_mono_ns spec_g_next_deadline spec_g_rem_ns spec_g_restart spec_g_sched_ns spec_g_sleep_till spec_g_status_changed spec_g_status_changed_len spec_g_status_idx spec_g_status_mainloop spec_g_status_start_idx spec_g_ticks_advance spec_g_time spec_g_wake_min */
static void case_test_ticks_and_clock_test_scheduler_test_ticks_and_clock(void){
	printf("  [sched 7] monotonic clock / tick carry / long stall clamp     ... ");
	clock_reset(12ULL * NS + 345);
	TEST_CHECK_EQ(g_mono_ns(), 12ULL * NS + 345, "clock converted to ns");
	TEST_CHECK_EQ(test_clock_gettime_calls, 1, "clock read once");

	engine_init();
	g_time = 0;
	g_last_ns = NS;
	g_rem_ns = 0;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		B_SLEEP(i) = 10;
	g_ticks_advance(NS + 500000000ULL);
	TEST_CHECK_EQ(g_time, 0, "sub-second delta increments no whole second");
	TEST_CHECK_EQ(g_rem_ns, 500000000ULL, "sub-second remainder carried");
	TEST_CHECK_EQ(B_SLEEP(0), 10, "sub-second delta does not decrement sleeps");
	g_ticks_advance(2ULL * NS + 700000000ULL);
	TEST_CHECK_EQ(g_time, 1, "one whole second counted");
	TEST_CHECK_EQ(g_rem_ns, 700000000ULL, "remainder preserved after tick");
	TEST_CHECK_EQ(B_SLEEP(0), 9, "countdown decremented by one second");

	engine_init();
	g_time = 0;
	g_last_ns = 0;
	g_rem_ns = 0;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		B_SLEEP(i) = 5;
	g_ticks_advance(100ULL * NS);
	TEST_CHECK_EQ(g_time, 100, "long stall counted exactly");
	TEST_CHECK_EQ(B_SLEEP(0), 0, "long stall clamps countdown to zero");
}
