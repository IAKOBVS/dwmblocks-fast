/* Spec contracts: spec_LEN spec_MAX spec_MIN spec_S_LEN spec_S_LITERAL spec_U_units spec_io_fileno spec_likely spec_u_atou10 spec_u_atoull10 spec_u_humanize spec_u_isdigit spec_u_mempcpy spec_u_stpcpy spec_u_stpcpy_len spec_u_strstr_len spec_u_strtou10 spec_u_strtoull10 spec_u_ulltoa_p spec_u_utoa_le2_p spec_u_utoa_le3_p spec_u_utoa_p spec_u_write_humanized spec_unlikely */
static void case_test_strstr_len_test_utils_test_strstr_len(void){
	printf("  [utils 6] u_strstr_len respects explicit lengths        ... ");
	const char *hs = "prefix-needle-suffix";

	TEST_CHECK_STR(u_strstr_len(hs, strlen(hs), "needle", 6),
	               "needle-suffix", "needle found inside bounded haystack");
	TEST_CHECK(u_strstr_len(hs, 6, "needle", 6) == NULL,
	           "needle outside bounded haystack not found");
	TEST_CHECK(u_strstr_len(hs, strlen(hs), "absent", 6) == NULL,
	           "missing needle returns NULL");
	TEST_CHECK(u_strstr_len(hs, strlen(hs), "prefix", 6) == hs,
	           "needle at start");
}
