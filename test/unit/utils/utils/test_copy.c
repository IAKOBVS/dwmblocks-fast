/* Spec contracts: spec_LEN spec_MAX spec_MIN spec_S_LEN spec_S_LITERAL spec_U_units spec_io_fileno spec_likely spec_u_atou10 spec_u_atoull10 spec_u_humanize spec_u_isdigit spec_u_mempcpy spec_u_stpcpy spec_u_stpcpy_len spec_u_strstr_len spec_u_strtou10 spec_u_strtoull10 spec_u_ulltoa_p spec_u_utoa_le2_p spec_u_utoa_le3_p spec_u_utoa_p spec_u_write_humanized spec_unlikely */
static void case_test_copy_test_utils_test_copy(void){
	printf("  [utils 5] copy helpers return the correct end pointer   ... ");
	char dst[16];
	char *end;

	end = u_stpcpy_len(dst, "abcdef", 3);
	TEST_CHECK_STR(dst, "abc", "stpcpy_len copied exactly n bytes");
	TEST_CHECK_EQ(*end, '\0', "stpcpy_len terminates");
	end = u_stpcpy_len(dst, "ignored", 0);
	TEST_CHECK_EQ(end, dst, "n==0 returns dst");
	TEST_CHECK_EQ(*dst, '\0', "n==0 terminates");

	end = u_mempcpy(dst, "xy\0z", 4);
	TEST_CHECK_EQ(end - dst, 4, "mempcpy return offset");
	TEST_CHECK_EQ(dst[2], '\0', "mempcpy copies embedded NUL");
	TEST_CHECK_EQ(dst[3], 'z', "mempcpy copies bytes after NUL");

	end = u_stpcpy(dst, "");
	TEST_CHECK_EQ(end, dst, "empty stpcpy returns dst");
	end = u_stpcpy(dst, "longer-string");
	TEST_CHECK_STR(dst, "longer-string", "stpcpy content");
	TEST_CHECK_EQ(*end, '\0', "stpcpy terminator");
}
