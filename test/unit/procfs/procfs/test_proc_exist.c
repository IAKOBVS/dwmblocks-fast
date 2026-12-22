/* Spec contracts: spec_b_proc_exist spec_b_proc_exist_at spec_b_proc_iter_init spec_b_proc_iter_next spec_b_proc_name_match spec_b_proc_pid_path spec_b_proc_read_file spec_b_proc_read_filefd spec_b_proc_value_get spec_b_proc_value_getull spec_value_get */
static void case_test_proc_exist_test_procfs_test_proc_exist(void){
	printf("  [procfs 6] exist scans numeric pids and skips junk       ... ");
	test_fs_dir_entries[0] = "17";
	test_fs_dir_entries[1] = "self";
	test_fs_dir_entries[2] = "23";
	test_fs_dir_entries[3] = NULL;

	write_fixture("pid17.comm", "obs\n");
	write_fixture("pid23.comm", "other\n");
	test_fs_open_from = "/proc/17/comm";
#ifndef HAVE_PROCFS_PID_COMM
	test_fs_open_from = "/proc/17/status";
#endif
	test_fs_open_to = fixture("pid17.comm");
	TEST_CHECK_EQ(b_proc_exist(S_LITERAL("obs")), 17, "matching pid found");

	test_fs_open_from = "/proc/23/comm";
#ifndef HAVE_PROCFS_PID_COMM
	test_fs_open_from = "/proc/23/status";
#endif
	test_fs_open_to = fixture("pid23.comm");
	TEST_CHECK_EQ(b_proc_exist(S_LITERAL("obs")), 0, "no match returns 0");

	test_fs_opendir_fail = 1;
	TEST_CHECK_EQ(b_proc_exist(S_LITERAL("obs")), (unsigned int)-1,
	              "opendir failure returns -1");
	test_fs_opendir_fail = 0;

	test_fs_readdir_fail_errno = EBADF;
	TEST_CHECK_EQ(b_proc_exist(S_LITERAL("obs")), (unsigned int)-1,
	              "readdir EBADF returns -1");
	test_fs_readdir_fail_errno = EIO;
	TEST_CHECK_EQ(b_proc_exist(S_LITERAL("obs")), (unsigned int)-1,
	              "readdir EIO returns -1");
	test_fs_readdir_fail_errno = 0;

	/* A match must close the /proc directory instead of leaking it. */
	test_fs_open_from = "/proc/17/comm";
#ifndef HAVE_PROCFS_PID_COMM
	test_fs_open_from = "/proc/17/status";
#endif
	test_fs_open_to = fixture("pid17.comm");
	test_fs_closedir_count = 0;
	TEST_CHECK_EQ(b_proc_exist(S_LITERAL("obs")), 17, "match returns pid");
	TEST_CHECK_EQ(test_fs_closedir_count, 1, "match path closes /proc dir");

	/* errno set by a vanished pid file on a miss is not a directory error. */
	test_fs_dir_entries[0] = "23";
	test_fs_dir_entries[1] = NULL;
	test_fs_open_from = "/proc/23/comm";
#ifndef HAVE_PROCFS_PID_COMM
	test_fs_open_from = "/proc/23/status";
#endif
	test_fs_open_to = fixture("pid23.comm");
	test_fs_open_fail_errno = ENOENT;
	TEST_CHECK_EQ(b_proc_exist(S_LITERAL("obs")), 0,
	              "open ENOENT is a miss, not an error");
	test_fs_open_fail_errno = 0;

	test_fs_open_from = "/proc/17/comm";
#ifndef HAVE_PROCFS_PID_COMM
	test_fs_open_from = "/proc/17/status";
#endif
	test_fs_open_fail_errno = ENOMEM;
	TEST_CHECK_EQ(b_proc_exist(S_LITERAL("obs")), (unsigned int)-1,
	              "unreadable pid file aborts the scan");
	test_fs_open_fail_errno = 0;

	test_fs_dir_entries[0] = "self";
	test_fs_dir_entries[1] = NULL;
	test_fs_closedir_fail = 1;
	TEST_CHECK_EQ(b_proc_exist(S_LITERAL("obs")), (unsigned int)-1,
	              "closedir failure returns -1");
	test_fs_closedir_fail = 0;

	test_fs_dir_entries[0] = ".";
	test_fs_dir_entries[1] = "..";
	test_fs_dir_entries[2] = NULL;
	TEST_CHECK_EQ(b_proc_exist(S_LITERAL("obs")), 0,
	              "dot entries are skipped");
	test_fs_open_from = NULL;
	test_fs_open_to = NULL;
}
