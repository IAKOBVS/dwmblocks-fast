/* Spec contracts: spec_main */
static void case_test_stdout_line_test_integration_stdout_test_stdout_line(void){
	printf("  [stdout 1] -p emits one structured status line               ... ");
	test_engine_reset();
	g_write_dst = G_WRITE_STATUSBAR;
	test_clock_ns = 0;
	test_clock_fail = 0;
	test_x11_open_fail = 0;
	test_x11_change_count = 0;
	test_stdout_sigaction_calls = 0;

	char *argv[] = { (char *)"dwmblocks-fast", (char *)"-p", NULL };
	int saved = dup(STDOUT_FILENO);
	int pipefd[2];
	TEST_CHECK(pipe(pipefd) == 0, "pipe created");
	fflush(stdout);
	TEST_CHECK(dup2(pipefd[1], STDOUT_FILENO) == STDOUT_FILENO, "stdout redirected");
	close(pipefd[1]);
	int rc = production_main(2, argv);
	fflush(stdout);
	dup2(saved, STDOUT_FILENO);
	close(saved);

	char out[2048];
	ssize_t n = read(pipefd[0], out, sizeof(out) - 1);
	close(pipefd[0]);
	if (n < 0)
		n = 0;
	out[n] = '\0';

	char expected[512];
	char *p = expected;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		snprintf(p, sizeof(expected) - (size_t)(p - expected), "b%u", i);
		p += strlen(p);
	}
	*p++ = '\n';
	*p = '\0';

	TEST_CHECK_EQ(rc, EXIT_SUCCESS, "run succeeds");
	TEST_CHECK_EQ(g_write_dst, G_WRITE_STDOUT, "stdout destination selected");
	TEST_CHECK_STR(out, expected, "exact deterministic status line");
	TEST_CHECK_EQ(test_x11_change_count, 0, "no X property update");
	TEST_CHECK(test_stdout_sigaction_calls >= 3, "signals initialized");
	size_t len = strlen(out);
	TEST_CHECK(len > 0 && out[len - 1] == '\n', "line ends with newline");
	for (size_t i = 0; i + 1 < len; ++i)
		TEST_CHECK(out[i] != '\0', "no embedded NUL before newline");
}
