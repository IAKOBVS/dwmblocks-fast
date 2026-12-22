/* Spec contracts: spec_B_TEMP_PLACEHOLDER spec_b_temp_format spec_b_write_cat spec_b_write_shell spec_b_write_temp spec_b_write_temp_internal spec_b_write_temp_placeholder spec_b_write_tempfd spec_b_write_tempfd_internal spec_io_fileno */
static void case_test_b_write_shell_test_blocks_temp_cat_shell_test_b_write_shell(void){
	printf("  [tcs 3] b_write_shell output / failures                      ... ");
	char dst[32];
	unsigned short interval = 9;

	tcs_reset();
	char *end = b_write_shell(dst, sizeof(dst), "echo hi", &interval);
	TEST_CHECK_STR(dst, "shell output", "first output line copied");
	TEST_CHECK(end == dst + 12, "newline replaced by NUL");
	TEST_CHECK_STR(test_tcs_last_cmd, "echo hi", "command forwarded");
	TEST_CHECK_EQ(test_tcs_pclose_calls, 1, "pipe closed once");
	TEST_CHECK_EQ(interval, 9, "interval untouched");

	tcs_reset();
	test_tcs_pipe_text = "abc";
	(void)b_write_shell(dst, sizeof(dst), "printf abc", &interval);
	TEST_CHECK_STR(dst, "abc", "unterminated output copied");

	tcs_reset();
	test_tcs_popen_fail = 1;
	TEST_CHECK(b_write_shell(dst, sizeof(dst), "false", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "popen failure degrades to ? via DIE");

	tcs_reset();
	test_tcs_fileno_fail = 1;
	TEST_CHECK(b_write_shell(dst, sizeof(dst), "false", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "fileno failure degrades to ? via DIE");
	TEST_CHECK_EQ(test_tcs_pclose_calls, 1, "fileno failure closes pipe");

	tcs_reset();
	test_tcs_pclose_fail = 1;
	TEST_CHECK(b_write_shell(dst, sizeof(dst), "false", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "pclose failure degrades to ? via DIE");

	tcs_reset();
	test_tcs_read_fail = 1;
	TEST_CHECK(b_write_shell(dst, sizeof(dst), "false", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "read failure degrades to ? via DIE");

	tcs_reset();
	test_tcs_popen_fail = 1;
	test_tcs_silent_fail = 1;
	TEST_CHECK(b_write_shell(dst, sizeof(dst), "false", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "popen failure without errno degrades to ? via DIE");

	tcs_reset();
	test_tcs_fileno_fail = 1;
	test_tcs_silent_fail = 1;
	TEST_CHECK(b_write_shell(dst, sizeof(dst), "false", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "fileno failure without errno degrades to ? via DIE");

	tcs_reset();
	test_tcs_pclose_fail = 1;
	test_tcs_silent_fail = 1;
	TEST_CHECK(b_write_shell(dst, sizeof(dst), "false", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "pclose failure without errno degrades to ? via DIE");

	tcs_reset();
	test_tcs_read_fail = 1;
	test_tcs_silent_fail = 1;
	TEST_CHECK(b_write_shell(dst, sizeof(dst), "false", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "read failure without errno degrades to ? via DIE");
}
