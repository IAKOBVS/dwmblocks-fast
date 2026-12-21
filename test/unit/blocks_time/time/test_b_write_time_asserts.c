/* Spec contracts: spec_b_write_time */
static void case_test_b_write_time_asserts_test_blocks_time_test_b_write_time_asserts(void){
	printf("  [timeblk 4] b_write_time B_ASSERT preconditions           ... ");
	char dst[32];
	unsigned short interval = 1;

	time_reset();
	TEST_EXPECT_ABORT("b_write_time(NULL dst) aborts",
	                  (void)b_write_time(NULL, sizeof(dst), NULL, &interval));

	time_reset();
	TEST_EXPECT_ABORT("b_write_time(NULL interval) aborts",
	                  (void)b_write_time(dst, sizeof(dst), NULL, NULL));
}
