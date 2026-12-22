/* Spec contracts: spec_g_status_write_stdout */
static void case_test_main_epipe_test_main_test_main_epipe(void){
	printf("  [main 4] stdout write failures                            ... ");
	main_reset();
	{
		char buf[8] = "x";
		test_main_write_ret = -1;
		test_main_write_errno = EPIPE;
		TEST_CHECK_EQ(g_status_write_stdout(buf, 1), 1, "EPIPE reports a dead consumer");
		TEST_CHECK_EQ(errno, EPIPE, "EPIPE errno preserved");
	}

	main_reset();
	{
		char buf[8] = "x";
		test_main_write_ret = -1;
		test_main_write_errno = EIO;
		TEST_CHECK_EQ(g_status_write_stdout(buf, 1), -1, "other write errors are fatal");
	}

	main_reset();
	{
		char buf[8] = "x";
		test_main_write_ret = 1;
		TEST_CHECK_EQ(g_status_write_stdout(buf, 1), -1, "short write is fatal");
	}
}
