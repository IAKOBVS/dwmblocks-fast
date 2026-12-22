/* Spec contracts: spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN spec_G_STATUSLEN spec_g_XStoreNameLen spec_g_dpy spec_g_init_x11 spec_g_screen spec_g_status_changed spec_g_status_changed_len spec_g_status_get spec_g_status_idx spec_g_status_start_idx spec_g_status_str spec_g_status_str_len spec_g_status_write spec_g_status_write_stdout spec_g_status_write_x11 spec_g_statusblocks spec_g_win_root spec_g_write_dst spec_g_write_ty */
static void case_test_status_write_test_output_test_status_write(void){
	printf("  [output 7] g_status_write dispatch / flags / failure         ... ");
	output_reset();
	setup_single_row("OK");
	TEST_CHECK_EQ(g_status_write(g_status_str), 0, "X11 dispatch succeeds");
	TEST_CHECK_EQ(test_x11_change_count, 1, "X11 sink used");
	TEST_CHECK_EQ(test_x11_change_len, 2, "composed length published");
	TEST_CHECK_STR(test_x11_change_data, "OK", "composed text published");
	TEST_CHECK_EQ(g_status_str_len, 2, "published length cached");
	TEST_CHECK_EQ(g_status_changed, 0, "change count cleared");
	TEST_CHECK_EQ(g_status_changed_len, 0, "length-change count cleared");

	output_reset();
	g_write_dst = G_WRITE_STDOUT;
	setup_single_row("OUT");
	TEST_CHECK_EQ(g_status_write(g_status_str), 0, "stdout dispatch succeeds");
	TEST_CHECK_STR(test_output_captured, "OUT\n", "stdout sink used");
	TEST_CHECK_EQ(test_x11_change_count, 0, "X11 sink skipped on stdout");
	TEST_CHECK_EQ(g_status_changed, 0, "change count cleared on stdout");

	output_reset();
	g_write_dst = (g_write_ty)99;
	setup_single_row("???");
	TEST_CHECK_EQ(g_status_write(g_status_str), 0, "unknown destination is ignored");
	TEST_CHECK_EQ(test_output_captured_len, 0, "unknown sink writes nothing");
	TEST_CHECK_EQ(g_status_changed, 0, "flags cleared even for unknown sink");

	output_reset();
	g_write_dst = G_WRITE_STDOUT;
	setup_single_row("FAIL");
	test_output_short_write = 1;
	TEST_CHECK_EQ(g_status_write(g_status_str), -1, "sink failure propagates");
	TEST_CHECK(g_status_changed != 0, "change count preserved on failure");
	TEST_CHECK(g_status_changed_len != 0, "length-change count preserved on failure");

	output_reset();
	g_write_dst = G_WRITE_STDOUT;
	setup_single_row("GONE");
	test_output_write_errno = EPIPE;
	TEST_CHECK_EQ(g_status_write(g_status_str), 1, "EPIPE reports a dead consumer");
	TEST_CHECK_EQ(test_output_captured_len, 0, "no bytes captured on EPIPE");
}
