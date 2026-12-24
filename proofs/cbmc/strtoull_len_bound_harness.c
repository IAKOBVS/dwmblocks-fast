/* CBMC harness for the N3 safe bound: u_strtoull10_len's accumulator
 * (n * 10 + digit, utils.h:253) cannot overflow on a digit-only slice of at
 * most 19 digits, and can at 20. Run with --unsigned-overflow-check and
 * MAXLEN 19 vs 20:
 *
 *   cbmc --unwind 22 --unsigned-overflow-check strtoull_len_bound_harness.c
 *   cbmc --unwind 22 --unsigned-overflow-check -DMAXLEN=20 \
 *        strtoull_len_bound_harness.c
 *
 * Results at HEAD 5cf8e48 (CBMC 6.11.0):
 *   MAXLEN 19: u_strtoull10_len.overflow.{1,2,3} SUCCESS; the single failure
 *     is u_isdigit.overflow.1 - the deliberate unsigned wrap in
 *     `(unsigned)c - '0'` (utils.h:182), not the accumulator.
 *   MAXLEN 20: u_strtoull10_len.overflow.{1,2,3} FAILURE - the formal N3
 *     counterexample (e.g. 18446744073709551616 wraps to 0).
 *
 * Why 19 is the exact bound: the largest 19-digit value is 10^19 - 1 <
 * 2^64 - 1, while 2^64 is a 20-digit value. The proof is a bounded
 * exhaustive check over every digit-only slice up to MAXLEN; --unwind 22
 * covers the <= 20-iteration scan plus the assumption loop.
 */
#include <assert.h>
#include <string.h>

#include "cprover_stubs.h"
#include "../../utils.h"

#ifndef MAXLEN
#	define MAXLEN 19
#endif

int main(void)
{
	char buf[MAXLEN + 1];
	unsigned int len;
	__CPROVER_assume(len >= 1 && len <= MAXLEN);
	__CPROVER_assume(buf[len] == '\0');
	for (unsigned int i = 0; i < len; ++i)
		__CPROVER_assume(u_isdigit(buf[i]));

	const char *end = NULL;
	(void)u_strtoull10_len(buf, buf + len, &end);
	__CPROVER_assert(end == buf + len, "consumes the whole digit slice");
	return 0;
}
