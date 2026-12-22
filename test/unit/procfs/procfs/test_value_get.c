/* Spec contracts: spec_b_proc_exist spec_b_proc_exist_at spec_b_proc_iter_init spec_b_proc_iter_next spec_b_proc_name_match spec_b_proc_pid_path spec_b_proc_read_file spec_b_proc_read_filefd spec_b_proc_value_get spec_b_proc_value_getull spec_value_get */
static void case_test_value_get_test_procfs_test_value_get(void){
	printf("  [procfs 2] value_get / getull key lookup and parse       ... ");
	const char *buf =
		"MemTotal:       16315212 kB\n"
		"MemFree:          821344 kB\n"
		"MemAvailable:    5671234 kB\n";
	const unsigned int len = strlen(buf);

	TEST_CHECK(value_get(buf, len, S_LITERAL("MemTotal"), ':') == buf,
	           "key at start");
	TEST_CHECK(value_get(buf, len, S_LITERAL("MemFree"), ':') != NULL,
	           "key in middle");
	TEST_CHECK(value_get(buf, len, S_LITERAL("MemAvailable"), ':') != NULL,
	           "late key found");
	TEST_CHECK(value_get(buf, len, S_LITERAL("Missing"), ':') == NULL,
	           "missing key returns NULL");
	TEST_CHECK(value_get("OnlyKey:\n", S_LEN("OnlyKey:\n"),
	                     S_LITERAL("OnlyKey"), ':') != NULL,
	           "delimiter at end of line");
	/* b_proc_value_get returns the delimiter/space run before the
	 * value; the first duplicate key wins. */
	const char *dup = "Key: 1\nKey: 2\n";
	char *got = b_proc_value_get(dup, strlen(dup), S_LITERAL("Key"), ':');
	TEST_CHECK(got != NULL && got[0] == ' ' && got[1] == '1',
	           "duplicate key lookup result");

	TEST_CHECK_EQ(b_proc_value_getull(buf, len, S_LITERAL("MemAvailable"),
	                                  ':', ' '), 5671234ULL, "late 64-bit value");
	TEST_CHECK_EQ(b_proc_value_getull(buf, len, S_LITERAL("MemTotal"),
	                                  ':', ' '), 16315212ULL, "leading spacing");
	TEST_CHECK_EQ(b_proc_value_getull("xx xx xx xx MemAvailable: 12345\n",
	                                  S_LEN("xx xx xx xx MemAvailable: 12345\n"),
	                                  S_LITERAL("MemAvailable"), ':', ' '),
	              12345ULL, "key after memchr jump");
	TEST_CHECK_EQ(b_proc_value_getull("a a a\n", S_LEN("a a a\n"),
	                                  S_LITERAL("Nope"), ' ', ' '),
	              (long long)-1, "missing key sentinel");
	TEST_CHECK_EQ(b_proc_value_getull("K: 18446744073709551615\n",
	                                  S_LEN("K: 18446744073709551615\n"),
	                                  S_LITERAL("K"), ':', ' '),
	              -1, "full-width value parsed (int view)");

	TEST_CHECK(value_get("ab", 2, S_LITERAL("abc"), ':') == NULL,
	           "buffer shorter than key leaves the loop unentered");
	TEST_CHECK(value_get("Key; 1\n", S_LEN("Key; 1\n"),
	                     S_LITERAL("Key"), ':') == NULL,
	           "key match with wrong delimiter is rejected");
	char *empty_tail = b_proc_value_get("Key:", S_LEN("Key:"),
	                                   S_LITERAL("Key"), ':');
	TEST_CHECK(empty_tail != NULL && *empty_tail == '\0',
	           "key at end leaves no space run to skip");
	TEST_CHECK_EQ(b_proc_value_getull("K: ", S_LEN("K: "),
	                                  S_LITERAL("K"), ':', ' '),
	              0ULL, "single space run leaves nothing to skip");
	/* The slice length bounds the parse: a byte after `end` must never
	 * be read, even when the value region is all spaces or the
	 * delimiter is the last byte. */
	TEST_CHECK_EQ(b_proc_value_getull("K:  7", S_LEN("K:  "),
	                                  S_LITERAL("K"), ':', ' '),
	              0ULL, "digit past the slice end is not parsed");
	TEST_CHECK_EQ(b_proc_value_getull("K:7", S_LEN("K:"),
	                                  S_LITERAL("K"), ':', ' '),
	              0ULL, "delimiter at slice end reads no further");
	/* A key starting inside the span skipped after a failed probe must
	 * still be examined (advance one byte, not key_len). */
	TEST_CHECK(b_proc_value_get("xMemAvailable: 5\n",
	                            S_LEN("xMemAvailable: 5\n"),
	                            S_LITERAL("MemAvailable"), ':') != NULL,
	           "overlapping key after a miss is found");
	TEST_CHECK(b_proc_value_get("yKey: 7\n", S_LEN("yKey: 7\n"),
	                            S_LITERAL("Key"), ':') != NULL,
	           "short overlapping key is found");
}
