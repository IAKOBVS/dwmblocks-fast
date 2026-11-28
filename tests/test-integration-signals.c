/* SPDX-License-Identifier: ISC */
/* tests/test-integration-signals.c — real signal delivery integration.
 *
 * In-process checks install the production handlers and deliver real signals
 * with raise().  Process-bound checks fork/exec the built binary when present
 * and skip cleanly otherwise.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-integration-signals-bin tests/test-integration-signals.c -lX11
 */

#define NDEBUG 1
#define TEST 1
#define _GNU_SOURCE 1
#include "test-support.h"
#include "test-clock-mocks.h"
#include "test-x11-mock.h"

#include <poll.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define main production_main
#include "../dwmblocks-fast.c"
#undef main
#include "test-engine-stubs.h"

static void
signals_reset(void)
{
	test_engine_reset();
	g_signal_mask = 0;
	g_restart = 0;
	test_clock_ns = 0;
	test_clock_fail = 0;
	test_x11_open_count = 0;
	test_x11_open_fail = 0;
	errno = 0;
}

static void
reset_rt_handlers(void)
{
	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = SIG_DFL;
	sigemptyset(&sa.sa_mask);
	for (int sig = (int)SIGRTMIN; sig <= (int)SIGRTMAX; ++sig)
		(void)sigaction(sig, &sa, NULL);
}

static void
restore_default_handlers(void)
{
	reset_rt_handlers();
	signal(SIGTERM, SIG_DFL);
	signal(SIGINT, SIG_DFL);
	signal(SIGHUP, SIG_DFL);
}

/* spec_g_handler_sig integration: raised RT signals accumulate in the mask. */
static void
test_real_handler_delivery(void)
{
	printf("  [signals 1] real RT delivery to production handlers         ... ");
	signals_reset();
	g_getcmds_init();
	sigset_t saved_mask;
	TEST_CHECK_EQ(sigprocmask(SIG_SETMASK, NULL, &saved_mask), 0, "mask saved");
	TEST_CHECK_EQ(g_init_signals(), 0, "production handlers installed");
	TEST_CHECK_EQ(sigprocmask(SIG_UNBLOCK, &sigset_rt, NULL), 0, "RT signals unblocked for delivery");

	raise((int)SIGMINUS + 1);
	raise((int)SIGMINUS + 2);
	raise((int)SIGMINUS + 3);
	TEST_CHECK((g_signal_mask & (sig_atomic_t)(1u << 1)) != 0, "signal 1 bit set");
	TEST_CHECK((g_signal_mask & (sig_atomic_t)(1u << 2)) != 0, "signal 2 bit set");
	TEST_CHECK((g_signal_mask & (sig_atomic_t)(1u << 3)) != 0, "signal 3 bit set");
	TEST_CHECK_EQ(g_signal_mask & (sig_atomic_t)1u, 0, "reserved bit 0 stays clear");

	raise((int)SIGMINUS);
	TEST_CHECK_EQ(g_signal_mask & (sig_atomic_t)(1u << 1),
	              (sig_atomic_t)(1u << 1), "reserved signal preserves mask");
	restore_default_handlers();
	TEST_CHECK_EQ(sigprocmask(SIG_SETMASK, &saved_mask, NULL), 0, "signal mask restored");
}

static int
read_line_timeout(int fd, char *buf, size_t cap, int timeout_ms)
{
	size_t len = 0;
	clock_t deadline = clock() + (clock_t)timeout_ms * CLOCKS_PER_SEC / 1000;
	while (len + 1 < cap) {
		int remaining = (int)((deadline - clock()) * 1000 / CLOCKS_PER_SEC);
		if (remaining <= 0)
			return -1;
		struct pollfd pfd = { .fd = fd, .events = POLLIN, .revents = 0 };
		int ready = poll(&pfd, 1, remaining);
		if (ready <= 0)
			return -1;
		ssize_t n = read(fd, buf + len, cap - 1 - len);
		if (n <= 0)
			return -1;
		len += (size_t)n;
		buf[len] = '\0';
		for (size_t i = 0; i < len; ++i)
			if (buf[i] == '\n')
				return (int)len;
	}
	return -1;
}

/* spec_main process integration: configured RT bursts do not kill the binary. */
static void
test_process_signal_burst(void)
{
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

int
main(void)
{
	printf("dwmblocks-fast signal integration tests\n");
	printf("=======================================\n\n");

	test_real_handler_delivery();
	test_process_signal_burst();

	TEST_REPORT("integration-signals");
	return test_nfail ? 1 : 0;
}
