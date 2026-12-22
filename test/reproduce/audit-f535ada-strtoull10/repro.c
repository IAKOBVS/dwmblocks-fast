/* Audit repro: u_strtoull10's documented contract (utils.h:185-212) says it
 * accepts optional leading whitespace and '+'/'-' and saturates at ULLONG_MAX.
 * The implementation only consumes digits and wraps on overflow. */
#include <limits.h>
#include <stdio.h>

#include "utils.h"

static int failures;

static void
check(const char *in, unsigned long long expected)
{
	const char *end = NULL;
	const unsigned long long got = u_strtoull10(in, &end);
	printf("u_strtoull10(\"%s\") = %llu (contract: %llu)\n", in, got, expected);
	if (got != expected)
		++failures;
}

int
main(void)
{
	check(" 42", 42);                  /* leading whitespace */
	check("+42", 42);                  /* leading plus */
	check("-42", 0);                   /* negative maps to 0 */
	check("18446744073709551616", ULLONG_MAX); /* saturation */
	return failures == 0 ? 0 : 1;
}
