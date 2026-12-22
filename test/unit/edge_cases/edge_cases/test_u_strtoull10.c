/* Spec contracts: spec_DIE */
static int case_test_u_strtoull10_test_edge_cases_test_u_strtoull10(void){
	printf("  [edge 7] u_strtoull10 returns full 64-bit value        ... ");
	const char *unused;
	const unsigned long long v = u_strtoull10("262143328850", &unused);
	CHECK(v == 262143328850ULL, "expected full 64-bit parse, no 32-bit truncation");
	CHECK(v > 4294967295ULL, "value must exceed the 32-bit range");
	CHECK(u_strtoull10(" 42", NULL) == 42ULL, "leading whitespace is skipped");
	CHECK(u_strtoull10("+42", NULL) == 42ULL, "leading plus is accepted");
	CHECK(u_strtoull10("-42", NULL) == 0ULL, "negative maps to zero");
	CHECK(u_strtoull10("18446744073709551616", NULL) == (unsigned long long)-1,
	      "overflow saturates at ULLONG_MAX");
	if (v == 262143328850ULL)
		printf("PASS (v=%llu)\n", v);
	else
		printf("FAIL (v=%llu)\n", v);
	return 0;
}
