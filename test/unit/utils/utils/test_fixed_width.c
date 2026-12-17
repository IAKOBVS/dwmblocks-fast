/* Spec contracts: spec_LEN spec_MAX spec_MIN spec_S_LEN spec_S_LITERAL spec_U_units spec_io_fileno spec_likely spec_u_atou10 spec_u_atoull10 spec_u_humanize spec_u_isdigit spec_u_mempcpy spec_u_stpcpy spec_u_stpcpy_len spec_u_strstr_len spec_u_strtou10 spec_u_strtoull10 spec_u_ulltoa_p spec_u_utoa_le2_p spec_u_utoa_le3_p spec_u_utoa_p spec_u_write_humanized spec_unlikely */
static void case_test_fixed_width_test_utils_test_fixed_width(void){
	printf("  [utils 2] u_utoa_le2_p / u_utoa_le3_p widths            ... ");
	char buf[8];
	char *end;

	end = u_utoa_le2_p(0, buf);
	TEST_CHECK_STR(buf, "0", "le2(0)");
	TEST_CHECK_EQ(end - buf, 1, "le2(0) width");
	u_utoa_le2_p(9, buf);
	TEST_CHECK_STR(buf, "9", "le2(9)");
	end = u_utoa_le2_p(99, buf);
	TEST_CHECK_STR(buf, "99", "le2(99)");
	TEST_CHECK_EQ(end - buf, 2, "le2(99) width");

	end = u_utoa_le3_p(10, buf);
	TEST_CHECK_STR(buf, "10", "le3(10)");
	TEST_CHECK_EQ(end - buf, 2, "le3(10) width");
	end = u_utoa_le3_p(100, buf);
	TEST_CHECK_STR(buf, "100", "le3(100)");
	TEST_CHECK_EQ(end - buf, 3, "le3(100) width");
	end = u_utoa_le3_p(999, buf);
	TEST_CHECK_STR(buf, "999", "le3(999)");
	TEST_CHECK_EQ(end - buf, 3, "le3(999) width");
	/* Values above 999 are outside the contract; callers must use
	 * u_utoa_p (assert catches violations in debug builds). */
}
