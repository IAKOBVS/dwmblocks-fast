/* Spec contracts: spec_b_proc_exist spec_b_proc_exist_at spec_b_proc_iter_init spec_b_proc_iter_next spec_b_proc_name_match spec_b_proc_pid_path spec_b_proc_read_file spec_b_proc_read_filefd spec_b_proc_value_get spec_b_proc_value_getull spec_value_get */
static void case_test_name_match_test_procfs_test_name_match(void){
	printf("  [procfs 5] name_match / exist_at comm + status files     ... ");
	write_fixture("match.comm", "obs\n");
	write_fixture("other.comm", "chrome\n");
	write_fixture("status.txt", "Name:\tobs\nState:\tS\n");

#ifdef HAVE_PROCFS_PID_COMM
	TEST_CHECK_EQ(b_proc_name_match("obs\n", S_LEN("obs\n"), S_LITERAL("obs")), 1,
	              "exact comm match");
	TEST_CHECK_EQ(b_proc_name_match("obs-ffmpeg\n", S_LEN("obs-ffmpeg\n"),
	                                S_LITERAL("obs")), 0,
	              "prefix-only comm does not match");
	TEST_CHECK_EQ(b_proc_name_match("obs", S_LEN("obs"), S_LITERAL("obs")), 0,
	              "missing newline does not match");
	TEST_CHECK_EQ(b_proc_name_match("xyz\n", S_LEN("xyz\n"), S_LITERAL("obs")), 0,
	              "same length but different comm does not match");
	TEST_CHECK_EQ(b_proc_name_match("obsX", S_LEN("obsX"), S_LITERAL("obs")), 0,
	              "same comm without trailing newline does not match");
#else
	TEST_CHECK_EQ(b_proc_name_match("Name:\tobs\n", S_LEN("Name:\tobs\n"),
	                                S_LITERAL("obs")), 1, "status name match");
	TEST_CHECK_EQ(b_proc_name_match("Name:\tother\n", S_LEN("Name:\tother\n"),
	                                S_LITERAL("obs")), 0, "status non-match");
#endif
	TEST_CHECK_EQ(b_proc_exist_at(S_LITERAL("obs"), fixture("match.comm")), 1,
	              "exist_at matching file");
	TEST_CHECK_EQ(b_proc_exist_at(S_LITERAL("obs"), fixture("other.comm")), 0,
	              "exist_at non-matching file");
	TEST_CHECK_EQ(b_proc_exist_at(S_LITERAL("obs"), fixture("missing")), 0,
	              "missing pid file is not found");

	test_fs_open_fail_errno = ENOMEM;
	TEST_CHECK_EQ(b_proc_exist_at(S_LITERAL("obs"), fixture("match.comm")), -1,
	              "ENOMEM open error propagates");
	test_fs_open_fail_errno = 0;

	TEST_CHECK_EQ(b_proc_exist_at(S_LITERAL("obs"), testdir), 0,
	              "read error means the process is gone");
}
