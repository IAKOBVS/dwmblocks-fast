/* Spec contracts: spec_LEN spec_MAX spec_MIN spec_S_LEN spec_S_LITERAL spec_U_units spec_io_fileno spec_likely spec_u_atou10 spec_u_atoull10 spec_u_humanize spec_u_isdigit spec_u_mempcpy spec_u_stpcpy spec_u_stpcpy_len spec_u_strstr_len spec_u_strtou10 spec_u_strtoull10 spec_u_ulltoa_p spec_u_utoa_le2_p spec_u_utoa_le3_p spec_u_utoa_p spec_u_write_humanized spec_unlikely */
static void case_test_humanize_test_utils_test_humanize(void){
	printf("  [utils 7] humanized boundaries 1024^n                   ... ");
	struct { unsigned long long in; const char *out; } cases[] = {
		{ 0ULL, "0" }, { 1023ULL, "1023" }, { 1024ULL, "1K" },
		{ U_MIB - 1, "1023K" }, { U_MIB, "1M" },
		{ U_GIB, "1G" }, { U_TIB, "1T" }, { U_PIB, "1P" },
		{ U_EIB, "1E" },
	};
	char buf[32];
	unsigned long long size;
	char *end;

	for (size_t i = 0; i < LEN(cases); ++i) {
		size = cases[i].in;
		TEST_CHECK((size < U_KIB && u_humanize(&size) == '\0') ||
		           (size >= U_KIB && u_humanize(&size) != '\0'),
		           "u_humanize unit selection");
		end = u_write_humanized(buf, cases[i].in);
		TEST_CHECK_STR(buf, cases[i].out, "u_write_humanized value");
		TEST_CHECK_EQ(*end, '\0', "u_write_humanized terminator");
	}
	size = 512;
	TEST_CHECK_EQ(u_humanize(&size), '\0', "below KiB has no unit");
	TEST_CHECK_EQ(size, 512ULL, "below KiB leaves size unchanged");
	size = ULLONG_MAX;
	TEST_CHECK_EQ(u_humanize(&size), 'E', "ULLONG_MAX selects exa");
	TEST_CHECK_EQ(size, ULLONG_MAX / U_EIB, "ULLONG_MAX scales by EiB");
}
