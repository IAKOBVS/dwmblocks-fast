/* Spec contracts: spec_LEN spec_MAX spec_MIN spec_S_LEN spec_S_LITERAL spec_U_units spec_io_fileno spec_likely spec_u_atou10 spec_u_atoull10 spec_u_humanize spec_u_isdigit spec_u_mempcpy spec_u_stpcpy spec_u_stpcpy_len spec_u_strstr_len spec_u_strtou10 spec_u_strtoull10 spec_u_ulltoa_p spec_u_utoa_le2_p spec_u_utoa_le3_p spec_u_utoa_p spec_u_write_humanized spec_unlikely */
static void case_test_ulltoa_test_utils_test_ulltoa(void){
	printf("  [utils 1] u_ulltoa_p / u_utoa_p boundaries           ... ");
	char buf[32];
	char *end;

	end = u_ulltoa_p(0, buf);
	TEST_CHECK_STR(buf, "0", "ulltoa(0)");
	TEST_CHECK_EQ(*end, '\0', "u_ulltoa_p returns pointer at NUL");

	end = u_utoa_p(UINT_MAX, buf);
	TEST_CHECK_STR(buf, "4294967295", "utoa(UINT_MAX)");
	TEST_CHECK_EQ(end - buf, 10, "utoa end pointer offset");

	end = u_ulltoa_p(ULLONG_MAX, buf);
	TEST_CHECK_STR(buf, "18446744073709551615", "ulltoa(ULLONG_MAX)");
	TEST_CHECK_EQ(end - buf, 20, "maximum 20 digits");
	TEST_CHECK_EQ(*end, '\0', "ulltoa terminator");
}
