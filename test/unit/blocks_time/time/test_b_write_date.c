/* Spec contracts: spec_b_read_time spec_b_time_init spec_b_write_date spec_b_write_time spec_g_tm_block */
static void case_test_b_write_date_test_blocks_time_test_b_write_date(void){
	printf("  [timeblk 4] b_write_date oracle / clamp / wide year          ... ");
	char dst[64];
	unsigned short interval;

	time_reset();
	test_time_local_tm.tm_gmtoff = 0;
	test_time_gm_tm.tm_wday = 0;
	test_time_gm_tm.tm_mday = 1;
	test_time_gm_tm.tm_mon = 0;
	test_time_gm_tm.tm_year = 126;
	test_time_gm_tm.tm_hour = 10;
	test_time_gm_tm.tm_min = 30;
	test_time_gm_tm.tm_sec = 15;
	char *end = b_write_date(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "Sun, 1 Jan 2026", "date content");
	TEST_CHECK(end == dst + strlen(dst), "end pointer after date text");
	TEST_CHECK_EQ(interval, 48584, "seconds until midnight");

	time_reset();
	test_time_gm_tm.tm_hour = 0;
	test_time_gm_tm.tm_min = 0;
	test_time_gm_tm.tm_sec = 0;
	(void)b_write_date(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_EQ(interval, (unsigned short)-1, "long wait clamps to USHRT_MAX");

	time_reset();
	test_time_gm_tm.tm_year = 8100;
	(void)b_write_date(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "Sun, 0 Jan 10000", "five-digit year prints fully");

	time_reset();
	test_time_gmtime_fail = 1;
	TEST_CHECK(b_write_date(dst, sizeof(dst), NULL, &interval) == NULL,
	           "reader failure returns NULL via DIE");

	time_reset();
	test_time_gmtime_fail = 1;
	errno = EIO;
	TEST_CHECK(b_write_date(dst, sizeof(dst), NULL, &interval) == NULL,
	           "reader failure with errno returns NULL via DIE");

	static const char *const day_prefix[] = {
		"Sun, ", "Mon, ", "Tue, ", "Wed, ", "Thu, ", "Fri, ", "Sat, ",
	};
	static const char *const mon_part[] = {
		"Jan ", "Feb ", "Mar ", "Apr ", "May ", "Jun ",
		"Jul ", "Aug ", "Sep ", "Oct ", "Nov ", "Dec ",
	};
	for (int mon = 0; mon < 12; ++mon) {
		for (int wday = 0; wday < 7; ++wday) {
			time_reset();
			test_time_gm_tm.tm_mday = 1;
			test_time_gm_tm.tm_mon = mon;
			test_time_gm_tm.tm_wday = wday;
			test_time_gm_tm.tm_year = 126;
			char *row_end = b_write_date(dst, sizeof(dst), NULL, &interval);
			TEST_CHECK(row_end != NULL, "date renderer returns end pointer");
			TEST_CHECK(strncmp(dst, day_prefix[wday], 5) == 0,
			           "weekday index maps in range");
			TEST_CHECK(strstr(dst, mon_part[mon]) != NULL,
			           "month index maps in range");
			TEST_CHECK(row_end == dst + strlen(dst),
			           "end pointer after date text");
		}
	}
}
