/* Spec contracts: spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN spec_G_STATUSLEN spec_g_XStoreNameLen spec_g_dpy spec_g_init_x11 spec_g_screen spec_g_status_changed spec_g_status_changed_len spec_g_status_get spec_g_status_idx spec_g_status_start_idx spec_g_status_str spec_g_status_str_len spec_g_status_write spec_g_status_write_stdout spec_g_status_write_x11 spec_g_statusblocks spec_g_win_root spec_g_write_dst spec_g_write_ty */
static void case_test_status_get_slow_test_output_test_status_get_slow(void){
	printf("  [output 1] g_status_get slow path / empty rows / bounds      ... ");
	output_reset();
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		B_PAD_LEFT(i) = "";
		B_PAD_RIGHT(i) = "|";
		memset(g_statusblocks[i], 0, sizeof(g_statusblocks[i]));
		B_STATUSBLOCKS_LEN(i) = 0;
	}
	const char *values[] = { "A", "", "BB" };
	for (unsigned int i = 0; i < LEN(values); ++i) {
		snprintf(g_statusblocks[i], sizeof(g_statusblocks[i]), "%s", values[i]);
		B_STATUSBLOCKS_LEN(i) = (unsigned char)strlen(values[i]);
	}
	g_status_start_idx = 0;
	g_status_changed = 2;
	g_status_changed_len = 0;
	g_status_str[0] = '\0';
	char *end = g_status_get(g_status_str);
	TEST_CHECK_STR(g_status_str, "A|BB|", "slow path composes only non-empty rows");
	TEST_CHECK(end == g_status_str + strlen(g_status_str),
	           "end pointer is the composed string terminator");
	TEST_CHECK_EQ(g_status_start_idx, (unsigned int)-1, "start index reset after build");
	TEST_CHECK(strlen(g_status_str) < G_STATUSLEN, "composed text fits status buffer");
}
/* Spec contracts: spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN spec_g_status_get spec_g_status_idx spec_g_status_start_idx spec_g_status_str */
static void case_test_status_get_slow_middle_test_output_test_status_get_slow_middle(void){
	printf("  [output 9] g_status_get slow path restarts from the middle ... ");
	output_reset();
	memset(g_status_idx, 0, sizeof(g_status_idx));
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		B_PAD_LEFT(i) = "";
		B_PAD_RIGHT(i) = "|";
		memset(g_statusblocks[i], 0, sizeof(g_statusblocks[i]));
		B_STATUSBLOCKS_LEN(i) = 0;
	}
	const char *values[] = { "A", "BB", "CCC" };
	for (unsigned int i = 0; i < LEN(values); ++i) {
		snprintf(g_statusblocks[i], sizeof(g_statusblocks[i]), "%s", values[i]);
		B_STATUSBLOCKS_LEN(i) = (unsigned char)strlen(values[i]);
	}
	g_status_start_idx = 0;
	g_status_changed = 2;
	g_status_changed_len = 0;
	g_status_str[0] = '\0';
	(void)g_status_get(g_status_str);
	TEST_CHECK_STR(g_status_str, "A|BB|CCC|", "initial full composition");

	/* Restart at row 1 with a length change: the cached prefix must survive. */
	snprintf(g_statusblocks[1], sizeof(g_statusblocks[1]), "%s", "DDDD");
	B_STATUSBLOCKS_LEN(1) = 4;
	g_status_start_idx = 1;
	g_status_changed = 1;
	g_status_changed_len = 1;
	char *end = g_status_get(g_status_str);
	TEST_CHECK_STR(g_status_str, "A|DDDD|CCC|", "suffix rebuilt from the middle index");
	TEST_CHECK(end == g_status_str + strlen(g_status_str), "middle path end pointer");
	TEST_CHECK_EQ(g_status_start_idx, (unsigned int)-1, "start index reset after middle rebuild");
	TEST_CHECK_EQ(g_status_idx[1], 2, "middle index cached at its true offset");
}
