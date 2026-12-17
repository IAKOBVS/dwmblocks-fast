/* Spec contracts: spec_DIE */
static int case_test_cpu_energy_wrap_test_edge_cases_test_cpu_energy_wrap(void){
	printf("  [edge 8] b_cpu_energy_diff across RAPL wrap            ... ");
	const unsigned long long max_range = 262143328850ULL;

	/* normal: counter increased */
	const unsigned long long d1 = b_cpu_energy_diff(100000150000ULL, 100000000000ULL, max_range);
	CHECK(d1 == 150000ULL, "normal delta wrong");

	/* wrap: last near max, curr just past 0 */
	const unsigned long long last_wrap = 262143300000ULL;
	const unsigned long long d2 = b_cpu_energy_diff(30000000ULL, last_wrap, max_range);
	CHECK(d2 == 30000000ULL + (max_range - last_wrap), "wrap delta wrong");
	/* naive u64 subtraction would be 2^64 - last + curr (huge); must stay small */
	CHECK(d2 < 1000000000ULL, "wrap delta must stay small and positive");

	/* no negative, no crash-inducing -1: power over 2 s must be >= 0 */
	const int watts = (int)((double)d2 / (2.0 * 1000000.0));
	CHECK(watts >= 0, "power must never be negative");

	/* delta must never exceed the counter range */
	const unsigned long long d3 = b_cpu_energy_diff(5, max_range - 5, max_range);
	CHECK(d3 > 0 && d3 <= max_range, "wrap delta must be positive and <= max range");

	/* equal snapshots */
	CHECK(b_cpu_energy_diff(123, 123, max_range) == 0, "equal values -> 0");

	if (d1 == 150000ULL && d2 == 30000000ULL + (max_range - last_wrap) && watts >= 0)
		printf("PASS (wrap delta=%llu uJ, %d W)\n", d2, watts);
	else
		printf("FAIL\n");
	return 0;
}
