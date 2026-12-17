/* Spec contracts: spec_B_SIGNAL spec_DIE spec_G_SIGNAL_MAX spec_SIGMINUS spec_g_handler_restart spec_g_handler_sig spec_g_handler_sig_dummy spec_g_handler_term spec_g_init_signals spec_g_restart spec_g_sig_block spec_g_sigaction spec_g_signal_mask spec_sigset_empty spec_sigset_rt */
static void case_test_handler_term_test_signals_test_handler_term(void){
	printf("  [signals 4] g_handler_term exits child with diagnostic        ... ");
	int fds[2];
	TEST_CHECK_EQ(pipe(fds), 0, "stderr pipe created");
	fflush(stdout);
	pid_t pid = fork();
	if (pid < 0) {
		close(fds[0]);
		close(fds[1]);
		TEST_CHECK(0, "fork succeeded for handler_term test");
		return;
	}
	if (pid == 0) {
		dup2(fds[1], STDERR_FILENO);
		close(fds[1]);
		close(fds[0]);
		g_handler_term(SIGTERM);
		_Exit(99);
	}
	close(fds[1]);
	char buf[128];
	ssize_t n = read(fds[0], buf, sizeof(buf) - 1);
	close(fds[0]);
	if (n > 0)
		buf[n] = '\0';
	else
		buf[0] = '\0';
	int status = 0;
	TEST_CHECK_EQ(waitpid(pid, &status, 0), pid, "child reaped");
	TEST_CHECK(WIFEXITED(status), "handler terminated via exit");
	TEST_CHECK_EQ(WEXITSTATUS(status), 0, "exit status is success");
	TEST_CHECK_STR(buf, "Exiting!\n", "termination diagnostic written");
}
