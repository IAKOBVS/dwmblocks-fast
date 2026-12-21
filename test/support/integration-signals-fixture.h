/* SPDX-License-Identifier: ISC */
/* tests/test-integration-signals.c — real signal delivery integration.
 *
 * In-process checks install the production handlers and deliver real signals
 * with raise().  Process-bound checks fork/exec the built binary when present
 * and skip cleanly otherwise.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-integration-signals-bin tests/test-integration-signals.c -lX11
 */

#define DIE_ASSERT_DISABLED 1
#define TEST 1
#define _GNU_SOURCE 1
#include "test-support.h"
#include "test-clock-mocks.h"
#include "test-x11-mock.h"

#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define main production_main
#include "dwmblocks-fast.c"
#undef main
#include "test-engine-stubs.h"

static __attribute__((unused)) void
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

static __attribute__((unused)) void
reset_rt_handlers(void)
{
	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = SIG_DFL;
	sigemptyset(&sa.sa_mask);
	for (int sig = (int)SIGRTMIN; sig <= (int)SIGRTMAX; ++sig)
		(void)sigaction(sig, &sa, NULL);
}

static __attribute__((unused)) void
restore_default_handlers(void)
{
	reset_rt_handlers();
	signal(SIGTERM, SIG_DFL);
	signal(SIGINT, SIG_DFL);
	signal(SIGHUP, SIG_DFL);
}

/* spec_g_handler_sig integration: raised RT signals accumulate in the mask. */

/* Wall-clock milliseconds (CLOCK_MONOTONIC), not CPU time.
 * This helper times real child processes, so bypass the clock_gettime mock
 * that the scheduler unit tests install (see test-clock-mocks.h). */
#undef clock_gettime
static __attribute__((unused)) long
rl_now_ms(void)
{
	struct timespec ts = { 0 };
	if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
		return 0;
	return (long)ts.tv_sec * 1000L + ts.tv_nsec / 1000000L;
}
#define clock_gettime test_clock_gettime

/* Read one newline-terminated line with a wall-clock timeout.
 * Reads a single byte at a time so any bytes after the newline stay
 * unread in the descriptor for the next call.  Retries on EINTR. */
static __attribute__((unused)) int
read_line_timeout(int fd, char *buf, size_t cap, int timeout_ms)
{
	if (cap == 0)
		return -1;
	const long deadline = rl_now_ms() + (timeout_ms > 0 ? timeout_ms : 0);
	size_t len = 0;
	while (len + 1 < cap) {
		long remaining = deadline - rl_now_ms();
		if (remaining <= 0)
			return -1;
		struct pollfd pfd = { .fd = fd, .events = POLLIN, .revents = 0 };
		int ready = poll(&pfd, 1, (int)remaining);
		if (ready < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		if (ready == 0)
			return -1;
		char c;
		ssize_t n = read(fd, &c, 1);
		if (n < 0) {
			if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
				continue;
			return -1;
		}
		if (n == 0)
			return -1;
		buf[len++] = c;
		if (c == '\n') {
			buf[len] = '\0';
			return (int)len;
		}
	}
	buf[len] = '\0';
	return -1;
}

/* spec_main process integration: configured RT bursts do not kill the binary. */


/* SPDX-License-Identifier: ISC */
/* Copyright 2025-2026 James Tirta Halim <tirtajames45 at gmail dot com>
 *
 * Stress/edge-case tests for dwmblocks-fast signal handling.
 *
 * Tests:
 *   1. Signal bitmask accumulation
 *   2. Fork/kill rapid-fire stress (requires setcap for powercap)
 *   3. Rapid re-signal stress (requires setcap for powercap)
 *   4. Edge-case resilience — reserved signal index, top-of-range
 *   5. Mock-block edge cases — out-of-range, valid match
 *
 * Build:
 *   cc -o tests/test-stress-bin tests/test-stress.c -lrt
 */

/* Spec contracts exercised here:
 * spec_G_SIGNAL_MAX spec_g_signal_mask spec_sigset_rt
 */

#define _GNU_SOURCE 1
#include "test-support.h"
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <errno.h>
#include <fcntl.h>

/* ------------------------------------------------------------------ */
/*  Helpers                                                            */
/* ------------------------------------------------------------------ */

static __attribute__((unused)) int stress_binary_check_done;
static __attribute__((unused)) int stress_binary_ok;

/* Reset real-time signal handlers to SIG_DFL for a clean fork. */
static __attribute__((unused)) void
stress_reset_rt_handlers(void)
{
	struct sigaction stress_sa_def;
	memset(&stress_sa_def, 0, sizeof(stress_sa_def));
	stress_sa_def.sa_handler = SIG_DFL;
	sigemptyset(&stress_sa_def.sa_mask);
	for (int s = SIGRTMIN; s <= SIGRTMAX; ++s)
		sigaction(s, &stress_sa_def, NULL);
}

/* Probe whether the real dwmblocks-fast binary works (needs setcap). */
static __attribute__((unused)) int
stress_probe_binary(void)
{
	if (stress_binary_check_done)
		return stress_binary_ok;
	stress_binary_check_done = 1;

	/* Save parent signal mask. */
	sigset_t stress_old;
	sigemptyset(&stress_old);
	sigprocmask(SIG_BLOCK, NULL, &stress_old);

	pid_t pid = fork();
	if (pid == -1)
		return 0;

	if (pid == 0) {
		/* Child: reset handlers to default, restore mask, exec. */
		stress_reset_rt_handlers();
		sigprocmask(SIG_SETMASK, &stress_old, NULL);
		int fd = open("/dev/null", O_WRONLY);
		if (fd != -1) {
			dup2(fd, STDOUT_FILENO);
			dup2(fd, STDERR_FILENO);
			close(fd);
		}
		const char *bin = getenv("DWM_BLOCKS_FAST_BIN");
		if (bin == NULL)
			bin = "./bin/dwmblocks-fast";
		execl(bin, "dwmblocks-fast", "-p", (char *)NULL);
		execlp("dwmblocks-fast", "dwmblocks-fast", "-p", (char *)NULL);
		_Exit(127);
	}

	struct timespec ts = { .tv_sec = 0, .tv_nsec = 150000000L };
	nanosleep(&ts, NULL);
	kill(pid, SIGTERM);

	int stress_wstatus;
	waitpid(pid, &stress_wstatus, 0);

	stress_binary_ok = (WIFEXITED(stress_wstatus) && WEXITSTATUS(stress_wstatus) == 0);
	return stress_binary_ok;
}

static __attribute__((unused)) void stress_handler_signal(int signum);

/* Verify the fork-prep helper actually restores SIG_DFL dispositions. */

/* ------------------------------------------------------------------ */
/*  Test 1 — signal delivery (bitmask accumulation)                    */
/* ------------------------------------------------------------------ */

#define stress_G_SIGNAL_MAX  (SIGRTMAX - SIGRTMIN)
#define stress_SIGPLUS       SIGRTMIN

static __attribute__((unused)) volatile sig_atomic_t stress_g_signal_mask;

static __attribute__((unused)) void
stress_handler_signal(int signum)
{
	int sig_num = signum - (int)stress_SIGPLUS;
	if (sig_num > 0 && sig_num <= stress_G_SIGNAL_MAX)
		stress_g_signal_mask |= (sig_atomic_t)(1u << sig_num);
}

static __attribute__((unused)) sig_atomic_t
stress_read_and_clear_mask(void)
{
	sig_atomic_t stress_m = stress_g_signal_mask;
	stress_g_signal_mask = 0;
	return stress_m;
}

static __attribute__((unused)) void
stress_unblock_rt_signals(void)
{
	sigset_t stress_rt_set;
	sigemptyset(&stress_rt_set);
	for (int s = SIGRTMIN; s <= SIGRTMAX; ++s)
		sigaddset(&stress_rt_set, s);
	sigprocmask(SIG_UNBLOCK, &stress_rt_set, NULL);
}


/* ------------------------------------------------------------------ */
/*  Test 2 — fork/kill rapid-fire stress                              */
/* ------------------------------------------------------------------ */

static __attribute__((unused)) int
stress_run_forkkill(const char *label, int rounds, int multi)
{
	printf("  [test %s]                                                 ... ", label);
	fflush(stdout);

	if (!stress_probe_binary()) {
		printf("SKIP (binary needs setcap)\n");
		return 0;
	}

	int stress_pipefd[2];
	if (pipe(stress_pipefd) == -1)
		return 1;

	/* Save mask, reset handlers, fork. */
	sigset_t stress_old_mask;
	sigemptyset(&stress_old_mask);
	sigprocmask(SIG_BLOCK, NULL, &stress_old_mask);

	pid_t child = fork();
	if (child == -1) {
		close(stress_pipefd[0]);
		close(stress_pipefd[1]);
		return 1;
	}

	if (child == 0) {
		stress_reset_rt_handlers();
		sigprocmask(SIG_SETMASK, &stress_old_mask, NULL);
		int devnull = open("/dev/null", O_WRONLY);
		if (devnull != -1) {
			dup2(devnull, STDERR_FILENO);
			close(devnull);
		}
		close(stress_pipefd[0]);
		dup2(stress_pipefd[1], STDOUT_FILENO);
		close(stress_pipefd[1]);
		const char *bin = getenv("DWM_BLOCKS_FAST_BIN");
		if (bin == NULL)
			bin = "./bin/dwmblocks-fast";
		execl(bin, "dwmblocks-fast", "-p", (char *)NULL);
		execlp("dwmblocks-fast", "dwmblocks-fast", "-p", (char *)NULL);
		_Exit(127);
	}

	close(stress_pipefd[1]);

	struct timespec ts = { .tv_sec = 0, .tv_nsec = 200000000L };
	nanosleep(&ts, NULL);

	int total_sent = 0;
	int sigs[] = { stress_SIGPLUS + 1, stress_SIGPLUS + 2, stress_SIGPLUS + 3, stress_SIGPLUS + 4 };
	int nsigs = multi ? 4 : 2;
	/* Unrelated-signal noise: use an RT signal outside the configured
	 * SIG_* range (1-4) so the dummy handler swallows it instead of
	 * killing the child (a non-RT signal like SIGUSR1 would terminate
	 * it, racing with SIGTERM delivery). */
	const int noise_sig = stress_SIGPLUS + 5;
	for (int r = 0; r < rounds; ++r) {
		for (int s = 0; s < nsigs; ++s) {
			if (kill(child, sigs[s]) == 0)
				++total_sent;
		}
		kill(child, noise_sig);
	}

	nanosleep(&ts, NULL);
	kill(child, SIGTERM);

	int stress_wstatus;
	waitpid(child, &stress_wstatus, 0);
	close(stress_pipefd[0]);

	if (WIFSIGNALED(stress_wstatus) && WTERMSIG(stress_wstatus) != SIGTERM) {
		printf("FAIL (child killed by signal %d)\n", WTERMSIG(stress_wstatus));
		return 1;
	}
	if (WIFEXITED(stress_wstatus) && WEXITSTATUS(stress_wstatus) != 0) {
		printf("FAIL (child exited %d)\n", WEXITSTATUS(stress_wstatus));
		return 1;
	}
	printf("PASS (sent %d signals)\n", total_sent);
	return 0;
}



/* ------------------------------------------------------------------ */
/*  Test 4 — edge-case resilience                                     */
/* ------------------------------------------------------------------ */


/* ------------------------------------------------------------------ */
/*  Test 5 — mock-block edge cases                                    */
/* ------------------------------------------------------------------ */

enum { MOCK_NBLOCKS = 4 };
static __attribute__((unused)) unsigned char stress_mock_signal[MOCK_NBLOCKS];

static __attribute__((unused)) void
stress_mock_init(void)
{
	stress_mock_signal[0] = 1;
	stress_mock_signal[1] = 2;
	stress_mock_signal[2] = 3;
	stress_mock_signal[3] = 4;
}

static __attribute__((unused)) int
stress_mock_getcmds_sig(unsigned int signal)
{
	if (signal > (unsigned int)stress_G_SIGNAL_MAX)
		return 0;
	for (int i = 0; i < MOCK_NBLOCKS; ++i) {
		if (stress_mock_signal[i] == signal)
			return 1;
	}
	return 0;
}


/* ------------------------------------------------------------------ */
/*  stress_main                                                              */
/* ------------------------------------------------------------------ */

