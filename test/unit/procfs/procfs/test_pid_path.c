/* Spec contracts: spec_b_proc_exist spec_b_proc_exist_at spec_b_proc_iter_init spec_b_proc_iter_next spec_b_proc_name_match spec_b_proc_pid_path spec_b_proc_read_file spec_b_proc_read_filefd spec_b_proc_value_get spec_b_proc_value_getull spec_value_get */
static void case_test_pid_path_test_procfs_test_pid_path(void){
	printf("  [procfs 4] pid_path zero/max pid and empty suffix        ... ");
	char buf[64];
	b_proc_pid_path(buf, 0, S_LITERAL("/comm"));
	TEST_CHECK_STR(buf, "/proc/0/comm", "pid 0 path");
	char expected[64];
	snprintf(expected, sizeof(expected), "/proc/%u/status", UINT_MAX);
	b_proc_pid_path(buf, UINT_MAX, S_LITERAL("/status"));
	TEST_CHECK_STR(buf, expected, "max pid path");
	b_proc_pid_path(buf, 42, "", 0);
	TEST_CHECK_STR(buf, "/proc/42", "empty suffix");
}
