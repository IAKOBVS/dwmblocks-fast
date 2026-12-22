/* Spec contracts: spec_B_ARG spec_B_FUNC spec_B_INTERVAL spec_B_SIGNAL spec_B_SLEEP spec_B_TOSTATUS spec_G_STATUSBLOCKLEN spec_LEN spec_MIN spec_b_blocks spec_b_init spec_b_intervals spec_b_signals spec_b_sleeps spec_b_statusblocks_len spec_b_statuses spec_b_tostatus_idxs spec_g_block_ty spec_g_blocks spec_g_getcmd spec_g_getcmds spec_g_getcmds_init spec_g_getcmds_sig spec_g_internal_getcmds spec_g_last_ns spec_g_mono_ns spec_g_next_deadline spec_g_rem_ns spec_g_restart spec_g_sched_ns spec_g_sleep_till spec_g_status_changed spec_g_status_changed_len spec_g_status_idx spec_g_status_mainloop spec_g_status_start_idx spec_g_ticks_advance spec_g_time spec_g_wake_min */
static char *
test_full_row_writer(char *dst, unsigned int dst_size, const char *arg,
                     unsigned short *interval)
{
	(void)arg;
	(void)interval;
	memset(dst, 'R', dst_size);
	return dst + dst_size;
}

static char *
test_out_of_row_writer(char *dst, unsigned int dst_size, const char *arg,
                       unsigned short *interval)
{
	(void)dst_size;
	(void)arg;
	(void)interval;
	dst[0] = 'X';
	return dst + sizeof(g_statusblocks[0]) + 1;
}

static void case_test_tick_failures_test_scheduler_test_tick_failures(void){
	printf("  [sched 5] tick pass renderer failures                       ... ");
	engine_init();
	unsigned int null_idx = writer_idx_for_func(B_FUNC(0));
	B_FUNC(0) = NULL;
	TEST_CHECK_EQ(g_getcmds(), 0, "NULL callback is skipped safely");
	TEST_CHECK_EQ(test_engine_writers[null_idx].calls, 0,
	              "NULL callback is not invoked");

	engine_init();
	unsigned int idx = writer_idx_for_func(B_FUNC(0));
	test_engine_writers[idx].return_null = 1;
	TEST_CHECK_EQ(g_getcmds(), -1, "NULL renderer result fails via DIE");

	engine_init();
	B_FUNC(0) = test_full_row_writer;
	TEST_CHECK_EQ(g_getcmds(), -1, "full row without a NUL is rejected");
	TEST_CHECK_EQ(B_STATUSBLOCKS_LEN(B_TOSTATUS(0)), 0,
	              "full row is not stored");

	engine_init();
	B_FUNC(0) = test_out_of_row_writer;
	TEST_CHECK_EQ(g_getcmds(), -1, "end pointer outside the row is rejected");
}
