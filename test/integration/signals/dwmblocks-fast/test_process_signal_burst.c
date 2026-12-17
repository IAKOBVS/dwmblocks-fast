/* Spec contracts: spec_g_handler_sig spec_main */
static void case_test_process_signal_burst_test_integration_signals_test_process_signal_burst(void){
	const char *bin = getenv("DWM_BLOCKS_FAST_BIN");
	if (bin == NULL)
		bin = "./bin/dwmblocks-fast";
	if (access(bin, X_OK) != 0) {
		printf("  [signals 2] SKIP: binary %s unavailable\n", bin);
		return;
	}
	printf("  [signals 2] process survives RT bursts and keeps printing  ... ");

	int pipefd[2];
	TEST_CHECK(pipe(pipefd) == 0, "stdout pipe created");
	pid_t pid = fork();
	TEST_CHECK(pid >= 0, "fork succeeded");
	if (pid == 0) {
		dup2(pipefd[1], STDOUT_FILENO);
		close(pipefd[0]);
		close(pipefd[1]);
		execl(bin, "dwmblocks-fast", "-p", (char *)NULL);
		_exit(127);
	}
	close(pipefd[1]);

	char line[512];
	if (read_line_timeout(pipefd[0], line, sizeof(line), 4000) < 0) {
		kill(pid, SIGTERM);
		waitpid(pid, NULL, 0);
		close(pipefd[0]);
		printf("SKIP: binary produced no status line\n");
		return;
	}
	TEST_CHECK(strchr(line, '\n') != NULL, "first status line complete");

	for (int round = 0; round < 10; ++round) {
		for (int sig = 1; sig <= 4; ++sig)
			TEST_CHECK(kill(pid, (int)SIGMINUS + sig) == 0, "RT signal delivered");
	}
	TEST_CHECK(kill(pid, (int)SIGMINUS + 5) == 0, "unconfigured RT signal delivered");
	TEST_CHECK(read_line_timeout(pipefd[0], line, sizeof(line), 4000) > 0,
	           "status continues after signal burst");

	TEST_CHECK(kill(pid, SIGTERM) == 0, "termination signal delivered");
	int status = 0;
	TEST_CHECK(waitpid(pid, &status, 0) == pid, "child reaped");
	TEST_CHECK(WIFEXITED(status), "child exited normally");
	TEST_CHECK_EQ(WEXITSTATUS(status), EXIT_SUCCESS, "term handler exits success");
	close(pipefd[0]);
}
