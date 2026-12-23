/* SPDX-License-Identifier: ISC */
/* tests/test-bench-contract.c — contract checks for benchmark helpers.
 *
 * Include the benchmark translation unit with main() renamed so its helpers
 * can be tested without running the long timing loop.
 *
 * Build: cc -O2 -o tests/test-bench-contract-bin tests/test-bench-contract.c
 */

#define _POSIX_C_SOURCE 199309L
#include "test-support.h"

#define main bench_main
#include "bench-blocks.c"
#undef main

/* Standalone make target (no runner header): define the counter that
 * test-support.h declares. */
int test_nfail;

static void
test_profiles(void)
{
	printf("  [bench 1] deterministic interval/signal profiles           ... ");
	for (unsigned int i = 0; i < 64; ++i) {
		TEST_CHECK_EQ(iv_of(i), iv_of(i % 14), "interval profile repeats");
		TEST_CHECK_EQ(sig_of(i), sig_of(i % 14), "signal profile repeats");
	}
	TEST_CHECK_EQ(iv_of(0), 2, "first interval");
	TEST_CHECK_EQ(sig_of(3), 1, "fourth signal");
	printf("PASS (%d failures)\n", test_nfail);
}

static void
test_comparators(void)
{
	printf("  [bench 2] comparator and median contracts                 ... ");
	double a = 1.0, b = 2.0;
	TEST_CHECK(cmp_u(&a, &b) < 0, "ascending doubles");
	TEST_CHECK(cmp_u(&b, &a) > 0, "descending doubles");
	TEST_CHECK_EQ(cmp_u(&a, &a), 0, "equal doubles");

	aos_ty lo = { .interval = 2, .signal = 0 };
	aos_ty hi = { .interval = 30, .signal = 0 };
	aos_ty tie = { .interval = 30, .signal = 1 };
	TEST_CHECK(cmp_blk(&lo, &hi) < 0, "interval ordering");
	TEST_CHECK(cmp_blk(&hi, &tie) < 0, "signal tie break");

	double odd[3] = { 3.0, 1.0, 2.0 };
	TEST_CHECK_EQ(median(odd, 3), 2.0, "odd median");
	double even[4] = { 4.0, 1.0, 3.0, 2.0 };
	TEST_CHECK_EQ(median(even, 4), 3.0, "even upper median");
	TEST_CHECK_EQ(even[0], 1.0, "median sorts input in place");
	printf("PASS (%d failures)\n", test_nfail);
}

static void
test_dispatch(void)
{
	printf("  [bench 3] dispatch helpers advance sink and sleeps        ... ");
	aos_ty aos[2] = {
		{ .func = g_stubs[0], .arg = NULL, .interval = 2, .sleep = 0, .idx = 0 },
		{ .func = g_stubs[1], .arg = NULL, .interval = 4, .sleep = 0, .idx = 1 },
	};
	sink = 0;
	run_aos(aos, 2, 1);
	TEST_CHECK(sink > 0, "aos dispatch advanced sink");
	TEST_CHECK_EQ(aos[0].sleep, 29, "aos sleep counter from stub");
	TEST_CHECK_EQ(aos[1].sleep, 89, "aos sleep counter from stub");

	fn_ty f[2] = { g_stubs[0], g_stubs[1] };
	const char *arg[2] = { NULL, NULL };
	unsigned short sleep_arr[2] = { 0, 0 };
	unsigned short itv[2] = { 2, 4 };
	unsigned char idx[2] = { 0, 1 };
	sink = 0;
	run_soa(f, arg, sleep_arr, itv, idx, 2, 1);
	TEST_CHECK(sink > 0, "soa dispatch advanced sink");
	TEST_CHECK_EQ(sleep_arr[0], 29, "soa sleep counter from stub");
	TEST_CHECK_EQ(sleep_arr[1], 89, "soa sleep counter from stub");

	sink = 0;
	unsigned short itv_mod[2] = { 1, 2 };
	run_soa_mod(f, arg, itv_mod, idx, 2, 2);
	TEST_CHECK(sink > 0, "modulo dispatch advanced sink");
	TEST_CHECK_EQ(itv_mod[0], 1, "modulo dispatch leaves interval untouched");
	TEST_CHECK_EQ(itv_mod[1], 2, "modulo dispatch leaves interval untouched");

	sink = 0;
	unsigned int next[2] = { 0, 0 };
	unsigned short itv_next[2] = { 2, 4 };
	run_soa_next(f, arg, next, itv_next, idx, 2, 1);
	TEST_CHECK(sink > 0, "next-fire dispatch advanced sink");
	TEST_CHECK_EQ(next[0], 30, "next-fire deadline matches sleep-counter period");
	TEST_CHECK_EQ(next[1], 90, "next-fire deadline matches sleep-counter period");
	TEST_CHECK_EQ(itv_next[0], 2, "next-fire leaves interval untouched");
	TEST_CHECK_EQ(itv_next[1], 4, "next-fire leaves interval untouched");
	run_soa_next(f, arg, next, itv_next, idx, 2, 1);
	TEST_CHECK_EQ(next[0], 30, "next-fire skips until its deadline");
	run_soa_next(f, arg, next, itv_next, idx, 0, 1);
	TEST_CHECK_EQ(next[0], 30, "zero-row next-fire is inert");

	unsigned short slp_c[2] = { 0, 0 };
	unsigned short itv_c[2] = { 2, 4 };
	unsigned short lens_c[2] = { 0, 0 };
	unsigned int changed_c = 0;
	char rows_c[2 * ROWLEN];
	run_soa_compose(f, arg, slp_c, itv_c, idx, rows_c, lens_c, &changed_c, 2, 1);
	TEST_CHECK_EQ(lens_c[0], 2, "compose caches stub row length");
	TEST_CHECK_EQ(lens_c[1], 7, "compose caches stub row length");
	TEST_CHECK_EQ(changed_c, 2, "compose counts first-pass changes");
	run_soa_compose(f, arg, slp_c, itv_c, idx, rows_c, lens_c, &changed_c, 2, 1);
	TEST_CHECK_EQ(changed_c, 2, "compose suppresses identical rows");

	sink = 0;
	run_aos(aos, 0, 1);
	run_soa(f, arg, sleep_arr, itv, idx, 0, 1);
	run_soa_mod(f, arg, itv_mod, idx, 0, 1);
	TEST_CHECK_EQ(sink, 0, "zero-row dispatch is inert");

	unsigned long long t0 = (unsigned long long)now_ns();
	unsigned long long t1 = (unsigned long long)now_ns();
	TEST_CHECK(t1 >= t0, "monotonic clock is non-decreasing");
	printf("PASS (%d failures)\n", test_nfail);
}

int
main(void)
{
	printf("dwmblocks-fast benchmark contract tests\n");
	printf("=======================================\n\n");

	test_profiles();
	test_comparators();
	test_dispatch();

	TEST_REPORT("bench-contract");
	return test_nfail ? 1 : 0;
}
