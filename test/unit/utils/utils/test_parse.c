/* Spec contracts: spec_LEN spec_MAX spec_MIN spec_S_LEN spec_S_LITERAL spec_U_units spec_io_fileno spec_likely spec_u_atou10 spec_u_atoull10 spec_u_humanize spec_u_isdigit spec_u_mempcpy spec_u_stpcpy spec_u_stpcpy_len spec_u_strstr_len spec_u_strtou10 spec_u_strtoull10 spec_u_strtoull10_len spec_u_ulltoa_p spec_u_utoa_le2_p spec_u_utoa_le3_p spec_u_utoa_p spec_u_write_humanized spec_unlikely */
static void case_test_parse_test_utils_test_parse(void){
	printf("  [utils 4] decimal parsers and end pointers              ... ");
	const char *end;

	TEST_CHECK_EQ(u_strtoull10("12345x", &end), 12345, "strtoull decimal run");
	TEST_CHECK_STR(end, "x", "strtoull end pointer");
	TEST_CHECK_EQ(u_strtoull10("", &end), 0, "empty string parses zero");
	TEST_CHECK_STR(end, "", "empty string end pointer stays at start");
	TEST_CHECK_EQ(u_strtoull10("00042", &end), 42, "leading zeros");
	TEST_CHECK_EQ(u_strtoull10(" \t\r42", &end), 42,
	              "every ASCII whitespace class is skipped");
	TEST_CHECK_STR(end, "", "whitespace-prefixed end pointer after digits");
	TEST_CHECK_EQ(u_strtoull10(" +7", &end), 7, "whitespace before a sign");
	TEST_CHECK_STR(end, "", "signed end pointer");
	TEST_CHECK(u_strtoull10("18446744073709551615", &end) == ULLONG_MAX,
	           "full 64-bit parse");
	TEST_CHECK_EQ(u_strtoull10_len("12345", "12345" + 2, &end), 12,
	              "length-bounded parse stops at the bound");
	TEST_CHECK_STR(end, "345", "bounded end pointer");
	TEST_CHECK_EQ(u_strtoull10_len("12345", "12345", &end), 0,
	              "empty bound parses zero");
	TEST_CHECK_EQ(u_strtoull10_len("12345", "12345" + 5, NULL), 12345,
	              "NULL end pointer accepted");
	TEST_CHECK(u_strtoull10_len("18446744073709551616",
	                            "18446744073709551616" + 20, &end) ==
	                   ULLONG_MAX,
	           "length-bounded parse saturates at ULLONG_MAX");
	TEST_CHECK_STR(end, "", "saturating bounded parse consumes all digits");
	TEST_CHECK(u_strtoull10_len("99999999999999999999",
	                            "99999999999999999999" + 20, NULL) ==
	                   ULLONG_MAX,
	           "saturation holds for any overflowing 20-digit slice");

	TEST_CHECK_EQ(u_strtou10("4294967295", &end), 4294967295ULL, "UINT_MAX parse");
	TEST_CHECK_STR(end, "", "u_strtou10 consumes all digits");
	TEST_CHECK_EQ(u_atoull10("77 trailing"), 77, "atoull leading digits");
	TEST_CHECK_EQ(u_atoull10("nope"), 0, "non-digit prefix yields zero");
	TEST_CHECK_EQ(u_atou10("4294967295x"), 4294967295ULL, "atou10 UINT_MAX");
}
