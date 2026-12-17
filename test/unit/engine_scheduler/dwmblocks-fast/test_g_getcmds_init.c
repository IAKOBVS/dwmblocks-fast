/* Spec contracts: spec_B_ARG spec_B_FUNC spec_B_INTERVAL spec_B_SIGNAL spec_B_SLEEP spec_B_TOSTATUS spec_G_STATUSBLOCKLEN spec_LEN spec_MIN spec_b_blocks spec_b_init spec_b_intervals spec_b_signals spec_b_sleeps spec_b_statusblocks_len spec_b_statuses spec_b_tostatus_idxs spec_g_block_ty spec_g_blocks spec_g_getcmd spec_g_getcmds spec_g_getcmds_init spec_g_getcmds_sig spec_g_internal_getcmds spec_g_last_ns spec_g_mono_ns spec_g_next_deadline spec_g_rem_ns spec_g_restart spec_g_sched_ns spec_g_sleep_till spec_g_status_changed spec_g_status_changed_len spec_g_status_idx spec_g_status_mainloop spec_g_status_start_idx spec_g_ticks_advance spec_g_time spec_g_wake_min */
static void case_test_g_getcmds_init_test_scheduler_test_g_getcmds_init(void){
	printf("  [sched 3] g_getcmds_init sorts and preserves print order    ... ");
	engine_init();
	for (unsigned int i = 1; i < LEN(g_blocks); ++i)
		TEST_CHECK(B_INTERVAL(i - 1) <= B_INTERVAL(i),
		           "blocks sorted by interval");
	TEST_CHECK(permutation_is_complete(), "tostatus is a permutation");
	TEST_CHECK_EQ(g_wake_min, 0, "initial wake minimum is zero");

	test_engine_reset();
	g_blocks[4].interval = 0;
	test_set_block_signal(4, 1);
	g_getcmds_init();
	int found_signal_only = 0;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		if (B_SIGNAL(i) == 1 && B_INTERVAL(i) == (unsigned short)-1)
			found_signal_only = 1;
	TEST_CHECK(found_signal_only, "zero interval maps to signal-only sentinel");
}
