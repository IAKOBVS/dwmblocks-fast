/* Spec contracts: spec_b_read_time spec_b_time_init spec_b_write_date spec_b_write_time spec_g_tm_block */
static void case_test_b_read_time_test_blocks_time_test_b_read_time(void){
	printf("  [timeblk 2] b_read_time caches offset and adjusts clock      ... ");
	time_reset();
	test_time_now_value = 5000;
	test_time_local_tm.tm_gmtoff = 3600;
	test_time_gm_tm.tm_hour = 7;
	struct tm *tm = b_read_time();
	TEST_CHECK(tm == &g_tm, "shared tm returned");
	TEST_CHECK_EQ(tm->tm_hour, 7, "gmtime result copied");
	TEST_CHECK_EQ(utc_off, 3600, "offset cached");
	TEST_CHECK_EQ(test_time_gmtime_arg, 8600, "clock adjusted by offset");
	int localtime_calls = test_time_localtime_calls;

	test_time_local_tm.tm_gmtoff = 9999;
	test_time_now_value = 6000;
	(void)b_read_time();
	TEST_CHECK_EQ(utc_off, 3600, "cached offset is reused");
	TEST_CHECK_EQ(test_time_localtime_calls, localtime_calls,
	              "localtime not called again after caching");
	TEST_CHECK_EQ(test_time_gmtime_arg, 9600, "new sample uses cached offset");

	time_reset();
	test_time_localtime_fail = 1;
	TEST_CHECK(b_read_time() == NULL, "offset failure returns NULL");

	time_reset();
	test_time_local_tm.tm_gmtoff = 3600;
	(void)b_read_time();
	test_time_now_fail = 1;
	TEST_CHECK(b_read_time() == NULL, "clock failure after cache returns NULL");

	time_reset();
	test_time_local_tm.tm_gmtoff = 3600;
	test_time_gmtime_fail = 1;
	TEST_CHECK(b_read_time() == NULL, "gmtime_r failure returns NULL");
}
