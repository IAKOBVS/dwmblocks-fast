/* CBMC harness for b_proc_iter_next over a non-NUL-terminated slice.
 *
 * The buffer is malloc(len) with len nondeterministic (1..MAXLEN), so
 * --bounds-check treats the logical slice as the object bound: any read past
 * buf + len is flagged, which a fixed-size array would hide.
 *
 * Checks the documented contract (blocks/procfs.h spec_b_proc_iter_next,
 * implementation blocks/procfs.c:340-387):
 *  - returned key/val slices stay inside the input buffer;
 *  - key + key_len <= val (the delimiter lies between them);
 *  - leading/trailing space, tab and CR are trimmed from both;
 *  - iter->pos is monotonic, never past iter->end, and the iterator
 *    terminates (every produced line consumes at least its delimiter).
 *
 * Result: UNVERIFIED - no verdict yet. MAXLEN 10 / --unwind 12 exceeded a
 * 10-minute run; the MAXLEN 4 / --unwind 6 rerun was killed with its session.
 * Resume with:
 *   cbmc --unwind 6 --bounds-check --pointer-check proofs/cbmc/proc_iter_harness.c
 * Do not cite this harness as evidence until it prints a verdict.
 */
#include <assert.h>
#include <stdlib.h>
#include <string.h>

/* CBMC builtins (provided by the verifier, declared for editors). */
int nondet_int(void);
void __CPROVER_assume(_Bool cond);

/* CBMC 6.11 has no body for memchr; an unconstrained memchr makes every
 * counterexample spurious, so provide an exact model. */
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

#define MAXLEN 4

static int
is_blank(char c)
{
	return c == ' ' || c == '\t' || c == '\r';
}

int
main(void)
{
	unsigned int len;
	__CPROVER_assume(len >= 1 && len <= MAXLEN);
	char *buf = malloc(len);
	for (unsigned int i = 0; i < len; i++)
		buf[i] = (char)nondet_int();
	int delimiter = nondet_int();
	__CPROVER_assume(delimiter >= 0 && delimiter <= 255);

	struct b_proc_iter iter = { .pos = buf, .end = buf + len };
	const char *pos_prev = iter.pos;

	for (unsigned int call = 0; call <= MAXLEN + 1; call++) {
		const char *key, *val;
		unsigned int key_len, val_len;
		int r = b_proc_iter_next(&iter, &key, &key_len, &val, &val_len, delimiter);

		assert(iter.pos >= pos_prev);
		assert(iter.pos <= iter.end);
		pos_prev = iter.pos;

		if (r == 0) {
			assert(iter.pos == iter.end);
			break;
		}

		assert(key >= buf && key <= buf + len);
		assert(val >= buf && val <= buf + len);
		assert(key_len <= len && val_len <= len);
		assert(key + key_len <= buf + len);
		assert(val + val_len <= buf + len);
		assert(key + key_len <= val);
		if (key_len > 0) {
			assert(!is_blank(key[0]));
			assert(!is_blank(key[key_len - 1]));
		}
		if (val_len > 0) {
			assert(!is_blank(val[0]));
			assert(!is_blank(val[val_len - 1]));
		}
	}

	/* After MAXLEN + 1 calls the iterator must be exhausted: every
	 * produced line consumes at least one byte (its delimiter). */
	assert(iter.pos == iter.end);

	free(buf);
	return 0;
}
