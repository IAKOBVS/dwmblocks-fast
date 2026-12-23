/* Spec contracts: spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN spec_G_STATUSLEN spec_g_XStoreNameLen spec_g_dpy spec_g_init_x11 spec_g_screen spec_g_status_changed spec_g_status_changed_len spec_g_status_get spec_g_status_idx spec_g_status_start_idx spec_g_status_str spec_g_status_str_len spec_g_status_write spec_g_status_write_stdout spec_g_status_write_x11 spec_g_statusblocks spec_g_win_root spec_g_write_dst spec_g_write_ty */
static void case_test_status_write_stdout_test_output_test_status_write_stdout(void){
	printf("  [output 6] g_status_write_stdout newline / empty / short     ... ");
	output_reset();
	char mutable_status[16] = "hi";
	TEST_CHECK_EQ(g_status_write_stdout(mutable_status, 2), 0, "full stdout write succeeds");
	TEST_CHECK_STR(test_output_captured, "hi\n", "exact newline-terminated bytes");
	TEST_CHECK_EQ(test_output_captured_len, 3, "three bytes written");

	output_reset();
	char ignored_status[16] = "anything";
	TEST_CHECK_EQ(g_status_write_stdout(ignored_status, 0), 0, "empty status succeeds");
	TEST_CHECK_STR(test_output_captured, "\n", "empty status writes only newline");

	output_reset();
	char fail_status[16] = "abc";
	test_output_short_write = 1;
	TEST_CHECK_EQ(g_status_write_stdout(fail_status, 3), -1, "short write returns -1 via DIE");
	TEST_CHECK_EQ(test_output_captured_len, 0, "short write records no bytes");

	/* DIE prints errno only when it is set; the short write above leaves
	 * errno at 0, so set one to cover that arm of the same path. */
	output_reset();
	char errno_status[16] = "abc";
	test_output_short_write = 1;
	errno = EIO;
	TEST_CHECK_EQ(g_status_write_stdout(errno_status, 3), -1,
	              "short write with errno returns -1 via DIE");
	TEST_CHECK_EQ(test_output_captured_len, 0, "errno short write records no bytes");
}
/* Spec contracts: spec_G_STATUSLEN spec_g_status_write_stdout */
static void case_test_status_write_stdout_max_test_output_test_status_write_stdout_max(void){
	printf("  [output 7] g_status_write_stdout maximum-length line       ... ");
	output_reset();
	char status[G_STATUSLEN];
	for (unsigned int i = 0; i < G_STATUSLEN - 1; ++i)
		status[i] = (char)('a' + (int)(i % 26));
	TEST_CHECK_EQ(g_status_write_stdout(status, G_STATUSLEN - 1), 0,
	              "maximum-length stdout write succeeds");
	TEST_CHECK_EQ(test_output_captured_len, G_STATUSLEN, "every byte plus newline written");
	TEST_CHECK_EQ((unsigned char)test_output_captured[G_STATUSLEN - 1], '\n',
	              "newline lands on the final buffer byte");
	TEST_CHECK_EQ((unsigned char)test_output_captured[0], 'a', "first byte unchanged");
	TEST_CHECK_EQ((unsigned char)test_output_captured[G_STATUSLEN - 2],
	              (unsigned char)status[G_STATUSLEN - 2], "last status byte unchanged");
}
