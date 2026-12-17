/* Spec contracts: spec_b_read_time spec_b_time_init spec_b_write_date spec_b_write_time spec_g_tm_block */
static void case_test_b_time_init_test_blocks_time_test_b_time_init(void){
	printf("  [timeblk 1] b_time_init offset / failure / negative offset    ... ");
	time_reset();
	test_time_local_tm.tm_gmtoff = 7200;
	TEST_CHECK_EQ(b_time_init(), 7200, "east offset returned");
	TEST_CHECK_EQ(test_time_now_calls, 1, "clock sampled once");
	TEST_CHECK_EQ(test_time_localtime_calls, 1, "localtime called once");

	time_reset();
	test_time_now_fail = 1;
	TEST_CHECK_EQ(b_time_init(), -1, "time failure returns -1");

	time_reset();
	test_time_localtime_fail = 1;
	TEST_CHECK_EQ(b_time_init(), -1, "localtime failure returns -1");

	time_reset();
	test_time_local_tm.tm_gmtoff = -3600;
	TEST_CHECK_EQ(b_time_init(), -3600, "west offset returned");
}
