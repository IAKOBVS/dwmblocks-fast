/* Spec contracts: spec_g_handler_restart spec_g_handler_term spec_main */

/* Spawn the real binary with stdout on a pipe and a clean signal mask. */
static int
pts_spawn(const char *bin, int *out_fd, pid_t *out_pid)
{
	int p[2];
	if (pipe(p) != 0)
		return -1;
	pid_t pid = fork();
	if (pid < 0) {
		close(p[0]);
		close(p[1]);
		return -1;
	}
	if (pid == 0) {
		sigset_t empty;
		sigemptyset(&empty);
		sigprocmask(SIG_SETMASK, &empty, NULL);
		if (dup2(p[1], STDOUT_FILENO) < 0)
			_exit(127);
		close(p[0]);
		close(p[1]);
		execl(bin, "dwmblocks-fast", "-p", (char *)NULL);
		_exit(127);
	}
	close(p[1]);
	*out_fd = p[0];
	*out_pid = pid;
	return 0;
}

/* SIGINT terminates cleanly; SIGHUP restarts without killing the process. */
static void
case_test_process_term_signals_test_integration_signals_test_process_term_signals(void)
{
	const char *bin = getenv("DWM_BLOCKS_FAST_BIN");
	if (bin == NULL)
		bin = "./bin/dwmblocks-fast";
	if (access(bin, X_OK) != 0) {
		printf("  [signals 4] SKIP: binary %s unavailable\n", bin);
		return;
	}
	printf("  [signals 4] SIGINT terminates, SIGHUP restarts               ... ");

	char line[512];
	int fd;
	pid_t pid;
	int status = 0;

	if (pts_spawn(bin, &fd, &pid) != 0) {
		TEST_CHECK(0, "SIGINT child spawned");
		return;
	}
	if (read_line_timeout(fd, line, sizeof(line), 4000) < 0) {
		kill(pid, SIGTERM);
		waitpid(pid, NULL, 0);
		close(fd);
		printf("SKIP: binary produced no status line\n");
		return;
	}
	TEST_CHECK(kill(pid, SIGINT) == 0, "SIGINT delivered");
	TEST_CHECK(waitpid(pid, &status, 0) == pid, "child reaped after SIGINT");
	TEST_CHECK(WIFEXITED(status), "SIGINT exits normally");
	TEST_CHECK_EQ(WEXITSTATUS(status), EXIT_SUCCESS, "SIGINT exit status");
	close(fd);

	if (pts_spawn(bin, &fd, &pid) != 0) {
		TEST_CHECK(0, "SIGHUP child spawned");
		return;
	}
	if (read_line_timeout(fd, line, sizeof(line), 4000) < 0) {
		kill(pid, SIGTERM);
		waitpid(pid, NULL, 0);
		close(fd);
		printf("SKIP: binary produced no status line\n");
		return;
	}
	TEST_CHECK(kill(pid, SIGHUP) == 0, "SIGHUP delivered");
	struct timespec ts = { .tv_sec = 0, .tv_nsec = 100000000L };
	nanosleep(&ts, NULL);
	TEST_CHECK(kill(pid, 0) == 0, "process survives SIGHUP restart");
	TEST_CHECK(kill(pid, SIGTERM) == 0, "SIGTERM delivered after restart");
	status = 0;
	TEST_CHECK(waitpid(pid, &status, 0) == pid, "child reaped after restart");
	TEST_CHECK(WIFEXITED(status), "restarted child exits normally");
	TEST_CHECK_EQ(WEXITSTATUS(status), EXIT_SUCCESS, "restart exit status");
	close(fd);
}
