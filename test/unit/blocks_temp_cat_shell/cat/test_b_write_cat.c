/* Spec contracts: spec_B_TEMP_PLACEHOLDER spec_b_temp_format spec_b_write_cat spec_b_write_shell spec_b_write_temp spec_b_write_temp_internal spec_b_write_temp_placeholder spec_b_write_tempfd spec_b_write_tempfd_internal spec_io_fileno */
static void case_test_b_write_cat_test_blocks_temp_cat_shell_test_b_write_cat(void){
	printf("  [tcs 2] b_write_cat line / zero / truncate / failures        ... ");
	char dst[32];
	unsigned short interval = 6;

	tcs_reset();
	test_tcs_file_text = "hello world\nsecond line\n";
	char *end = b_write_cat(dst, sizeof(dst), "/tmp/cat", &interval);
	TEST_CHECK_STR(dst, "hello world", "first line copied");
	TEST_CHECK(end == dst + 11, "newline replaced by NUL");
	TEST_CHECK_EQ(interval, 6, "interval untouched");

	tcs_reset();
	test_tcs_file_text = "abc";
	(void)b_write_cat(dst, sizeof(dst), "/tmp/cat", &interval);
	TEST_CHECK_STR(dst, "abc", "unterminated file copied");

	tcs_reset();
	int opens = test_tcs_open_calls;
	TEST_CHECK(b_write_cat(dst, 0, "/tmp/cat", &interval) == dst, "zero capacity returns dst");
	TEST_CHECK_EQ(test_tcs_open_calls, opens, "zero capacity opens nothing");

	tcs_reset();
	test_tcs_file_text = "abcdef\n";
	(void)b_write_cat(dst, 4, "/tmp/cat", &interval);
	TEST_CHECK_STR(dst, "abc", "read truncated to capacity minus one");

	tcs_reset();
	test_tcs_open_fail = 1;
	TEST_CHECK(b_write_cat(dst, sizeof(dst), "/tmp/cat", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "open failure degrades to ? via DIE");

	tcs_reset();
	test_tcs_read_fail = 1;
	TEST_CHECK(b_write_cat(dst, sizeof(dst), "/tmp/cat", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "read failure degrades to ? via DIE");

	tcs_reset();
	test_tcs_close_fail = 1;
	TEST_CHECK(b_write_cat(dst, sizeof(dst), "/tmp/cat", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "close failure degrades to ? via DIE");

	tcs_reset();
	test_tcs_open_fail = 1;
	test_tcs_silent_fail = 1;
	TEST_CHECK(b_write_cat(dst, sizeof(dst), "/tmp/cat", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "open failure without errno degrades to ? via DIE");

	tcs_reset();
	test_tcs_read_fail = 1;
	test_tcs_silent_fail = 1;
	TEST_CHECK(b_write_cat(dst, sizeof(dst), "/tmp/cat", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "read failure without errno degrades to ? via DIE");

	tcs_reset();
	test_tcs_close_fail = 1;
	test_tcs_silent_fail = 1;
	TEST_CHECK(b_write_cat(dst, sizeof(dst), "/tmp/cat", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "close failure without errno degrades to ? via DIE");
}
