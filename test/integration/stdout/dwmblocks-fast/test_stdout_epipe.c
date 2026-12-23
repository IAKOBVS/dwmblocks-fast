/* Spec contracts: spec_main spec_g_status_write_stdout */
static void case_test_stdout_epipe_test_integration_stdout_test_stdout_epipe(void){
	printf("  [stdout 2] -p exits cleanly when the consumer is gone     ... ");
	test_engine_reset();
	g_write_dst = G_WRITE_STATUSBAR;
	test_clock_ns = 0;
	test_clock_fail = 0;
	test_stdout_sigaction_calls = 0;
	test_stdout_sigpipe_ignored = 0;

	int pipefd[2];
	TEST_CHECK(pipe(pipefd) == 0, "pipe created");
	pid_t pid = fork();
	TEST_CHECK(pid >= 0, "fork succeeded");
	if (pid == 0) {
		close(pipefd[0]);
		if (dup2(pipefd[1], STDOUT_FILENO) != STDOUT_FILENO)
			_exit(2);
		close(pipefd[1]);
		char *argv[] = { (char *)"dwmblocks-fast", (char *)"-p", NULL };
		/* exit(), not _exit(): the child's gcov counters must be flushed
		 * or the EPIPE return path never shows up in coverage. */
		exit(production_main(2, argv));
	}
	close(pipefd[0]);
	close(pipefd[1]);
	int st = 0;
	TEST_CHECK(waitpid(pid, &st, 0) == pid, "child reaped");
	TEST_CHECK(WIFEXITED(st) && WEXITSTATUS(st) == EXIT_SUCCESS,
	           "child exits successfully instead of dying from SIGPIPE");
}
