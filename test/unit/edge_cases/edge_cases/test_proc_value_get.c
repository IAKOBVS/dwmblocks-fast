/* Spec contracts: spec_DIE */
static int case_test_proc_value_get_test_edge_cases_test_proc_value_get(void){
	printf("  [edge 9] b_proc_value_getull finds late keys           ... ");
	int ok = 1;

	/* Audit repro: filler forces one memchr jump, and the tail
	 * (< 2 * key_len bytes) made the old bookkeeping underflow and
	 * miss the key entirely. */
	const char *buf1 = "xx xx xx xx xx xx MemAvailable: 12345\n";
	const unsigned long long v1 = b_proc_value_getull(buf1, (unsigned int)strlen(buf1), S_LITERAL("MemAvailable"), ':', ' ');
	CHECK(v1 == 12345ULL, "expected 12345 parsed from a key late in the buffer");
	ok = ok && v1 == 12345ULL;

	/* meminfo-shaped input where the wanted key is not the first one. */
	const char *buf2 =
		"MemTotal:       16315212 kB\n"
		"MemFree:          821344 kB\n"
		"MemAvailable:    5671234 kB\n";
	const unsigned long long v2 = b_proc_value_getull(buf2, (unsigned int)strlen(buf2), S_LITERAL("MemAvailable"), ':', ' ');
	CHECK(v2 == 5671234ULL, "expected 5671234 parsed from meminfo");
	ok = ok && v2 == 5671234ULL;

	/* Missing key must return the error sentinel. */
	const char *buf3 = "a a a a a a a a a\n";
	const unsigned long long v3 = b_proc_value_getull(buf3, (unsigned int)strlen(buf3), S_LITERAL("Nope"), ' ', ' ');
	CHECK(v3 == (unsigned long long)-1, "missing key must yield -1 sentinel");
	ok = ok && v3 == (unsigned long long)-1;

	if (ok)
		printf("PASS\n");
	else
		printf("FAIL\n");
	return 0;
}
