/* Spec contracts:  */
static void case_test_x11_wm_name_test_integration_x11_test_x11_wm_name(void){
	const char *bin = getenv("DWM_BLOCKS_FAST_BIN");
	if (bin == NULL)
		bin = "./bin/dwmblocks-fast";
	if (access(bin, X_OK) != 0) {
		printf("  [x11 1] SKIP: binary %s unavailable\n", bin);
		return;
	}

	char display[32];
	snprintf(display, sizeof(display), ":%d", 200 + (getpid() % 200));
	printf("  [x11 1] WM_NAME published on private Xvfb %s            ... ", display);

	pid_t xvfb = fork();
	TEST_CHECK(xvfb >= 0, "Xvfb fork succeeded");
	if (xvfb == 0) {
		int devnull = open("/dev/null", O_WRONLY);
		if (devnull >= 0) {
			dup2(devnull, STDOUT_FILENO);
			dup2(devnull, STDERR_FILENO);
			close(devnull);
		}
		execlp("Xvfb", "Xvfb", display, "-screen", "0", "800x600x24",
		       "-nolisten", "tcp", (char *)NULL);
		_exit(127);
	}

	Display *dpy = NULL;
	for (int i = 0; i < 40; ++i) {
		dpy = XOpenDisplay(display);
		if (dpy != NULL)
			break;
		sleep_ms(50);
	}
	if (dpy == NULL) {
		kill(xvfb, SIGTERM);
		waitpid(xvfb, NULL, 0);
		printf("SKIP: Xvfb/X11 display unavailable\n");
		return;
	}

	const char *old_display = getenv("DISPLAY");
	char *saved_display = old_display == NULL ? NULL : strdup(old_display);
	TEST_CHECK_EQ(setenv("DISPLAY", display, 1), 0, "DISPLAY set for child");

	pid_t worker = fork();
	TEST_CHECK(worker >= 0, "worker fork succeeded");
	if (worker == 0) {
		int devnull = open("/dev/null", O_WRONLY);
		if (devnull >= 0) {
			dup2(devnull, STDOUT_FILENO);
			dup2(devnull, STDERR_FILENO);
			close(devnull);
		}
		execl(bin, "dwmblocks-fast", (char *)NULL);
		_exit(127);
	}

	sleep_ms(1400);
	char first[512];
	char second[512];
	size_t first_len = 0;
	size_t second_len = 0;
	TEST_CHECK_EQ(read_wm_name(dpy, first, sizeof(first), &first_len), 0,
	              "root WM_NAME present");
	TEST_CHECK(first_len > 0, "WM_NAME has bytes");
	TEST_CHECK(strlen(first) > 0, "WM_NAME is not empty");

	/* Poll for a visible update: minute-granularity clocks and rounded
	 * percentages can legitimately repeat, so a fixed sleep would flake.
	 * An unchanged string is informational, not a failure, as long as the
	 * property stays valid and the worker is still alive. */
	int changed = 0;
	for (int i = 0; i < 8 && !changed; ++i) {
		sleep_ms(500);
		second_len = 0;
		if (read_wm_name(dpy, second, sizeof(second), &second_len) != 0)
			break;
		changed = strcmp(first, second) != 0;
	}
	TEST_CHECK_EQ(read_wm_name(dpy, second, sizeof(second), &second_len), 0,
	              "root WM_NAME still present");
	TEST_CHECK(strlen(second) > 0, "updated WM_NAME is not empty");
	TEST_CHECK_EQ(kill(worker, 0), 0, "worker still alive while publishing");
	printf("PASS (%s)\n", changed ? "WM_NAME updated" : "WM_NAME stable");

	int status = 0;
	TEST_CHECK(kill(worker, SIGTERM) == 0, "worker terminated");
	TEST_CHECK(waitpid(worker, &status, 0) == worker, "worker reaped");
	TEST_CHECK(WIFEXITED(status), "worker exited normally");
	TEST_CHECK_EQ(WEXITSTATUS(status), EXIT_SUCCESS, "term handler exits success");

	XCloseDisplay(dpy);
	if (saved_display != NULL) {
		(void)setenv("DISPLAY", saved_display, 1);
		free(saved_display);
	} else {
		unsetenv("DISPLAY");
	}
	kill(xvfb, SIGTERM);
	waitpid(xvfb, NULL, 0);
}
