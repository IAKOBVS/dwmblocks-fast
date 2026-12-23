/* CBMC harness: concrete N3 witness and fix-model check.
 *
 * The 20-digit string 2^64 = "18446744073709551616" is the smallest decimal
 * value that does not fit in 64 bits. Before the fix (utils.h):
 *   u_strtoull10     saturates -> ULLONG_MAX  (:217-220)
 *   u_strtoull10_len wraps    -> 0            (:253)
 * The fixed model applies the same saturation check inside the
 * length-bounded loop and is checked to return the saturated value on the
 * same input.
 *
 * All inputs are concrete, so CBMC discharges every goal by evaluation;
 * this pins the exact counterexample that the nondeterministic harness
 * (strtoull_len_overflow_harness.c) finds existentially.
 *
 * Expected (CBMC 6.11.0): VERIFICATION SUCCESSFUL both before the fix (the
 * wrap is pinned by the third assert) and after it (the third assert is
 * flipped to the saturating value together with the fix).
 */
#include <assert.h>
#include <string.h>

#include "../../utils.h"

static unsigned long long
u_strtoull10_len_fixed_model(const char *p, const char *end)
{
	unsigned long long n = 0;
	const unsigned char *pp = (const unsigned char *)p;
	const unsigned char *const ep = (const unsigned char *)end;
	while (pp < ep && u_isdigit(*pp)) {
		const unsigned int digit = (unsigned int)(*pp++ - '0');
		if (n > ((unsigned long long)-1 - digit) / 10)
			n = (unsigned long long)-1;
		else
			n = n * 10 + digit;
	}
	return n;
}

int main(void)
{
	static const char two64[] = "18446744073709551616"; /* 2^64 */
	static const char max64[] = "18446744073709551615"; /* 2^64 - 1 */
	const char *end = NULL;

	/* The saturated value: both parsers agree on the overflowing input. */
	assert(u_strtoull10(two64, &end) == (unsigned long long)-1);
	assert(end == two64 + sizeof two64 - 1);
	assert(u_strtoull10_len(two64, two64 + sizeof two64 - 1, &end) ==
	       (unsigned long long)-1);
	assert(end == two64 + sizeof two64 - 1);

	/* The fix model saturates on the same input. */
	assert(u_strtoull10_len_fixed_model(two64, two64 + sizeof two64 - 1) ==
	       (unsigned long long)-1);

	/* Largest representable value: both parsers agree exactly. */
	assert(u_strtoull10(max64, &end) == (unsigned long long)-1);
	assert(u_strtoull10_len(max64, max64 + sizeof max64 - 1, &end) ==
	       (unsigned long long)-1);
	return 0;
}
