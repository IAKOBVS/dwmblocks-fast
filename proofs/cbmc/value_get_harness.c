/* CBMC harness for b_proc_value_get over a non-NUL-terminated slice.
 *
 * The buffer is malloc(len) with len nondeterministic, so CBMC's
 * --bounds-check sees the *logical slice* as the object bound: a read past
 * procfs_buf + procfs_buf_len is flagged, which a fixed BUFMAX array would
 * hide.
 *
 * Result (CBMC 6.11.0): b_proc_value_get.pointer_dereference.5 at
 * blocks/procfs.c:99 FAILS - the "skip space" loop counts down
 * (procfs_buf_len - key_len) instead of (end - value), so when the key
 * match starts at offset o > 0 it reads up to o bytes past the slice.
 */
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "cprover_stubs.h"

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

#define BUFMAX 8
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

	int delimiter;

	char *v = b_proc_value_get(buf, len, key, key_len, delimiter);
	const char *end = buf + len;
	if (v != NULL)
		__CPROVER_assert(v >= buf && v <= end, "value_get result within slice");
	free(buf);
	return 0;
}
