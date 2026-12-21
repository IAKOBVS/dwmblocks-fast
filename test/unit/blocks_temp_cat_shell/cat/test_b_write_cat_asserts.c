/* Spec contracts: spec_b_write_cat */
static void case_test_b_write_cat_asserts_test_blocks_temp_cat_shell_test_b_write_cat_asserts(void){
	printf("  [tcs 4] b_write_cat B_ASSERT preconditions               ... ");
	char dst[32];
	unsigned short interval = 1;

	tcs_reset();
	TEST_EXPECT_ABORT("b_write_cat(NULL dst) aborts",
	                  (void)b_write_cat(NULL, sizeof(dst), "/tmp/cat", &interval));

	tcs_reset();
	TEST_EXPECT_ABORT("b_write_cat(NULL filename) aborts",
	                  (void)b_write_cat(dst, sizeof(dst), NULL, &interval));
}
