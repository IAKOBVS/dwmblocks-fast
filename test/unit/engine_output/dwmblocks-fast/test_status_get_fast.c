/* Spec contracts: spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN spec_G_STATUSLEN spec_g_XStoreNameLen spec_g_dpy spec_g_init_x11 spec_g_screen spec_g_status_changed spec_g_status_changed_len spec_g_status_get spec_g_status_idx spec_g_status_start_idx spec_g_status_str spec_g_status_str_len spec_g_status_write spec_g_status_write_stdout spec_g_status_write_x11 spec_g_statusblocks spec_g_win_root spec_g_write_dst spec_g_write_ty */
static void case_test_status_get_fast_test_output_test_status_get_fast(void){
	printf("  [output 2] g_status_get fast path for one same-length row    ... ");
	output_reset();
	setup_single_row("AB");
	(void)g_status_get(g_status_str);
	g_status_str_len = strlen(g_status_str);
	const unsigned int cached = g_status_idx[B_TOSTATUS(0)];

	unsigned int pi = B_TOSTATUS(0);
	g_statusblocks[pi][0] = 'X';
	g_statusblocks[pi][1] = 'Y';
	g_status_start_idx = pi;
	g_status_changed = 1;
	g_status_changed_len = 0;
	char *end = g_status_get(g_status_str);
	TEST_CHECK_STR(g_status_str, "XY", "fast path replaced the single changed row");
	TEST_CHECK(end == g_status_str + 2, "fast path end pointer");
	TEST_CHECK_EQ(g_status_idx[pi], cached, "cached offset reused on fast path");
	TEST_CHECK_EQ(g_status_start_idx, (unsigned int)-1, "start index reset on fast path");
}
/* Spec contracts: spec_B_STATUSBLOCKS_LEN spec_g_status_get */
static void case_test_status_get_fast_empty_test_output_test_status_get_fast_empty(void){
	printf("  [output 8] g_status_get fast path skips an empty row         ... ");
	output_reset();
	setup_single_row("");
	(void)g_status_get(g_status_str);
	g_status_str_len = strlen(g_status_str);
	unsigned int pi = B_TOSTATUS(0);
	g_status_start_idx = pi;
	g_status_changed = 1;
	g_status_changed_len = 0;
	char *end = g_status_get(g_status_str);
	TEST_CHECK(end == g_status_str + S_LEN(G_STATUS_PAD_LEFT) + g_status_idx[pi],
	           "empty row leaves the composed buffer untouched");
	TEST_CHECK_EQ(g_status_start_idx, (unsigned int)-1, "start index reset");
}
