/* Spec contracts: spec_B_ARG spec_B_FUNC spec_B_INTERVAL spec_B_SIGNAL spec_B_SLEEP spec_B_TOSTATUS spec_G_STATUSBLOCKLEN spec_LEN spec_MIN spec_b_blocks spec_b_init spec_b_intervals spec_b_signals spec_b_sleeps spec_b_statusblocks_len spec_b_statuses spec_b_tostatus_idxs spec_g_block_ty spec_g_blocks spec_g_getcmd spec_g_getcmds spec_g_getcmds_init spec_g_getcmds_sig spec_g_internal_getcmds spec_g_last_ns spec_g_mono_ns spec_g_next_deadline spec_g_rem_ns spec_g_restart spec_g_sched_ns spec_g_sleep_till spec_g_status_changed spec_g_status_changed_len spec_g_status_idx spec_g_status_mainloop spec_g_status_start_idx spec_g_ticks_advance spec_g_time spec_g_wake_min */
static void case_test_g_getcmd_test_scheduler_test_g_getcmd(void){
	printf("  [sched 1] g_getcmd forwards size/arg/interval and NULL      ... ");
	test_engine_reset();
	char dst[G_STATUSBLOCKLEN] = { 0 };
	unsigned short interval = 7;
	char *end = g_getcmd(dst, b_write_time, "arg", &interval);
	TEST_CHECK(end != NULL, "renderer returned an end pointer");
	TEST_CHECK_EQ(end - dst, 3, "rendered length");
	TEST_CHECK_STR(dst, "b16", "rendered text");
	TEST_CHECK_EQ(test_engine_writers[16].seen_size, G_STATUSBLOCKLEN,
	              "canonical 32-byte row size");
	TEST_CHECK_STR(test_engine_writers[16].seen_arg, "arg", "opaque arg forwarded");

	test_engine_writers[16].rewrite = 11;
	interval = 7;
	(void)g_getcmd(dst, b_write_time, NULL, &interval);
	TEST_CHECK_EQ(interval, 11, "renderer rewrote its countdown");

	test_engine_writers[16].return_null = 1;
	TEST_CHECK(g_getcmd(dst, b_write_time, NULL, &interval) == NULL,
	           "renderer failure is returned verbatim");
}
