/* Spec contracts: spec_B_ARG spec_B_FUNC spec_B_INTERVAL spec_B_SIGNAL spec_B_SLEEP spec_B_TOSTATUS spec_G_STATUSBLOCKLEN spec_LEN spec_MIN spec_b_blocks spec_b_init spec_b_intervals spec_b_signals spec_b_sleeps spec_b_statusblocks_len spec_b_statuses spec_b_tostatus_idxs spec_g_block_ty spec_g_blocks spec_g_getcmd spec_g_getcmds spec_g_getcmds_init spec_g_getcmds_sig spec_g_internal_getcmds spec_g_last_ns spec_g_mono_ns spec_g_next_deadline spec_g_rem_ns spec_g_restart spec_g_sched_ns spec_g_sleep_till spec_g_status_changed spec_g_status_changed_len spec_g_status_idx spec_g_status_mainloop spec_g_status_start_idx spec_g_ticks_advance spec_g_time spec_g_wake_min */
static void case_test_b_init_test_scheduler_test_b_init(void){
	printf("  [sched 2] b_init validation / boundaries / array seeding     ... ");
	static char pad_left[17];
	static char pad_right[17];
	test_engine_reset();
	memset(pad_left, 'x', 16);
	pad_left[16] = '\0';
	memset(pad_right, 'y', 16);
	pad_right[16] = '\0';
	g_blocks[0].pad_left = pad_left;
	g_blocks[0].pad_right = pad_right;
	g_blocks[0].interval = 3;
	test_set_block_signal(0, G_SIGNAL_MAX);
	TEST_CHECK_EQ(b_init(), 0, "pad sum of exactly 32 is accepted");
	TEST_CHECK_EQ(B_INTERVAL(0), 3, "interval copied");
	TEST_CHECK_EQ(B_SIGNAL(0), G_SIGNAL_MAX, "signal maximum accepted");
	TEST_CHECK_EQ(B_TOSTATUS(0), 0, "print index copied");
	TEST_CHECK_EQ(B_SLEEP(0), 0, "countdown starts at zero");
	TEST_CHECK_EQ(g_wake_min, 0, "wake minimum starts at zero");

	test_engine_reset();
	g_blocks[0].func = NULL;
	errno = EIO;
	TEST_CHECK_EQ(b_init(), -1, "NULL renderer rejected");
	errno = 0;
	TEST_CHECK_EQ(b_init(), -1, "NULL renderer rejected without errno");

	test_engine_reset();
	test_set_block_signal(0, G_SIGNAL_MAX + 1);
	errno = EIO;
	TEST_CHECK_EQ(b_init(), -1, "out-of-range signal rejected");
	errno = 0;
	TEST_CHECK_EQ(b_init(), -1, "out-of-range signal rejected without errno");

	test_engine_reset();
	static char pad_long[34];
	memset(pad_long, 'z', 33);
	pad_long[33] = '\0';
	g_blocks[0].pad_left = pad_long;
	g_blocks[0].pad_right = "";
	errno = EIO;
	TEST_CHECK_EQ(b_init(), -1, "pad sum above 32 rejected");
	errno = 0;
	TEST_CHECK_EQ(b_init(), -1, "pad sum above 32 rejected without errno");
}
