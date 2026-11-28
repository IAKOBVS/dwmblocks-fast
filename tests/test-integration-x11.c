/* SPDX-License-Identifier: ISC */
/* tests/test-integration-x11.c — X11 root-window WM_NAME integration.
 *
 * Starts a private Xvfb when available, runs the production binary against it,
 * and asserts that the root WM_NAME is published and updated.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-integration-x11-bin tests/test-integration-x11.c -lX11
 */

#define _GNU_SOURCE 1
#include "test-support.h"

#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static void
sleep_ms(long ms)
{
	struct timespec ts = { .tv_sec = ms / 1000, .tv_nsec = (ms % 1000) * 1000000L };
	nanosleep(&ts, NULL);
}

static int
read_wm_name(Display *dpy, char *buf, size_t cap, size_t *len)
{
	Atom type = None;
	int format = 0;
	unsigned long nitems = 0;
	unsigned long after = 0;
	unsigned char *data = NULL;
	int rc = XGetWindowProperty(dpy, DefaultRootWindow(dpy), XA_WM_NAME, 0,
	                            (long)cap, False, XA_STRING, &type, &format,
	                            &nitems, &after, &data);
	if (rc != Success || format != 8 || nitems == 0 || data == NULL)
		return -1;
	size_t n = (size_t)nitems;
	if (n > cap - 1)
		n = cap - 1;
	memcpy(buf, data, n);
	buf[n] = '\0';
	*len = (size_t)nitems;
	XFree(data);
	return 0;
}

static void
test_x11_wm_name(void)
{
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

	sleep_ms(1400);
	TEST_CHECK_EQ(read_wm_name(dpy, second, sizeof(second), &second_len), 0,
	              "root WM_NAME still present");
	TEST_CHECK(strlen(second) > 0, "updated WM_NAME is not empty");
	TEST_CHECK(strcmp(first, second) != 0, "time-dependent status changed WM_NAME");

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

int
main(void)
{
	printf("dwmblocks-fast X11 integration tests\n");
	printf("====================================\n\n");

	test_x11_wm_name();

	TEST_REPORT("integration-x11");
	return test_nfail ? 1 : 0;
}
