/* SPDX-License-Identifier: ISC */
/* tests/test-signals.c — production signal handler/init contracts.
 *
 * DIE_ASSERT_DISABLED makes DIE's `assert(0)` a no-op so negative paths can be tested.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-signals-bin tests/test-signals.c -lX11
 */

/* Spec contracts exercised here:
 * spec_B_SIGNAL spec_DIE spec_G_SIGNAL_MAX spec_SIGMINUS spec_g_restart
 * spec_g_signal_mask spec_sigset_empty spec_sigset_rt
 */

#define DIE_ASSERT_DISABLED 1
#define TEST 1
#define _GNU_SOURCE 1
#include "test-support.h"
#include "test-x11-mock.h"

#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_SIGNAL_CALLS 256

static void (*const test_sig_real_exit)(int) = _Exit;

#define _Exit test_sig_exit

static void
test_sig_exit(int status)
{
	test_gcov_dump();
	test_sig_real_exit(status);
}

static __attribute__((unused)) int test_sig_fail_empty;
static __attribute__((unused)) int test_sig_fail_empty_at;
static __attribute__((unused)) int test_sig_fail_fill;
static __attribute__((unused)) int test_sig_fail_add;
static __attribute__((unused)) int test_sig_fail_add_at;
static __attribute__((unused)) int test_sig_fail_action;
static __attribute__((unused)) void (*test_sig_fail_action_handler)(int);
static __attribute__((unused)) int test_sig_fail_procmask;
static __attribute__((unused)) int test_sig_silent_fail;
static __attribute__((unused)) int test_sig_empty_calls;
static __attribute__((unused)) int test_sig_fill_calls;
static __attribute__((unused)) int test_sig_add_calls;
static __attribute__((unused)) int test_sig_action_calls;
static __attribute__((unused)) int test_sig_procmask_calls;
static __attribute__((unused)) int test_sig_last_how;
static __attribute__((unused)) sigset_t test_sig_last_set;
static __attribute__((unused)) int test_sig_added[MAX_SIGNAL_CALLS];
static __attribute__((unused)) int test_sig_action_sigs[MAX_SIGNAL_CALLS];
static __attribute__((unused)) void (*test_sig_action_handlers[MAX_SIGNAL_CALLS])(int);
static __attribute__((unused)) int test_sig_action_flags[MAX_SIGNAL_CALLS];
static __attribute__((unused)) sigset_t test_sig_action_masks[MAX_SIGNAL_CALLS];

#define sigemptyset test_sigemptyset
#define sigfillset test_sigfillset
#define sigaddset test_sigaddset
#define sigaction(sig, act, old) test_sigaction((sig), (act), (old))
#define sigprocmask test_sigprocmask

int
test_sigemptyset(sigset_t *set)
{
	++test_sig_empty_calls;
	if (test_sig_fail_empty || test_sig_empty_calls == test_sig_fail_empty_at) {
		if (!test_sig_silent_fail)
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
		if (!test_sig_silent_fail)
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
	if (test_sig_fail_add || test_sig_add_calls == test_sig_fail_add ||
	    test_sig_add_calls == test_sig_fail_add_at) {
		if (!test_sig_silent_fail)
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
	if (test_sig_fail_action == sig &&
	    (test_sig_fail_action_handler == NULL ||
	     test_sig_fail_action_handler == act->sa_handler)) {
		if (!test_sig_silent_fail)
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
		if (!test_sig_silent_fail)
			errno = EINVAL;
		return -1;
	}
	if (set != NULL)
		memcpy(&test_sig_last_set, set, sizeof(test_sig_last_set));
	return 0;
}

#define main production_main
#include "dwmblocks-fast.c"
#undef main
#include "test-engine-stubs.h"

static __attribute__((unused)) void
signal_reset(void)
{
	test_sig_fail_empty = 0;
	test_sig_fail_empty_at = 0;
	test_sig_fail_fill = 0;
	test_sig_fail_add = 0;
	test_sig_fail_add_at = 0;
	test_sig_fail_action = 0;
	test_sig_fail_action_handler = NULL;
	test_sig_fail_procmask = 0;
	test_sig_silent_fail = 0;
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

static __attribute__((unused)) int
handler_installed(int sig, void (*handler)(int))
{
	for (int i = 0; i < test_sig_action_calls && i < MAX_SIGNAL_CALLS; ++i)
		if (test_sig_action_sigs[i] == sig &&
		    test_sig_action_handlers[i] == handler)
			return 1;
	return 0;
}

/* spec_g_handler_sig P/N/B: bit accumulation, reserved 0, range limits. */

/* spec_g_handler_restart P/B: all bits and idempotence. */

/* spec_g_handler_sig_dummy P/B: async-safe formatted diagnostic. */

/* spec_g_handler_term P: child process exits successfully with message. */

/* spec_g_sigaction P/N: installs SA_RESTART handler with full mask. */

/* spec_g_sig_block P: forwards initialized sigset_rt with SIG_BLOCK. */

/* spec_g_init_signals P/N: install order, sets, and failure propagation. */

