/* Spec contracts: spec_b_read_time spec_b_time_init spec_b_write_date spec_b_write_time spec_g_tm_block */
static void case_test_b_write_time_test_blocks_time_test_b_write_time(void){
	printf("  [timeblk 3] b_write_time 12h boundaries / interval           ... ");
	char dst[32];
	unsigned short interval;

	time_reset();
	test_time_local_tm.tm_gmtoff = 0;
	test_time_gm_tm.tm_hour = 0;
	test_time_gm_tm.tm_min = 5;
	test_time_gm_tm.tm_sec = 10;
	char *end = b_write_time(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "12:05 AM", "midnight renders 12 AM");
	TEST_CHECK(end == dst + strlen(dst), "end pointer after time text");
	TEST_CHECK_EQ(interval, 50, "next-minute interval");

	time_reset();
	test_time_gm_tm.tm_hour = 12;
	test_time_gm_tm.tm_min = 0;
	test_time_gm_tm.tm_sec = 0;
	(void)b_write_time(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "12:00 PM", "noon renders 12 PM");
	TEST_CHECK_EQ(interval, 60, "second zero yields 60-second interval");

	time_reset();
	test_time_gm_tm.tm_hour = 13;
	test_time_gm_tm.tm_min = 59;
	test_time_gm_tm.tm_sec = 59;
	(void)b_write_time(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "1:59 PM", "afternoon renders 1 PM");
	TEST_CHECK_EQ(interval, 1, "last second of minute");

	time_reset();
	test_time_gm_tm.tm_hour = 7;
	test_time_gm_tm.tm_min = 5;
	test_time_gm_tm.tm_sec = 30;
	(void)b_write_time(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "7:05 AM", "morning keeps the hour unchanged");
	TEST_CHECK_EQ(interval, 30, "half-minute interval");

	time_reset();
	test_time_gmtime_fail = 1;
	TEST_CHECK(b_write_time(dst, sizeof(dst), NULL, &interval) == NULL,
	           "reader failure returns NULL via DIE");

	time_reset();
	test_time_gmtime_fail = 1;
	errno = EIO;
	TEST_CHECK(b_write_time(dst, sizeof(dst), NULL, &interval) == NULL,
	           "reader failure with errno returns NULL via DIE");
}
