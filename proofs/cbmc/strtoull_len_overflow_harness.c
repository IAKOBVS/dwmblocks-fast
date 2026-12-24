/* CBMC harness for the parser divergence between u_strtoull10 and
 * u_strtoull10_len on decimal overflow (utils.h:204 and :247).
 *
 * u_strtoull10 saturates at ULLONG_MAX when a digit would overflow
 * (utils.h:217-220); u_strtoull10_len multiplies without a check and wraps
 * modulo 2^64 (utils.h:253). Both are documented as parsing plain decimal
 * digits, so on a digit-only slice they must agree on the value, and the
 * length-bounded one must not silently turn a huge reading into a small one
 * (callers use it for procfs values such as MemTotal).
 *
 * Inputs: a digit-only slice of length 1..MAXLEN, NUL-terminated one byte
 * past the slice so the unbounded parser sees exactly the same digits.
 *
 * Expected result (CBMC 6.11.0):
 *   - "both parsers consume the whole digit slice": SUCCESS
 *   - "saturating and length-bounded parsers agree": FAILS - the
 *     counterexample is any slice whose value exceeds ULLONG_MAX, e.g. the
 *     20-digit 18446744073709551616: u_strtoull10 returns ULLONG_MAX,
 *     u_strtoull10_len returns 0.
 *
 * The fix plan (utils.h:253, apply the same saturation check as utils.h:217)
 * can be re-proved exhaustively once it lands; the equivalence proof of the
 * patched parser is a much larger SAT instance than the counterexample
 * search here and is out of scope for this bounded harness.
 */
#include <assert.h>
#include <string.h>

#include "cprover_stubs.h"
#include "../../utils.h"

#define MAXLEN 20

int main(void)
{
	char buf[MAXLEN + 1];
	unsigned int len;
	__CPROVER_assume(len >= 1 && len <= MAXLEN);
	__CPROVER_assume(buf[len] == '\0');
	for (unsigned int i = 0; i < len; ++i)
		__CPROVER_assume(u_isdigit(buf[i]));

	const char *end1 = NULL;
	const char *end2 = NULL;
	const unsigned long long a = u_strtoull10(buf, &end1);
	const unsigned long long b = u_strtoull10_len(buf, buf + len, &end2);

	__CPROVER_assert(end1 == buf + len && end2 == buf + len,
	                 "both parsers consume the whole digit slice");
	__CPROVER_assert(a == b, "saturating and length-bounded parsers agree");
	return 0;
}
