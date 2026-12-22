/* Spec contracts: spec_g_restart spec_g_signal_mask spec_g_status_changed spec_g_status_changed_len spec_g_status_cleanup spec_g_status_init spec_g_write_dst spec_main */
static void case_test_main_args_test_main_test_main_args(void){
	printf("  [main 2] -p stdout / unknown args ignored                    ... ");
	main_reset();
	char *argv[] = { (char *)"dwmblocks-fast", (char *)"-p", NULL };
	int saved = dup(STDOUT_FILENO);
	int pipefd[2];
	TEST_CHECK(pipe(pipefd) == 0, "stdout pipe created");
	fflush(stdout);
	TEST_CHECK(dup2(pipefd[1], STDOUT_FILENO) == STDOUT_FILENO, "stdout redirected");
	close(pipefd[1]);
	int rc = production_main(2, argv);
	fflush(stdout);
	dup2(saved, STDOUT_FILENO);
	close(saved);
	char out[512];
	ssize_t n = read(pipefd[0], out, sizeof(out) - 1);
	close(pipefd[0]);
	if (n < 0)
		n = 0;
	out[n] = '\0';
	TEST_CHECK_EQ(rc, EXIT_SUCCESS, "-p run succeeds");
	TEST_CHECK_EQ(g_write_dst, G_WRITE_STDOUT, "-p selects stdout");
	TEST_CHECK(strlen(out) > 0, "status text written to stdout");
	TEST_CHECK_EQ(test_x11_change_count, 0, "no X property update in stdout mode");
	TEST_CHECK_EQ(test_x11_open_count, 0, "stdout mode skips X init (headless)");
	TEST_CHECK_EQ(test_x11_close_count, 0, "stdout mode skips X cleanup");

	main_reset();
	char *unknown[] = { (char *)"dwmblocks-fast", (char *)"--bogus", (char *)"extra", NULL };
	TEST_CHECK_EQ(production_main(3, unknown), EXIT_SUCCESS, "unknown args ignored");
	TEST_CHECK_EQ(g_write_dst, G_WRITE_STATUSBAR, "unknown args keep statusbar destination");
}
