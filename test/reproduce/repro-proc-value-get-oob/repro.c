/* Repro: b_proc_value_get() can return a pointer past the end of the slice.
 *
 * The space-skip loop is bounded by procfs_buf_len - key_len (a count measured
 * from the buffer start) instead of end - value, so a late key followed by a
 * non-space run walks past the end of the buffer and reads out of bounds.
 */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "blocks/procfs.h"

int
main(void)
{
	/* Key "K" at offset 8 of an 18-byte slice, delimiter ':', no space after
	 * it. The buffer is not NUL-terminated: every byte is a valid buffer
	 * byte. */
	static const char src[] = "12345678K:abcdefgh";
	const unsigned int len = (unsigned int)sizeof(src) - 1;
	char *buf = malloc(len);
	if (!buf)
		return 2;
	memcpy(buf, src, len);
	char *got = b_proc_value_get(buf, len, "K", 1, ':');
	printf("b_proc_value_get -> %s (offset %td, slice len %u)\n",
	       got ? "non-NULL" : "NULL", got ? got - buf : (ptrdiff_t)-1, len);
	free(buf);
	return 0;
}
