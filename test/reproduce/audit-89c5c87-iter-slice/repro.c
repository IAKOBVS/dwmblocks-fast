/* Audit repro: b_proc_iter_next() returns length-delimited slices, but
 * b_read_ram_usage_percent() feeds them to u_atoull10(), whose contract
 * requires a NUL-terminated string. The parse runs past the slice end. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "blocks/procfs.h"
#include "utils.h"

int
main(void)
{
	/* Exactly-sized heap buffer, no terminator: like a length-delimited
	 * procfs buffer whose last line has no trailing '\n'. */
	char *buf = malloc(5);
	if (buf == NULL)
		return 2;
	memcpy(buf, "A: 12", 5);

	struct b_proc_iter iter;
	b_proc_iter_init(&iter, buf, 5);
	const char *key, *val;
	unsigned int key_len, val_len;
	if (b_proc_iter_next(&iter, &key, &key_len, &val, &val_len, ':') != 1)
		return 2;
	printf("key=%.*s val=%.*s\n", (int)key_len, key, (int)val_len, val);
	/* Same call shape as blocks/ram.c:194/199. ASan reports the read past
	 * the 5-byte allocation inside u_strtoull10(). */
	const unsigned long long n = u_atoull10(val);
	printf("u_atoull10(slice)=%llu\n", n);
	free(buf);
	return 0;
}
