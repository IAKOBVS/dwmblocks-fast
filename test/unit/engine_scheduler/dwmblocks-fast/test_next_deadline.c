/* Spec contracts: spec_B_ARG spec_B_FUNC spec_B_INTERVAL spec_B_SIGNAL spec_B_SLEEP spec_B_TOSTATUS spec_G_STATUSBLOCKLEN spec_LEN spec_MIN spec_b_blocks spec_b_init spec_b_intervals spec_b_signals spec_b_sleeps spec_b_statusblocks_len spec_b_statuses spec_b_tostatus_idxs spec_g_block_ty spec_g_blocks spec_g_getcmd spec_g_getcmds spec_g_getcmds_init spec_g_getcmds_sig spec_g_internal_getcmds spec_g_last_ns spec_g_mono_ns spec_g_next_deadline spec_g_rem_ns spec_g_restart spec_g_sched_ns spec_g_sleep_till spec_g_status_changed spec_g_status_changed_len spec_g_status_idx spec_g_status_mainloop spec_g_status_start_idx spec_g_ticks_advance spec_g_time spec_g_wake_min */
static void case_test_next_deadline_test_scheduler_test_next_deadline(void){
	printf("  [sched 8] next_deadline formula and zero-wake boundary        ... ");
	g_last_ns = 10ULL * NS;
	g_rem_ns = 250000000ULL;
	g_wake_min = 2;
	TEST_CHECK_EQ(g_next_deadline(), 12ULL * NS + 750000000ULL,
	              "deadline excludes carried remainder");
	g_wake_min = 0;
	TEST_CHECK_EQ(g_next_deadline(), 10ULL * NS + 750000000ULL,
	              "zero wake still schedules next boundary");
}
