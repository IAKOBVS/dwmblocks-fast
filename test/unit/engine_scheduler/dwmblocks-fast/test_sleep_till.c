/* Spec contracts: spec_B_ARG spec_B_FUNC spec_B_INTERVAL spec_B_SIGNAL spec_B_SLEEP spec_B_TOSTATUS spec_G_STATUSBLOCKLEN spec_LEN spec_MIN spec_b_blocks spec_b_init spec_b_intervals spec_b_signals spec_b_sleeps spec_b_statusblocks_len spec_b_statuses spec_b_tostatus_idxs spec_g_block_ty spec_g_blocks spec_g_getcmd spec_g_getcmds spec_g_getcmds_init spec_g_getcmds_sig spec_g_internal_getcmds spec_g_last_ns spec_g_mono_ns spec_g_next_deadline spec_g_rem_ns spec_g_restart spec_g_sched_ns spec_g_sleep_till spec_g_status_changed spec_g_status_changed_len spec_g_status_idx spec_g_status_mainloop spec_g_status_start_idx spec_g_ticks_advance spec_g_time spec_g_wake_min */
static void case_test_sleep_till_test_scheduler_test_sleep_till(void){
	printf("  [sched 9] sleep_till waits / skips past / returns on EINTR    ... ");
	clock_reset(5ULL * NS);
	TEST_CHECK_EQ(g_sleep_till(4ULL * NS), 0, "past deadline returns immediately");
	TEST_CHECK_EQ(test_pselect_calls, 0, "no sleep for past deadline");

	clock_reset(5ULL * NS);
	TEST_CHECK_EQ(g_sleep_till(5ULL * NS + 500000000ULL), 0,
	              "future deadline is reached");
	TEST_CHECK_EQ(test_pselect_calls, 1, "one pselect for a full wait");
	TEST_CHECK_EQ(test_pselect_last_timeout.tv_sec, 0, "timeout seconds");
	TEST_CHECK_EQ(test_pselect_last_timeout.tv_nsec, 500000000L, "timeout nanoseconds");
	TEST_CHECK_EQ(test_clock_ns, 5ULL * NS + 500000000ULL, "clock advanced to deadline");
	TEST_CHECK(test_pselect_have_mask, "signal mask supplied to pselect");
	TEST_CHECK(memcmp(&test_pselect_last_mask, &sigset_empty, sizeof(sigset_t)) == 0,
	           "empty mask passed to pselect");

	clock_reset(7ULL * NS);
	test_pselect_eintr = 1;
	TEST_CHECK_EQ(g_sleep_till(9ULL * NS), 1, "EINTR returns early");
	TEST_CHECK_EQ(test_clock_ns, 7ULL * NS, "clock not advanced on EINTR");
}
