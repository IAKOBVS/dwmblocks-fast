/* Spec contracts: spec_b_proc_exist spec_b_proc_exist_at spec_b_proc_iter_init spec_b_proc_iter_next spec_b_proc_name_match spec_b_proc_pid_path spec_b_proc_read_file spec_b_proc_read_filefd spec_b_proc_value_get spec_b_proc_value_getull spec_value_get */
static void case_test_iterator_test_procfs_test_iterator(void){
	printf("  [procfs 1] iter_init / iter_next parse and skip rules    ... ");
	const char *data =
		"MemTotal:       16315212 kB\n"
		"NoDelimiterLine\n"
		"  WithSpaces   :   ValueWithSpaces   \n"
		"\n"
		"EmptyKey: \n"
		" : EmptyValue\n"
		"TrailingNoNewline: last";
	struct b_proc_iter iter;
	b_proc_iter_init(&iter, data, strlen(data));
	TEST_CHECK_EQ(iter.pos, data, "iter starts at buffer");
	TEST_CHECK_EQ(iter.end, data + strlen(data), "iter ends at buffer end");

	const char *k, *v;
	unsigned int kl, vl;
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 1, "first pair");
	TEST_CHECK(kl == 8 && !memcmp(k, "MemTotal", 8), "MemTotal key");
	TEST_CHECK(vl == 11 && !memcmp(v, "16315212 kB", 11), "MemTotal value");
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 1, "spaced pair");
	TEST_CHECK(kl == 10 && !memcmp(k, "WithSpaces", 10), "trimmed key");
	TEST_CHECK(vl == 15 && !memcmp(v, "ValueWithSpaces", 15), "trimmed value");
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 1, "empty value pair");
	TEST_CHECK_EQ(vl, 0, "empty value length");
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 1, "empty key pair");
	TEST_CHECK_EQ(kl, 0, "empty key length");
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 1, "trailing no newline");
	TEST_CHECK(vl == 4 && !memcmp(v, "last", 4), "trailing value without newline");
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 0, "end of iteration");

	b_proc_iter_init(&iter, "", 0);
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 0, "zero length yields no pair");

	/* Tabs (proc status style) and CR (CRLF) are trimmed like spaces. */
	const char *crlf = "Name:\tobs\nVmRSS:\t   1234 kB\r\n";
	b_proc_iter_init(&iter, crlf, strlen(crlf));
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 1, "tab pair");
	TEST_CHECK(kl == 4 && !memcmp(k, "Name", 4), "tab after key trimmed");
	TEST_CHECK(vl == 3 && !memcmp(v, "obs", 3), "tab before value trimmed");
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 1, "CR pair");
	TEST_CHECK(kl == 5 && !memcmp(k, "VmRSS", 5), "key name");
	TEST_CHECK(vl == 7 && !memcmp(v, "1234 kB", 7), "leading tab and trailing CR trimmed");
}
