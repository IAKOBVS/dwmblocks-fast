/* SPDX-License-Identifier: ISC */
/* tests/test-scheduler.c — scheduler, mainloop, and clock contracts.
 *
 * DIE_ASSERT_DISABLED makes DIE's `assert(0)` a no-op so negative paths can be tested.
 * TEST makes g_status_mainloop run exactly one pass.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-scheduler-bin tests/test-scheduler.c
 */

/* Spec contracts exercised here:
 * spec_B_ARG spec_B_FUNC spec_B_INTERVAL spec_B_SIGNAL spec_B_SLEEP
 * spec_B_TOSTATUS spec_G_STATUSBLOCKLEN spec_LEN spec_MIN
 * spec_b_blocks spec_b_intervals spec_b_signals spec_b_sleeps
 * spec_b_statuses spec_b_statusblocks_len spec_b_tostatus_idxs
 * spec_g_block_ty spec_g_blocks spec_g_getcmds spec_g_last_ns
 * spec_g_rem_ns spec_g_restart spec_g_sched_ns spec_g_status_changed
 * spec_g_status_changed_len spec_g_status_idx spec_g_status_start_idx
 * spec_g_ticks_advance spec_g_time spec_g_wake_min
 */

#define DIE_ASSERT_DISABLED 1
#define TEST 1
#define _GNU_SOURCE 1
#include "test-support.h"
#include "test-clock-mocks.h"
#include "test-x11-mock.h"

static __attribute__((unused)) int test_sched_write_fail;
static __attribute__((unused)) int test_sched_write_silent;
static ssize_t (*const test_sched_real_write)(int, const void *, size_t) = write;

#define write test_sched_write

static ssize_t
test_sched_write(int fd, const void *buf, size_t count)
{
	if (test_sched_write_fail) {
		if (!test_sched_write_silent)
			errno = ENOSPC;
		return -1;
	}
	return test_sched_real_write(fd, buf, count);
}

#define main production_main
#include "dwmblocks-fast.c"
#undef main
#include "test-engine-stubs.h"

#define NS 1000000000ULL

static __attribute__((unused)) void
clock_reset(unsigned long long ns)
{
	test_clock_ns = ns;
	test_clock_fail = 0;
	test_clock_gettime_calls = 0;
	test_pselect_calls = 0;
	test_pselect_eintr = 0;
	test_pselect_last_timeout.tv_sec = 0;
	test_pselect_last_timeout.tv_nsec = 0;
	test_pselect_have_mask = 0;
	errno = 0;
}

static __attribute__((unused)) void
x11_reset(void)
{
	test_x11_open_count = 0;
	test_x11_close_count = 0;
	test_x11_flush_count = 0;
	test_x11_change_count = 0;
	test_x11_change_fail = 0;
	test_x11_change_len = 0;
	test_x11_change_data[0] = '\0';
}

static __attribute__((unused)) void
engine_init(void)
{
	test_engine_reset();
	g_getcmds_init();
	g_write_dst = G_WRITE_STATUSBAR;
	test_sched_write_fail = 0;
	test_sched_write_silent = 0;
	x11_reset();
	g_dpy = test_x11_fake_display;
	g_win_root = test_x11_fake_root;
	clock_reset(0);
}

static __attribute__((unused)) unsigned int
writer_idx_for_func(char *(*func)(char *, unsigned int, const char *, unsigned short *))
{
	for (unsigned int i = 0; i < LEN(test_engine_funcs); ++i)
		if (test_engine_funcs[i] == func)
			return i;
	return 0;
}

static __attribute__((unused)) int
permutation_is_complete(void)
{
	unsigned int seen[LEN(g_blocks)] = { 0 };
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		if (B_TOSTATUS(i) >= LEN(g_blocks))
			return 0;
		++seen[B_TOSTATUS(i)];
	}
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		if (seen[i] != 1)
			return 0;
	return 1;
}

/* spec_g_getcmd P/N/B: canonical size, rewrite, and NULL return. */

/* spec_b_init P/N/B: validation and parallel-array seeding. */

/* spec_g_getcmds_init P/B: sorting, permutation, zero interval. */

/* spec_g_internal_getcmds P/N/B: tick pass, suppression, failures. */

/* spec_g_internal_getcmds N: NULL callback and NULL renderer result. */

/* spec_g_getcmds_sig P/N: signal-matched rendering and full wake scan. */

/* spec_g_mono_ns / g_ticks_advance P/B: ns conversion and carry. */

/* spec_g_next_deadline P: deadline uses start-of-tick plus wake_min. */

/* spec_g_sleep_till P/N: past deadline, full wait, and EINTR. */

/* spec_g_status_mainloop P/N: tick, signal, restart, and failure paths. */

