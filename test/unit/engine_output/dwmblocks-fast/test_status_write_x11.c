/* Spec contracts: spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN spec_G_STATUSLEN spec_g_XStoreNameLen spec_g_dpy spec_g_init_x11 spec_g_screen spec_g_status_changed spec_g_status_changed_len spec_g_status_get spec_g_status_idx spec_g_status_start_idx spec_g_status_str spec_g_status_str_len spec_g_status_write spec_g_status_write_stdout spec_g_status_write_x11 spec_g_statusblocks spec_g_win_root spec_g_write_dst spec_g_write_ty */
static void case_test_status_write_x11_test_output_test_status_write_x11(void){
	printf("  [output 5] g_status_write_x11 stores and flushes             ... ");
	x11_reset();
	g_dpy = test_x11_fake_display;
	g_win_root = test_x11_fake_root;
	g_status_write_x11("status", 6);
	TEST_CHECK_EQ(test_x11_change_count, 1, "WM_NAME written once");
	TEST_CHECK_EQ(test_x11_flush_count, 1, "display flushed once");
	TEST_CHECK_STR(test_x11_change_data, "status", "status bytes written");

	x11_reset();
	test_x11_change_fail = 1;
	g_status_write_x11("", 0);
	TEST_CHECK_EQ(test_x11_change_len, 0, "empty status writes zero bytes");
	TEST_CHECK_EQ(test_x11_flush_count, 1, "flush still runs after store error");
}
