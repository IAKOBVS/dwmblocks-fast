/* SPDX-License-Identifier: ISC */
/* tests/test-main.c — argument parsing, init/loop/cleanup, and failure paths.
 *
 * NDEBUG makes DIE's assert a no-op; TEST makes the mainloop run one pass.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-main-bin tests/test-main.c -lX11
 */

/* Spec contracts exercised here:
 * spec_g_restart spec_g_signal_mask spec_g_status_changed
 * spec_g_status_changed_len spec_g_status_cleanup spec_g_status_init
 * spec_g_write_dst
 */

#define NDEBUG 1
#define TEST 1
#define _GNU_SOURCE 1
#include "test-support.h"
#include "test-clock-mocks.h"
#include "test-x11-mock.h"

#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static __attribute__((unused)) int test_main_sigaction_calls;
static __attribute__((unused)) int test_main_sigaction_fail;

#define sigaction(sig, act, old) test_main_sigaction((sig), (act), (old))

int
test_main_sigaction(int sig, const struct sigaction *act, struct sigaction *old)
{
	(void)sig;
	(void)act;
	(void)old;
	++test_main_sigaction_calls;
	if (test_main_sigaction_fail) {
		errno = EINVAL;
		return -1;
	}
	return 0;
}

#define main production_main
#include "dwmblocks-fast.c"
#undef main
#include "test-engine-stubs.h"

static __attribute__((unused)) void
main_reset(void)
{
	test_engine_reset();
	g_write_dst = G_WRITE_STATUSBAR;
	g_signal_mask = 0;
	g_restart = 0;
	g_status_changed = 0;
	g_status_changed_len = 0;
	test_clock_ns = 0;
	test_clock_fail = 0;
	test_clock_gettime_calls = 0;
	test_pselect_calls = 0;
	test_pselect_eintr = 0;
	test_x11_open_count = 0;
	test_x11_open_fail = 0;
	test_x11_close_count = 0;
	test_x11_flush_count = 0;
	test_x11_change_count = 0;
	test_x11_change_fail = 0;
	test_main_sigaction_calls = 0;
	test_main_sigaction_fail = 0;
	errno = 0;
}

/* spec_main P: default destination initializes, publishes, and cleans up. */

/* spec_main P/N: -p selects stdout, unknown args are ignored. */

/* spec_main N/B: init and loop failures propagate EXIT_FAILURE via DIE. */

