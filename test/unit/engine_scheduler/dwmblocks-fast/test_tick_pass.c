/* Spec contracts: spec_B_ARG spec_B_FUNC spec_B_INTERVAL spec_B_SIGNAL spec_B_SLEEP spec_B_TOSTATUS spec_G_STATUSBLOCKLEN spec_LEN spec_MIN spec_b_blocks spec_b_init spec_b_intervals spec_b_signals spec_b_sleeps spec_b_statusblocks_len spec_b_statuses spec_b_tostatus_idxs spec_g_block_ty spec_g_blocks spec_g_getcmd spec_g_getcmds spec_g_getcmds_init spec_g_getcmds_sig spec_g_internal_getcmds spec_g_last_ns spec_g_mono_ns spec_g_next_deadline spec_g_rem_ns spec_g_restart spec_g_sched_ns spec_g_sleep_till spec_g_status_changed spec_g_status_changed_len spec_g_status_idx spec_g_status_mainloop spec_g_status_start_idx spec_g_ticks_advance spec_g_time spec_g_wake_min */
static void case_test_tick_pass_test_scheduler_test_tick_pass(void){
	printf("  [sched 4] tick pass / change suppression / length changes    ... ");
	engine_init();
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		B_SLEEP(i) = (i % 3 == 0) ? 0 : 4;
	TEST_CHECK_EQ(g_getcmds(), 0, "tick pass succeeds");
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		if (i % 3 == 0) {
			TEST_CHECK_EQ(B_SLEEP(i), (unsigned short)(B_INTERVAL(i) - 1),
			              "due block countdown reloaded");
			TEST_CHECK_EQ(test_engine_writers[writer_idx_for_func(B_FUNC(i))].calls,
			              1, "due block rendered once");
		} else {
			TEST_CHECK_EQ(B_SLEEP(i), 4, "sleeping block untouched");
		}
	}
	unsigned int expected_min = B_SLEEP(0);
	for (unsigned int i = 1; i < LEN(g_blocks); ++i)
		expected_min = MIN(expected_min, B_SLEEP(i));
	TEST_CHECK_EQ(g_wake_min, expected_min, "wake_min is the minimum countdown");

	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		B_SLEEP(i) = 0;
	g_status_changed = 0;
	g_status_changed_len = 0;
	g_status_start_idx = (unsigned int)-1;
	TEST_CHECK_EQ(g_getcmds(), 0, "full pass populates every row");
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		B_SLEEP(i) = 0;
	g_status_changed = 0;
	g_status_changed_len = 0;
	g_status_start_idx = (unsigned int)-1;
	TEST_CHECK_EQ(g_getcmds(), 0, "second identical pass succeeds");
	TEST_CHECK_EQ(g_status_changed, 0, "unchanged rows are suppressed");

	unsigned int idx = writer_idx_for_func(B_FUNC(0));
	snprintf(test_engine_writers[idx].text,
	         sizeof(test_engine_writers[idx].text), "LONG");
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		B_SLEEP(i) = 0;
	g_status_changed = 0;
	g_status_changed_len = 0;
	g_status_start_idx = (unsigned int)-1;
	TEST_CHECK_EQ(g_getcmds(), 0, "length-change pass succeeds");
	TEST_CHECK_EQ(g_status_changed, 1, "exactly one row changed");
	TEST_CHECK(g_status_changed_len > 0, "length change is recorded");
	TEST_CHECK_EQ(g_status_start_idx, B_TOSTATUS(0), "earliest changed index recorded");
}
