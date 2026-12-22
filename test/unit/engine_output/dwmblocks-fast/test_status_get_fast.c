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

	/* Byte offsets above 255 must survive the cache. */
	output_reset();
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		B_PAD_LEFT(i) = "";
		B_PAD_RIGHT(i) = "";
		B_STATUSBLOCKS_LEN(i) = 0;
	}
	for (unsigned int i = 0; i < 9; ++i) {
		memset(g_statusblocks[i], 'A' + (int)i, G_STATUSBLOCKLEN);
		B_STATUSBLOCKS_LEN(i) = G_STATUSBLOCKLEN;
	}
	g_status_changed_len = 0;
	g_status_changed = 2;
	g_status_start_idx = 0;
	(void)g_status_get(g_status_str);
	g_status_str_len = (unsigned int)strlen(g_status_str);
	TEST_CHECK_EQ(g_status_idx[8], 8 * G_STATUSBLOCKLEN,
	              "offset above 255 cached untruncated");
	memset(g_statusblocks[8], 'Z', G_STATUSBLOCKLEN);
	g_status_changed = 1;
	g_status_changed_len = 0;
	g_status_start_idx = 8;
	(void)g_status_get(g_status_str);
	TEST_CHECK_EQ((unsigned char)g_status_str[8 * G_STATUSBLOCKLEN], 'Z',
	              "fast path updated the row at its true offset");
	TEST_CHECK_EQ((unsigned char)g_status_str[0], 'A',
	              "fast path left earlier rows intact");
}
/* Spec contracts: spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN spec_g_status_get spec_g_status_idx spec_g_status_start_idx spec_g_status_str spec_g_status_str_len */
static void case_test_status_get_fast_offset_test_output_test_status_get_fast_offset(void){
	printf("  [output 10] g_status_get fast path at a nonzero offset      ... ");
	output_reset();
	memset(g_status_idx, 0, sizeof(g_status_idx));
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		B_PAD_LEFT(i) = "";
		B_PAD_RIGHT(i) = "|";
		memset(g_statusblocks[i], 0, sizeof(g_statusblocks[i]));
		B_STATUSBLOCKS_LEN(i) = 0;
	}
	const char *lefts[] = { "[", "<", "(" };
	const char *rights[] = { "]", ">", ")" };
	const char *values[] = { "AA", "BB", "CC" };
	for (unsigned int i = 0; i < LEN(values); ++i) {
		B_PAD_LEFT(i) = lefts[i];
		B_PAD_RIGHT(i) = rights[i];
		snprintf(g_statusblocks[i], sizeof(g_statusblocks[i]), "%s", values[i]);
		B_STATUSBLOCKS_LEN(i) = (unsigned char)strlen(values[i]);
	}
	g_status_start_idx = 0;
	g_status_changed = 2;
	g_status_changed_len = 0;
	g_status_str[0] = '\0';
	(void)g_status_get(g_status_str);
	TEST_CHECK_STR(g_status_str, "[AA]<BB>(CC)", "initial composition with pads");
	g_status_str_len = (unsigned int)strlen(g_status_str);
	const unsigned int cached = g_status_idx[1];
	TEST_CHECK(cached != 0, "middle row has a nonzero cached offset");

	/* Same-length change on the middle row: the fast path must keep the
	 * pad_left prefix and write the row at its cached offset. */
	memcpy(g_statusblocks[1], "XY", 2);
	g_status_start_idx = 1;
	g_status_changed = 1;
	g_status_changed_len = 0;
	char *end = g_status_get(g_status_str);
	TEST_CHECK_STR(g_status_str, "[AA]<XY>(CC)", "fast path kept pad_left at nonzero offset");
	TEST_CHECK(end == g_status_str + g_status_str_len, "fast path end pointer unchanged");
	TEST_CHECK_EQ(g_status_idx[1], cached, "cached offset reused");
	TEST_CHECK_EQ(g_status_start_idx, (unsigned int)-1, "start index reset");
}
/* Spec contracts: spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN spec_g_status_get spec_g_status_idx spec_g_status_start_idx spec_g_status_str spec_g_status_str_len */
static void case_test_status_get_fast_wide_test_output_test_status_get_fast_wide(void){
	printf("  [output 11] g_status_get fast path past a 255-byte offset  ... ");
	output_reset();
	memset(g_status_idx, 0, sizeof(g_status_idx));
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		B_PAD_LEFT(i) = "";
		B_PAD_RIGHT(i) = "";
		memset(g_statusblocks[i], 0, sizeof(g_statusblocks[i]));
		B_STATUSBLOCKS_LEN(i) = 0;
	}
	const char *pad_left = "....................";   /* 20 bytes */
	const char *pad_right = "........";              /*  8 bytes */
	for (unsigned int i = 0; i < 6; ++i) {
		B_PAD_LEFT(i) = pad_left;
		B_PAD_RIGHT(i) = pad_right;
		memset(g_statusblocks[i], 'A' + (int)i, G_STATUSBLOCKLEN);
		B_STATUSBLOCKS_LEN(i) = G_STATUSBLOCKLEN;
	}
	g_status_start_idx = 0;
	g_status_changed = 2;
	g_status_changed_len = 0;
	g_status_str[0] = '\0';
	(void)g_status_get(g_status_str);
	g_status_str_len = (unsigned int)strlen(g_status_str);
	const unsigned int row = 5;
	const unsigned int row_len = strlen(pad_left) + G_STATUSBLOCKLEN + strlen(pad_right);
	TEST_CHECK_EQ(g_status_idx[row], row * row_len, "offset past 255 cached untruncated");
	TEST_CHECK(g_status_idx[row] > 255, "cached offset exceeds one byte");

	memset(g_statusblocks[row], 'Z', G_STATUSBLOCKLEN);
	g_status_start_idx = row;
	g_status_changed = 1;
	g_status_changed_len = 0;
	char *end = g_status_get(g_status_str);
	TEST_CHECK_EQ((unsigned char)g_status_str[g_status_idx[row]], '.',
	              "pad_left at the wide offset is intact");
	TEST_CHECK_EQ((unsigned char)g_status_str[g_status_idx[row] + strlen(pad_left)], 'Z',
	              "row replaced after pad_left at the wide offset");
	TEST_CHECK_EQ((unsigned char)g_status_str[g_status_idx[row] + strlen(pad_left) + G_STATUSBLOCKLEN - 1], 'Z',
	              "last row byte replaced");
	TEST_CHECK_EQ((unsigned char)g_status_str[0], '.', "first row untouched");
	TEST_CHECK(end == g_status_str + g_status_str_len, "wide fast path end pointer unchanged");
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
