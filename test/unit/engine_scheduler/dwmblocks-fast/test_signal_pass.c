/* Spec contracts: spec_B_ARG spec_B_FUNC spec_B_INTERVAL spec_B_SIGNAL spec_B_SLEEP spec_B_TOSTATUS spec_G_STATUSBLOCKLEN spec_LEN spec_MIN spec_b_blocks spec_b_init spec_b_intervals spec_b_signals spec_b_sleeps spec_b_statusblocks_len spec_b_statuses spec_b_tostatus_idxs spec_g_block_ty spec_g_blocks spec_g_getcmd spec_g_getcmds spec_g_getcmds_init spec_g_getcmds_sig spec_g_internal_getcmds spec_g_last_ns spec_g_mono_ns spec_g_next_deadline spec_g_rem_ns spec_g_restart spec_g_sched_ns spec_g_sleep_till spec_g_status_changed spec_g_status_changed_len spec_g_status_idx spec_g_status_mainloop spec_g_status_start_idx spec_g_ticks_advance spec_g_time spec_g_wake_min */
static void case_test_signal_pass_test_scheduler_test_signal_pass(void){
	printf("  [sched 6] signal pass renders only matching blocks           ... ");
	engine_init();
	unsigned int match = 0;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		B_SLEEP(i) = 3;
		if (B_SIGNAL(i) == 1)
			match = i;
	}
	TEST_CHECK(match != 0 || B_SIGNAL(0) == 1, "a block uses signal 1");
	memset(test_engine_writers, 0, sizeof(test_engine_writers));
	TEST_CHECK_EQ(g_getcmds_sig(1), 0, "signal pass succeeds");
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		unsigned int wi = writer_idx_for_func(B_FUNC(i));
		int expected = (B_SIGNAL(i) == 1) ? 1 : 0;
		TEST_CHECK_EQ(test_engine_writers[wi].calls, expected,
		              "only signal-matched block rendered");
		TEST_CHECK_EQ(B_SLEEP(i), 3, "signal pass does not decrement countdowns");
	}
	TEST_CHECK_EQ(g_wake_min, 3, "signal pass still snapshots every countdown");

	engine_init();
	unsigned int idx = writer_idx_for_func(B_FUNC(0));
	test_engine_writers[idx].return_null = 1;
	test_set_block_signal(0, 2);
	B_SIGNAL(0) = 2;
	TEST_CHECK_EQ(g_getcmds_sig(2), -1, "signal renderer failure propagates");
}
