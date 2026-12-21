/* Spec contracts: spec_u_utoa_le3_p */
static void case_test_asserts_test_utils_test_asserts(void){
	printf("  [utils 9] u_utoa_le3_p rejects values above 999        ... ");
	char buf[8];
	TEST_EXPECT_ABORT("u_utoa_le3_p(1000) aborts",
	                  (void)u_utoa_le3_p(1000, buf));
	TEST_EXPECT_ABORT("u_utoa_le3_p(UINT_MAX) aborts",
	                  (void)u_utoa_le3_p((unsigned int)-1, buf));
}
