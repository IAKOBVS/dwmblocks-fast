/* SPDX-License-Identifier: ISC */
/* tests/test-signals.c — production signal handler/init contracts.
 *
 * NDEBUG makes DIE's `assert(0)` a no-op so negative paths can be tested.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-signals-bin tests/test-signals.c -lX11
 */

/* Spec contracts exercised here:
 * spec_B_SIGNAL spec_DIE spec_G_SIGNAL_MAX spec_SIGMINUS spec_g_restart
 * spec_g_signal_mask spec_sigset_empty spec_sigset_rt
 */

#define NDEBUG 1
#define _GNU_SOURCE 1
#include "test-support.h"
#include "test-x11-mock.h"

#include <errno.h>
#include <signal.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_SIGNAL_CALLS 256

static int test_sig_fail_empty;
static int test_sig_fail_fill;
static int test_sig_fail_add;
static int test_sig_fail_action;
static int test_sig_fail_procmask;
static int test_sig_empty_calls;
static int test_sig_fill_calls;
static int test_sig_add_calls;
static int test_sig_action_calls;
static int test_sig_procmask_calls;
static int test_sig_last_how;
static sigset_t test_sig_last_set;
static int test_sig_added[MAX_SIGNAL_CALLS];
static int test_sig_action_sigs[MAX_SIGNAL_CALLS];
static void (*test_sig_action_handlers[MAX_SIGNAL_CALLS])(int);
static int test_sig_action_flags[MAX_SIGNAL_CALLS];
static sigset_t test_sig_action_masks[MAX_SIGNAL_CALLS];

#define sigemptyset test_sigemptyset
#define sigfillset test_sigfillset
#define sigaddset test_sigaddset
#define sigaction(sig, act, old) test_sigaction((sig), (act), (old))
#define sigprocmask test_sigprocmask

int
test_sigemptyset(sigset_t *set)
{
	++test_sig_empty_calls;
	if (test_sig_fail_empty) {
		errno = EINVAL;
		return -1;
	}
	memset(set, 0, sizeof(*set));
	return 0;
}

int
test_sigfillset(sigset_t *set)
{
	++test_sig_fill_calls;
	if (test_sig_fail_fill) {
		errno = EINVAL;
		return -1;
	}
	memset(set, 0xff, sizeof(*set));
	return 0;
}

int
test_sigaddset(sigset_t *set, int sig)
{
	++test_sig_add_calls;
	if (test_sig_fail_add || test_sig_add_calls == test_sig_fail_add) {
		errno = EINVAL;
		return -1;
	}
	if (test_sig_add_calls < MAX_SIGNAL_CALLS)
		test_sig_added[test_sig_add_calls - 1] = sig;
	unsigned int bit = (unsigned int)(sig - 1);
	((unsigned char *)set)[bit / 8] |= (unsigned char)(1u << (bit % 8));
	return 0;
}

int
test_sigaction(int sig, const struct sigaction *act, struct sigaction *old)
{
	(void)old;
	++test_sig_action_calls;
	if (test_sig_fail_action == sig) {
		errno = EINVAL;
		return -1;
	}
	if (test_sig_action_calls <= MAX_SIGNAL_CALLS) {
		test_sig_action_sigs[test_sig_action_calls - 1] = sig;
		test_sig_action_handlers[test_sig_action_calls - 1] = act->sa_handler;
		test_sig_action_flags[test_sig_action_calls - 1] = act->sa_flags;
		test_sig_action_masks[test_sig_action_calls - 1] = act->sa_mask;
	}
	return 0;
}

int
test_sigprocmask(int how, const sigset_t *set, sigset_t *old)
{
	(void)old;
	++test_sig_procmask_calls;
	test_sig_last_how = how;
	if (test_sig_fail_procmask) {
		errno = EINVAL;
		return -1;
	}
	if (set != NULL)
		memcpy(&test_sig_last_set, set, sizeof(test_sig_last_set));
	return 0;
}

#define main production_main
#include "../dwmblocks-fast.c"
#undef main
#include "test-engine-stubs.h"

static void
signal_reset(void)
{
	test_sig_fail_empty = 0;
	test_sig_fail_fill = 0;
	test_sig_fail_add = 0;
	test_sig_fail_action = 0;
	test_sig_fail_procmask = 0;
	test_sig_empty_calls = 0;
	test_sig_fill_calls = 0;
	test_sig_add_calls = 0;
	test_sig_action_calls = 0;
	test_sig_procmask_calls = 0;
	test_sig_last_how = 0;
	memset(&test_sig_last_set, 0, sizeof(test_sig_last_set));
	memset(test_sig_added, 0, sizeof(test_sig_added));
	memset(test_sig_action_sigs, 0, sizeof(test_sig_action_sigs));
	memset(test_sig_action_handlers, 0, sizeof(test_sig_action_handlers));
	memset(test_sig_action_flags, 0, sizeof(test_sig_action_flags));
	memset(test_sig_action_masks, 0, sizeof(test_sig_action_masks));
	g_signal_mask = 0;
	g_restart = 0;
	errno = 0;
}

static int
handler_installed(int sig, void (*handler)(int))
{
	for (int i = 0; i < test_sig_action_calls && i < MAX_SIGNAL_CALLS; ++i)
		if (test_sig_action_sigs[i] == sig &&
		    test_sig_action_handlers[i] == handler)
			return 1;
	return 0;
}

/* spec_g_handler_sig P/N/B: bit accumulation, reserved 0, range limits. */
static void
test_handler_sig(void)
{
	printf("  [signals 1] g_handler_sig accumulates valid user bits         ... ");
	signal_reset();
	g_handler_sig((int)SIGMINUS + 1);
	g_handler_sig((int)SIGMINUS + 2);
	g_handler_sig((int)SIGMINUS);
	g_handler_sig((int)SIGMINUS + G_SIGNAL_MAX);
	g_handler_sig((int)SIGMINUS + G_SIGNAL_MAX + 1);
	g_handler_sig((int)SIGMINUS - 1);
	TEST_CHECK(g_signal_mask & (sig_atomic_t)(1u << 1), "bit 1 set");
	TEST_CHECK(g_signal_mask & (sig_atomic_t)(1u << 2), "bit 2 set");
	TEST_CHECK(g_signal_mask & (sig_atomic_t)(1u << G_SIGNAL_MAX), "max bit set");
	TEST_CHECK(!(g_signal_mask & 1), "reserved bit 0 ignored");
	TEST_CHECK_EQ(g_signal_mask,
	              (sig_atomic_t)((1u << 1) | (1u << 2) | (1u << G_SIGNAL_MAX)),
	              "no out-of-range or negative bits set");

	g_handler_sig((int)SIGMINUS + 3);
	TEST_CHECK(g_signal_mask & (sig_atomic_t)(1u << 3), "third signal accumulates");
}

/* spec_g_handler_restart P/B: all bits and idempotence. */
static void
test_handler_restart(void)
{
	printf("  [signals 2] g_handler_restart saturates mask and flag        ... ");
	signal_reset();
	g_handler_restart(SIGHUP);
	TEST_CHECK_EQ(g_signal_mask, (sig_atomic_t)~(sig_atomic_t)0,
	              "all signal bits pending");
	TEST_CHECK_EQ(g_restart, 1, "restart requested");
	g_handler_restart(SIGHUP);
	TEST_CHECK_EQ(g_restart, 1, "repeated restart remains set");
}

/* spec_g_handler_sig_dummy P/B: async-safe formatted diagnostic. */
static void
test_handler_sig_dummy(void)
{
#if HAVE_RT_SIGNALS
	printf("  [signals 3] g_handler_sig_dummy formats positive/negative    ... ");
	int fds[2];
	TEST_CHECK_EQ(pipe(fds), 0, "stderr pipe created");
	int saved = dup(STDERR_FILENO);
	TEST_CHECK_EQ(dup2(fds[1], STDERR_FILENO), STDERR_FILENO, "stderr redirected");
	close(fds[1]);
	g_handler_sig_dummy(7);
	g_handler_sig_dummy(-3);
	TEST_CHECK_EQ(dup2(saved, STDERR_FILENO), STDERR_FILENO, "stderr restored");
	close(saved);
	char buf[256];
	ssize_t n = read(fds[0], buf, sizeof(buf) - 1);
	close(fds[0]);
	if (n > 0)
		buf[n] = '\0';
	else
		buf[0] = '\0';
	TEST_CHECK(strstr(buf, "unknown signal: 7\n") != NULL, "positive signum formatted");
	TEST_CHECK(strstr(buf, "unknown signal: -4294967293\n") != NULL,
	           "negative signum is prefixed but magnitude is cast to unsigned");
#else
	printf("  [signals 3] g_handler_sig_dummy skipped (no RT signals)      ... ");
#endif
}

/* spec_g_handler_term P: child process exits successfully with message. */
static void
test_handler_term(void)
{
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

/* spec_g_sigaction P/N: installs SA_RESTART handler with full mask. */
static void
test_g_sigaction(void)
{
	printf("  [signals 5] g_sigaction installation and failure paths        ... ");
	signal_reset();
	TEST_CHECK_EQ(g_sigaction(SIGTERM, g_handler_term), 0, "handler installed");
	TEST_CHECK_EQ(test_sig_action_calls, 1, "one sigaction call");
	TEST_CHECK_EQ(test_sig_fill_calls, 1, "signal mask filled");
	TEST_CHECK_EQ(test_sig_action_sigs[0], SIGTERM, "target signal recorded");
	TEST_CHECK(test_sig_action_handlers[0] == g_handler_term,
	           "handler pointer recorded");
	TEST_CHECK_EQ(test_sig_action_flags[0], SA_RESTART, "SA_RESTART set");
	sigset_t full;
	memset(&full, 0xff, sizeof(full));
	TEST_CHECK(memcmp(&test_sig_action_masks[0], &full, sizeof(full)) == 0,
	           "all signals blocked during handler");

	signal_reset();
	test_sig_fail_fill = 1;
	TEST_CHECK_EQ(g_sigaction(SIGTERM, g_handler_term), -1,
	              "sigfillset failure returns -1 via DIE");

	signal_reset();
	test_sig_fail_action = SIGINT;
	TEST_CHECK_EQ(g_sigaction(SIGINT, g_handler_restart), -1,
	              "sigaction failure returns -1 via DIE");
}

/* spec_g_sig_block P: forwards initialized sigset_rt with SIG_BLOCK. */
static void
test_g_sig_block(void)
{
	printf("  [signals 6] g_sig_block forwards the blocked signal set       ... ");
	signal_reset();
	TEST_CHECK_EQ(sigemptyset(&sigset_rt), 0, "set initialized");
	TEST_CHECK_EQ(sigaddset(&sigset_rt, SIGTERM), 0, "signal added");
	g_sig_block();
	TEST_CHECK_EQ(test_sig_procmask_calls, 1, "one sigprocmask call");
	TEST_CHECK_EQ(test_sig_last_how, SIG_BLOCK, "SIG_BLOCK used");
	TEST_CHECK(memcmp(&test_sig_last_set, &sigset_rt, sizeof(sigset_t)) == 0,
	           "sigset_rt forwarded");
}

/* spec_g_init_signals P/N: install order, sets, and failure propagation. */
static void
test_g_init_signals(void)
{
	printf("  [signals 7] g_init_signals installs handlers and blocks      ... ");
	signal_reset();
	test_engine_reset();
	g_getcmds_init();
	TEST_CHECK_EQ(g_init_signals(), 0, "signal setup succeeds");
	TEST_CHECK_EQ(test_sig_empty_calls, 2, "both signal sets emptied");
	TEST_CHECK(handler_installed(SIGTERM, g_handler_term), "SIGTERM handler installed");
	TEST_CHECK(handler_installed(SIGINT, g_handler_term), "SIGINT handler installed");
	TEST_CHECK(handler_installed(SIGHUP, g_handler_restart), "SIGHUP handler installed");
	TEST_CHECK_EQ(test_sig_procmask_calls, 1, "signals blocked once");
#if HAVE_RT_SIGNALS
	TEST_CHECK(handler_installed(SIGRTMIN, g_handler_sig_dummy),
	           "RT dummy handler installed");
#endif
	int block_handlers = 0;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		if (B_SIGNAL(i) == 0)
			continue;
		int target = (int)SIGMINUS + (int)B_SIGNAL(i);
		if (handler_installed(target, g_handler_sig))
			++block_handlers;
	}
	TEST_CHECK(block_handlers > 0, "at least one block signal handler installed");

	signal_reset();
	test_sig_fail_empty = 1;
	TEST_CHECK_EQ(g_init_signals(), -1, "sigemptyset failure propagates");

	signal_reset();
	test_sig_fail_fill = 1;
	TEST_CHECK_EQ(g_init_signals(), -1, "sigfillset failure propagates");

	signal_reset();
	test_sig_fail_add = 1;
	TEST_CHECK_EQ(g_init_signals(), -1, "sigaddset failure propagates");

	signal_reset();
	test_sig_fail_action = SIGTERM;
	TEST_CHECK_EQ(g_init_signals(), -1, "sigaction failure propagates");

#if HAVE_RT_SIGNALS
	signal_reset();
	B_SIGNAL(0) = G_SIGNAL_MAX + 1;
	TEST_CHECK_EQ(g_init_signals(), -1, "target above SIGRTMAX rejected");
#endif
}

int
main(void)
{
	printf("dwmblocks-fast signal tests\n");
	printf("===========================\n\n");

	test_handler_sig();
	test_handler_restart();
	test_handler_sig_dummy();
	test_handler_term();
	test_g_sigaction();
	test_g_sig_block();
	test_g_init_signals();

	TEST_REPORT("signals");
	return test_nfail ? 1 : 0;
}
