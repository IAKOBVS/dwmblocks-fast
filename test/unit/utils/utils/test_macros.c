/* Spec contracts: spec_LEN spec_MAX spec_MIN spec_S_LEN spec_S_LITERAL spec_U_units spec_io_fileno spec_likely spec_u_atou10 spec_u_atoull10 spec_u_humanize spec_u_isdigit spec_u_mempcpy spec_u_stpcpy spec_u_stpcpy_len spec_u_strstr_len spec_u_strtou10 spec_u_strtoull10 spec_u_ulltoa_p spec_u_utoa_le2_p spec_u_utoa_le3_p spec_u_utoa_p spec_u_write_humanized spec_unlikely */
static void case_test_macros_test_utils_test_macros(void){
	printf("  [utils 8] LEN / S_LEN / MIN / MAX macros                 ... ");
	int a[] = { 1, 2, 3, 4 };
	TEST_CHECK_EQ(LEN(a), 4, "LEN");
	TEST_CHECK_EQ(S_LEN("hello"), 5, "S_LEN");
	TEST_CHECK_EQ(MIN(3, 7), 3, "MIN");
	TEST_CHECK_EQ(MAX(3, 7), 7, "MAX");
	struct { const char *text; size_t len; } literal = { S_LITERAL("literal") };
	TEST_CHECK_STR(literal.text, "literal", "S_LITERAL text");
	TEST_CHECK_EQ(literal.len, 7, "S_LITERAL length");
	TEST_CHECK_EQ(U_KIB, 1024ULL, "U_KIB value");
	TEST_CHECK(likely(1) && !likely(0), "likely preserves truth");
	TEST_CHECK(unlikely(1) && !unlikely(0), "unlikely preserves truth");
	TEST_CHECK_EQ(io_fileno(stdin), fileno(stdin), "io_fileno forwards fileno");
}
