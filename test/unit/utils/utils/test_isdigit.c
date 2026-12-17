/* Spec contracts: spec_LEN spec_MAX spec_MIN spec_S_LEN spec_S_LITERAL spec_U_units spec_io_fileno spec_likely spec_u_atou10 spec_u_atoull10 spec_u_humanize spec_u_isdigit spec_u_mempcpy spec_u_stpcpy spec_u_stpcpy_len spec_u_strstr_len spec_u_strtou10 spec_u_strtoull10 spec_u_ulltoa_p spec_u_utoa_le2_p spec_u_utoa_le3_p spec_u_utoa_p spec_u_write_humanized spec_unlikely */
static void case_test_isdigit_test_utils_test_isdigit(void){
	printf("  [utils 3] u_isdigit accepts only ASCII 0-9              ... ");
	for (int c = '0'; c <= '9'; ++c)
		TEST_CHECK(u_isdigit(c), "digit accepted");
	TEST_CHECK(!u_isdigit('/'), "slash rejected");
	TEST_CHECK(!u_isdigit(':'), "colon rejected");
	TEST_CHECK(!u_isdigit(-1), "negative int rejected");
	TEST_CHECK(!u_isdigit(256), "unsigned char boundary rejected");
}
