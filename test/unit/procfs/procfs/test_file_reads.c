/* Spec contracts: spec_b_proc_exist spec_b_proc_exist_at spec_b_proc_iter_init spec_b_proc_iter_next spec_b_proc_name_match spec_b_proc_pid_path spec_b_proc_read_file spec_b_proc_read_filefd spec_b_proc_value_get spec_b_proc_value_getull spec_value_get */
static void case_test_file_reads_test_procfs_test_file_reads(void){
	printf("  [procfs 3] read_filefd / read_file paths and short reads ... ");
	write_fixture("full.txt", "abcdef\n");
	write_fixture("empty.txt", "");

	int fd = test_fs_real_open(fixture("full.txt"), O_RDONLY, 0);
	TEST_CHECK(fd >= 0, "fixture fd");
	char buf[8];
	TEST_CHECK_EQ(b_proc_read_filefd(buf, sizeof(buf), fd), 7, "pread full file");
	TEST_CHECK_STR(buf, "abcdef\n", "pread NUL termination");
	close(fd);

	TEST_CHECK_EQ(b_proc_read_filefd(buf, sizeof(buf), -1), (unsigned int)-1,
	              "bad fd returns -1");
	TEST_CHECK_EQ(b_proc_read_filefd(buf, 0, 0), (unsigned int)-1,
	              "zero-size destination returns -1");

	TEST_CHECK_EQ(b_proc_read_file(buf, sizeof(buf), fixture("full.txt")), 7,
	              "read_file full");
	TEST_CHECK_STR(buf, "abcdef\n", "read_file content");
	TEST_CHECK_EQ(b_proc_read_file(buf, sizeof(buf), fixture("empty.txt")), 0,
	              "empty file reads zero bytes");
	TEST_CHECK_EQ(buf[0], '\0', "empty file NUL terminates");
	TEST_CHECK_EQ(b_proc_read_file(buf, 4, fixture("full.txt")), 3,
	              "truncate to dst_size-1");
	TEST_CHECK_STR(buf, "abc", "truncated content");
	TEST_CHECK_EQ(b_proc_read_file(buf, sizeof(buf), fixture("missing")),
	              (unsigned int)-1, "missing file returns -1");

	TEST_CHECK_EQ(b_proc_read_file(buf, 0, fixture("full.txt")),
	              (unsigned int)-1, "zero-size read_file returns -1");
	TEST_CHECK_EQ(b_proc_read_file(buf, sizeof(buf), testdir),
	              (unsigned int)-1, "read error returns -1");
	test_fs_close_fail = 1;
	TEST_CHECK_EQ(b_proc_read_file(buf, sizeof(buf), fixture("full.txt")),
	              (unsigned int)-1, "close failure returns -1");
	test_fs_close_fail = 0;
}
