/* Spec contracts: spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN spec_G_STATUSLEN spec_g_XStoreNameLen spec_g_dpy spec_g_init_x11 spec_g_screen spec_g_status_changed spec_g_status_changed_len spec_g_status_get spec_g_status_idx spec_g_status_start_idx spec_g_status_str spec_g_status_str_len spec_g_status_write spec_g_status_write_stdout spec_g_status_write_x11 spec_g_statusblocks spec_g_win_root spec_g_write_dst spec_g_write_ty */
static void case_test_xstore_name_len_test_output_test_xstore_name_len(void){
	printf("  [output 3] g_XStoreNameLen length/failure/UTF-8 boundaries    ... ");
	x11_reset();
	TEST_CHECK_EQ(g_XStoreNameLen(test_x11_fake_display, test_x11_fake_root,
	                              "abcdef", 3), 1, "store succeeds");
	TEST_CHECK_EQ(test_x11_change_count, 1, "one XChangeProperty call");
	TEST_CHECK_EQ(test_x11_change_len, 3, "explicit byte length used");
	TEST_CHECK_STR(test_x11_change_data, "abc", "only len bytes written");
	TEST_CHECK_EQ(test_x11_change_prop, XA_WM_NAME, "WM_NAME property");
	TEST_CHECK_EQ(test_x11_change_type, XA_STRING, "XA_STRING type");
	TEST_CHECK_EQ(test_x11_change_format, 8, "8-bit format");
	TEST_CHECK_EQ(test_x11_change_mode, PropModeReplace, "replace mode");

	x11_reset();
	test_x11_change_fail = 1;
	TEST_CHECK_EQ(g_XStoreNameLen(test_x11_fake_display, test_x11_fake_root,
	                              "x", 1), 0, "X failure returned to caller");

	x11_reset();
	TEST_CHECK_EQ(g_XStoreNameLen(test_x11_fake_display, test_x11_fake_root,
	                              "ignored", 0), 1, "zero-length store succeeds");
	TEST_CHECK_EQ(test_x11_change_len, 0, "zero-length property written");

	x11_reset();
	const char *utf8 = "📅x";
	TEST_CHECK_EQ(g_XStoreNameLen(test_x11_fake_display, test_x11_fake_root,
	                              utf8, (int)strlen(utf8)), 1, "UTF-8 store succeeds");
	TEST_CHECK_STR(test_x11_change_data, utf8, "UTF-8 bytes preserved");
}
