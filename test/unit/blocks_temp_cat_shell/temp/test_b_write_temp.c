/* Spec contracts: spec_B_TEMP_PLACEHOLDER spec_b_temp_format spec_b_write_cat spec_b_write_shell spec_b_write_temp spec_b_write_temp_internal spec_b_write_temp_placeholder spec_b_write_tempfd spec_b_write_tempfd_internal spec_io_fileno */
static void case_test_b_write_temp_test_blocks_temp_cat_shell_test_b_write_temp(void){
	printf("  [tcs 1] b_write_temp format / placeholder / failures         ... ");
	char dst[16];
	unsigned short interval = 4;

	tcs_reset();
	char *end = b_write_temp(dst, sizeof(dst), "/sys/temp", &interval);
	TEST_CHECK_STR(dst, "45", "millidegrees formatted");
	TEST_CHECK(end == dst + 2, "temp end pointer");

	tcs_reset();
	test_tcs_open_fail = 1;
	(void)b_write_temp(dst, sizeof(dst), "/sys/temp", &interval);
	TEST_CHECK_STR(dst, "?", "open failure placeholder");

	tcs_reset();
	test_tcs_read_fail = 1;
	(void)b_write_temp(dst, sizeof(dst), "/sys/temp", &interval);
	TEST_CHECK_STR(dst, "?", "read failure placeholder");

	tcs_reset();
	test_tcs_close_fail = 1;
	(void)b_write_temp(dst, sizeof(dst), "/sys/temp", &interval);
	TEST_CHECK_STR(dst, "?", "close failure placeholder");

	tcs_reset();
	test_tcs_file_text = "1\n";
	(void)b_write_temp(dst, sizeof(dst), "/sys/temp", &interval);
	TEST_CHECK_STR(dst, "?", "short read placeholder");

	tcs_reset();
	test_tcs_file_text = "4500";
	end = b_write_temp(dst, sizeof(dst), "/sys/temp", &interval);
	TEST_CHECK_STR(dst, "4", "missing newline keeps last millidegree digit");
	TEST_CHECK(end == dst + 1, "no-newline end pointer");

	tcs_reset();
	test_tcs_file_text = "000\n";
	end = b_write_temp(dst, sizeof(dst), "/sys/temp", &interval);
	TEST_CHECK_STR(dst, "", "zero millidegrees yields empty digits");
	TEST_CHECK(end == dst, "zero end pointer");

	tcs_reset();
	test_tcs_file_text = "45\n";
	memset(dst, 0, sizeof(dst));
	end = b_write_tempfd(dst, sizeof(dst), 20, &interval);
	TEST_CHECK_STR(dst, "?", "three-byte newline read placeholder");
	TEST_CHECK(end == dst + 1, "short-read end pointer stays in the row");

	tcs_reset();
	memset(dst, 0, sizeof(dst));
	end = b_write_tempfd(dst, sizeof(dst), 20, &interval);
	TEST_CHECK_STR(dst, "45", "cached fd formatted");
	TEST_CHECK(end == dst + 2, "fd end pointer");
}
