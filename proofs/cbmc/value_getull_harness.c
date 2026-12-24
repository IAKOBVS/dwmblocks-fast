/* CBMC harness for b_proc_value_getull over a non-NUL-terminated slice.
 *
 * Same malloc(len) shape as value_get_harness.c. getull has its own
 * length-guarded space skip (blocks/procfs.c:135-136), but it starts from
 * the pointer returned by b_proc_value_get, which may already be past the
 * slice.
 *
 * Result (CBMC 6.11.0):
 *   - b_proc_value_get.pointer_dereference.5 (:99) FAILS - the inherited
 *     overrun.
 *   - b_proc_value_getull.pointer_arithmetic.5 (:135) FAILS - `val < end`
 *     compares an already out-of-bounds pointer (UB even though the branch
 *     is not taken when val > end).
 *   - u_strtoull10_len.pointer_arithmetic.5 (:252) FAILS - same, `pp < ep`.
 * The parser's digit loop itself never reads past `end`.
 */
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "cprover_stubs.h"

void *
memchr(const void *s, int c, size_t n)
{
	const unsigned char *p = (const unsigned char *)s;
	for (size_t i = 0; i < n; i++)
		if (p[i] == (unsigned char)c)
			return (void *)(p + i);
	return NULL;
}

#include "../../blocks/procfs.c"

#define BUFMAX 6
#define KEYMAX 3

int main(void)
{
	unsigned int len;
	__CPROVER_assume(len >= 1 && len <= BUFMAX);
	char *buf = malloc(len);
	__CPROVER_assume(buf != NULL);
	__CPROVER_havoc_object(buf);

	unsigned int key_len;
	__CPROVER_assume(key_len >= 1 && key_len <= KEYMAX);
	char key[KEYMAX];
	__CPROVER_havoc_object(key);

	int delimiter, space;

	unsigned long long r = b_proc_value_getull(buf, len, key, key_len, delimiter, space);
	(void)r;
	free(buf);
	return 0;
}
