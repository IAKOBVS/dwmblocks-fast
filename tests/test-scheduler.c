/* SPDX-License-Identifier: ISC */
/* tests/test-scheduler.c — scheduler, mainloop, and clock contracts.
 *
 * NDEBUG makes DIE's `assert(0)` a no-op so negative paths can be tested.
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

#define NDEBUG 1
#define TEST 1
#define _GNU_SOURCE 1
#include "test-support.h"
#include "test-clock-mocks.h"
#include "test-x11-mock.h"

#define main production_main
#include "../dwmblocks-fast.c"
#undef main
#include "test-engine-stubs.h"

#define NS 1000000000ULL

static void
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

static void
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

static void
engine_init(void)
{
	test_engine_reset();
	g_getcmds_init();
	g_write_dst = G_WRITE_STATUSBAR;
	x11_reset();
	clock_reset(0);
}

static unsigned int
writer_idx_for_func(char *(*func)(char *, unsigned int, const char *, unsigned short *))
{
	for (unsigned int i = 0; i < LEN(test_engine_funcs); ++i)
		if (test_engine_funcs[i] == func)
			return i;
	return 0;
}

static int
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
static void
test_g_getcmd(void)
{
	printf("  [sched 1] g_getcmd forwards size/arg/interval and NULL      ... ");
	test_engine_reset();
	char dst[G_STATUSBLOCKLEN] = { 0 };
	unsigned short interval = 7;
	char *end = g_getcmd(dst, b_write_time, "arg", &interval);
	TEST_CHECK(end != NULL, "renderer returned an end pointer");
	TEST_CHECK_EQ(end - dst, 3, "rendered length");
	TEST_CHECK_STR(dst, "b16", "rendered text");
	TEST_CHECK_EQ(test_engine_writers[16].seen_size, G_STATUSBLOCKLEN,
	              "canonical 32-byte row size");
	TEST_CHECK_STR(test_engine_writers[16].seen_arg, "arg", "opaque arg forwarded");

	test_engine_writers[16].rewrite = 11;
	interval = 7;
	(void)g_getcmd(dst, b_write_time, NULL, &interval);
	TEST_CHECK_EQ(interval, 11, "renderer rewrote its countdown");

	test_engine_writers[16].return_null = 1;
	TEST_CHECK(g_getcmd(dst, b_write_time, NULL, &interval) == NULL,
	           "renderer failure is returned verbatim");
}

/* spec_b_init P/N/B: validation and parallel-array seeding. */
static void
test_b_init(void)
{
	printf("  [sched 2] b_init validation / boundaries / array seeding     ... ");
	static char pad_left[17];
	static char pad_right[17];
	test_engine_reset();
	memset(pad_left, 'x', 16);
	pad_left[16] = '\0';
	memset(pad_right, 'y', 16);
	pad_right[16] = '\0';
	g_blocks[0].pad_left = pad_left;
	g_blocks[0].pad_right = pad_right;
	g_blocks[0].interval = 3;
	test_set_block_signal(0, G_SIGNAL_MAX);
	TEST_CHECK_EQ(b_init(), 0, "pad sum of exactly 32 is accepted");
	TEST_CHECK_EQ(B_INTERVAL(0), 3, "interval copied");
	TEST_CHECK_EQ(B_SIGNAL(0), G_SIGNAL_MAX, "signal maximum accepted");
	TEST_CHECK_EQ(B_TOSTATUS(0), 0, "print index copied");
	TEST_CHECK_EQ(B_SLEEP(0), 0, "countdown starts at zero");
	TEST_CHECK_EQ(g_wake_min, 0, "wake minimum starts at zero");

	test_engine_reset();
	g_blocks[0].func = NULL;
	TEST_CHECK_EQ(b_init(), -1, "NULL renderer rejected");

	test_engine_reset();
	test_set_block_signal(0, G_SIGNAL_MAX + 1);
	TEST_CHECK_EQ(b_init(), -1, "out-of-range signal rejected");

	test_engine_reset();
	static char pad_long[34];
	memset(pad_long, 'z', 33);
	pad_long[33] = '\0';
	g_blocks[0].pad_left = pad_long;
	g_blocks[0].pad_right = "";
	TEST_CHECK_EQ(b_init(), -1, "pad sum above 32 rejected");
}

/* spec_g_getcmds_init P/B: sorting, permutation, zero interval. */
static void
test_g_getcmds_init(void)
{
	printf("  [sched 3] g_getcmds_init sorts and preserves print order    ... ");
	engine_init();
	for (unsigned int i = 1; i < LEN(g_blocks); ++i)
		TEST_CHECK(B_INTERVAL(i - 1) <= B_INTERVAL(i),
		           "blocks sorted by interval");
	TEST_CHECK(permutation_is_complete(), "tostatus is a permutation");
	TEST_CHECK_EQ(g_wake_min, 0, "initial wake minimum is zero");

	test_engine_reset();
	g_blocks[4].interval = 0;
	test_set_block_signal(4, 1);
	g_getcmds_init();
	int found_signal_only = 0;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		if (B_SIGNAL(i) == 1 && B_INTERVAL(i) == (unsigned short)-1)
			found_signal_only = 1;
	TEST_CHECK(found_signal_only, "zero interval maps to signal-only sentinel");
}

/* spec_g_internal_getcmds P/N/B: tick pass, suppression, failures. */
static void
test_tick_pass(void)
{
	printf("  [sched 4] tick pass / change suppression / length changes    ... ");
	engine_init();
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		B_SLEEP(i) = (i % 3 == 0) ? 0 : 4;
	TEST_CHECK_EQ(g_getcmds(), 0, "tick pass succeeds");
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		if (i % 3 == 0) {
			TEST_CHECK_EQ(B_SLEEP(i), (unsigned short)(B_INTERVAL(i) - 1),
			              "due block countdown reloaded");
			TEST_CHECK_EQ(test_engine_writers[writer_idx_for_func(B_FUNC(i))].calls,
			              1, "due block rendered once");
		} else {
			TEST_CHECK_EQ(B_SLEEP(i), 4, "sleeping block untouched");
		}
	}
	unsigned int expected_min = B_SLEEP(0);
	for (unsigned int i = 1; i < LEN(g_blocks); ++i)
		expected_min = MIN(expected_min, B_SLEEP(i));
	TEST_CHECK_EQ(g_wake_min, expected_min, "wake_min is the minimum countdown");

	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		B_SLEEP(i) = 0;
	g_status_changed = 0;
	g_status_changed_len = 0;
	g_status_start_idx = (unsigned int)-1;
	TEST_CHECK_EQ(g_getcmds(), 0, "full pass populates every row");
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		B_SLEEP(i) = 0;
	g_status_changed = 0;
	g_status_changed_len = 0;
	g_status_start_idx = (unsigned int)-1;
	TEST_CHECK_EQ(g_getcmds(), 0, "second identical pass succeeds");
	TEST_CHECK_EQ(g_status_changed, 0, "unchanged rows are suppressed");

	unsigned int idx = writer_idx_for_func(B_FUNC(0));
	snprintf(test_engine_writers[idx].text,
	         sizeof(test_engine_writers[idx].text), "LONG");
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		B_SLEEP(i) = 0;
	g_status_changed = 0;
	g_status_changed_len = 0;
	g_status_start_idx = (unsigned int)-1;
	TEST_CHECK_EQ(g_getcmds(), 0, "length-change pass succeeds");
	TEST_CHECK_EQ(g_status_changed, 1, "exactly one row changed");
	TEST_CHECK(g_status_changed_len > 0, "length change is recorded");
	TEST_CHECK_EQ(g_status_start_idx, B_TOSTATUS(0), "earliest changed index recorded");
}

/* spec_g_internal_getcmds N: NULL callback and NULL renderer result. */
static void
test_tick_failures(void)
{
	printf("  [sched 5] tick pass renderer failures                       ... ");
	engine_init();
	unsigned int null_idx = writer_idx_for_func(B_FUNC(0));
	B_FUNC(0) = NULL;
	TEST_CHECK_EQ(g_getcmds(), 0, "NULL callback is skipped safely");
	TEST_CHECK_EQ(test_engine_writers[null_idx].calls, 0,
	              "NULL callback is not invoked");

	engine_init();
	unsigned int idx = writer_idx_for_func(B_FUNC(0));
	test_engine_writers[idx].return_null = 1;
	TEST_CHECK_EQ(g_getcmds(), -1, "NULL renderer result fails via DIE");
}

/* spec_g_getcmds_sig P/N: signal-matched rendering and full wake scan. */
static void
test_signal_pass(void)
{
	printf("  [sched 6] signal pass renders only matching blocks           ... ");
	engine_init();
	unsigned int match = 0;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		B_SLEEP(i) = 3;
		if (B_SIGNAL(i) == 1)
			match = i;
	}
	TEST_CHECK(match != 0 || B_SIGNAL(0) == 1, "a block uses signal 1");
	memset(test_engine_writers, 0, sizeof(test_engine_writers));
	TEST_CHECK_EQ(g_getcmds_sig(1), 0, "signal pass succeeds");
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		unsigned int wi = writer_idx_for_func(B_FUNC(i));
		int expected = (B_SIGNAL(i) == 1) ? 1 : 0;
		TEST_CHECK_EQ(test_engine_writers[wi].calls, expected,
		              "only signal-matched block rendered");
		TEST_CHECK_EQ(B_SLEEP(i), 3, "signal pass does not decrement countdowns");
	}
	TEST_CHECK_EQ(g_wake_min, 3, "signal pass still snapshots every countdown");

	engine_init();
	unsigned int idx = writer_idx_for_func(B_FUNC(0));
	test_engine_writers[idx].return_null = 1;
	test_set_block_signal(0, 2);
	B_SIGNAL(0) = 2;
	TEST_CHECK_EQ(g_getcmds_sig(2), -1, "signal renderer failure propagates");
}

/* spec_g_mono_ns / g_ticks_advance P/B: ns conversion and carry. */
static void
test_ticks_and_clock(void)
{
	printf("  [sched 7] monotonic clock / tick carry / long stall clamp     ... ");
	clock_reset(12ULL * NS + 345);
	TEST_CHECK_EQ(g_mono_ns(), 12ULL * NS + 345, "clock converted to ns");
	TEST_CHECK_EQ(test_clock_gettime_calls, 1, "clock read once");

	engine_init();
	g_time = 0;
	g_last_ns = NS;
	g_rem_ns = 0;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		B_SLEEP(i) = 10;
	g_ticks_advance(NS + 500000000ULL);
	TEST_CHECK_EQ(g_time, 0, "sub-second delta increments no whole second");
	TEST_CHECK_EQ(g_rem_ns, 500000000ULL, "sub-second remainder carried");
	TEST_CHECK_EQ(B_SLEEP(0), 10, "sub-second delta does not decrement sleeps");
	g_ticks_advance(2ULL * NS + 700000000ULL);
	TEST_CHECK_EQ(g_time, 1, "one whole second counted");
	TEST_CHECK_EQ(g_rem_ns, 700000000ULL, "remainder preserved after tick");
	TEST_CHECK_EQ(B_SLEEP(0), 9, "countdown decremented by one second");

	engine_init();
	g_time = 0;
	g_last_ns = 0;
	g_rem_ns = 0;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		B_SLEEP(i) = 5;
	g_ticks_advance(100ULL * NS);
	TEST_CHECK_EQ(g_time, 100, "long stall counted exactly");
	TEST_CHECK_EQ(B_SLEEP(0), 0, "long stall clamps countdown to zero");
}

/* spec_g_next_deadline P: deadline uses start-of-tick plus wake_min. */
static void
test_next_deadline(void)
{
	printf("  [sched 8] next_deadline formula and zero-wake boundary        ... ");
	g_last_ns = 10ULL * NS;
	g_rem_ns = 250000000ULL;
	g_wake_min = 2;
	TEST_CHECK_EQ(g_next_deadline(), 12ULL * NS + 750000000ULL,
	              "deadline excludes carried remainder");
	g_wake_min = 0;
	TEST_CHECK_EQ(g_next_deadline(), 10ULL * NS + 750000000ULL,
	              "zero wake still schedules next boundary");
}

/* spec_g_sleep_till P/N: past deadline, full wait, and EINTR. */
static void
test_sleep_till(void)
{
	printf("  [sched 9] sleep_till waits / skips past / returns on EINTR    ... ");
	clock_reset(5ULL * NS);
	TEST_CHECK_EQ(g_sleep_till(4ULL * NS), 0, "past deadline returns immediately");
	TEST_CHECK_EQ(test_pselect_calls, 0, "no sleep for past deadline");

	clock_reset(5ULL * NS);
	TEST_CHECK_EQ(g_sleep_till(5ULL * NS + 500000000ULL), 0,
	              "future deadline is reached");
	TEST_CHECK_EQ(test_pselect_calls, 1, "one pselect for a full wait");
	TEST_CHECK_EQ(test_pselect_last_timeout.tv_sec, 0, "timeout seconds");
	TEST_CHECK_EQ(test_pselect_last_timeout.tv_nsec, 500000000L, "timeout nanoseconds");
	TEST_CHECK_EQ(test_clock_ns, 5ULL * NS + 500000000ULL, "clock advanced to deadline");
	TEST_CHECK(test_pselect_have_mask, "signal mask supplied to pselect");
	TEST_CHECK(memcmp(&test_pselect_last_mask, &sigset_empty, sizeof(sigset_t)) == 0,
	           "empty mask passed to pselect");

	clock_reset(7ULL * NS);
	test_pselect_eintr = 1;
	TEST_CHECK_EQ(g_sleep_till(9ULL * NS), 1, "EINTR returns early");
	TEST_CHECK_EQ(test_clock_ns, 7ULL * NS, "clock not advanced on EINTR");
}

/* spec_g_status_mainloop P/N: tick, signal, restart, and failure paths. */
static void
test_mainloop(void)
{
	printf("  [sched 10] mainloop tick / signal / restart / error           ... ");
	engine_init();
	clock_reset(0);
	TEST_CHECK_EQ(g_status_mainloop(), 0, "tick pass completes");
	TEST_CHECK(test_clock_gettime_calls >= 2, "clock sampled for start and tick");
	TEST_CHECK_EQ(test_x11_change_count, 1, "status published once");
	TEST_CHECK_EQ(test_x11_flush_count, 1, "X connection flushed once");
	TEST_CHECK_EQ(test_x11_change_prop, XA_WM_NAME, "WM_NAME updated");
	TEST_CHECK_EQ(test_x11_change_format, 8, "XA_STRING 8-bit format");
	TEST_CHECK_EQ(test_x11_change_mode, PropModeReplace, "property replaced");
	TEST_CHECK_EQ(g_status_changed, 0, "change count cleared after publish");
	TEST_CHECK_EQ(g_status_changed_len, 0, "length-change count cleared after publish");
	TEST_CHECK(g_sched_ns == g_next_deadline(), "deadline recomputed after pass");

	engine_init();
	g_signal_mask = (sig_atomic_t)(1u << 1);
	TEST_CHECK_EQ(g_status_mainloop(), 0, "signal pass completes");
	TEST_CHECK_EQ(g_signal_mask, 0, "signal mask atomically cleared");
	TEST_CHECK_EQ(test_x11_change_count, 1, "signal-driven status published");

	engine_init();
	B_SLEEP(0) = 99;
	g_signal_mask = (sig_atomic_t)~(sig_atomic_t)0;
	g_restart = 1;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		memset(&test_engine_writers[i], 0, sizeof(test_engine_writers[i]));
	TEST_CHECK_EQ(g_status_mainloop(), 0, "restart pass completes");
	TEST_CHECK_EQ(g_restart, 0, "restart flag cleared");
	TEST_CHECK_EQ(B_SLEEP(0), 0, "b_init reset countdowns on restart");
	TEST_CHECK_EQ(g_wake_min, 0, "b_init reset wake_min on restart");
	TEST_CHECK_EQ(test_x11_change_count, 0, "restart pass publishes nothing");
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		TEST_CHECK_EQ(test_engine_writers[i].calls, 0,
		              "restart skips renderer passes");

	engine_init();
	unsigned int fail_idx = writer_idx_for_func(B_FUNC(0));
	test_engine_writers[fail_idx].return_null = 1;
	TEST_CHECK_EQ(g_status_mainloop(), -1, "tick renderer failure propagates");
}

int
main(void)
{
	printf("dwmblocks-fast scheduler tests\n");
	printf("==============================\n\n");

	test_g_getcmd();
	test_b_init();
	test_g_getcmds_init();
	test_tick_pass();
	test_tick_failures();
	test_signal_pass();
	test_ticks_and_clock();
	test_next_deadline();
	test_sleep_till();
	test_mainloop();

	TEST_REPORT("scheduler");
	return test_nfail ? 1 : 0;
}
