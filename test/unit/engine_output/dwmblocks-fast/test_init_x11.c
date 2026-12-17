/* Spec contracts: spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN spec_G_STATUSLEN spec_g_XStoreNameLen spec_g_dpy spec_g_init_x11 spec_g_screen spec_g_status_changed spec_g_status_changed_len spec_g_status_get spec_g_status_idx spec_g_status_start_idx spec_g_status_str spec_g_status_str_len spec_g_status_write spec_g_status_write_stdout spec_g_status_write_x11 spec_g_statusblocks spec_g_win_root spec_g_write_dst spec_g_write_ty */
static void case_test_init_x11_test_output_test_init_x11(void){
	printf("  [output 4] g_init_x11 caches display and handles failure     ... ");
	x11_reset();
	g_dpy = NULL;
	g_screen = 0;
	g_win_root = 0;
	TEST_CHECK_EQ(g_init_x11(), 0, "display opens");
	TEST_CHECK_EQ(test_x11_open_count, 1, "exactly one XOpenDisplay call");
	TEST_CHECK(g_dpy == test_x11_fake_display, "display pointer cached");
	TEST_CHECK_EQ(g_screen, test_x11_screen, "default screen cached");
	TEST_CHECK_EQ(g_win_root, test_x11_fake_root, "root window cached");

	x11_reset();
	test_x11_open_fail = 1;
	g_dpy = NULL;
	TEST_CHECK_EQ(g_init_x11(), -1, "failed XOpenDisplay returns -1 via DIE");
	TEST_CHECK(g_dpy == NULL, "no display cached on failure");
}
