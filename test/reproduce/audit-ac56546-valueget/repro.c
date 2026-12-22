/* Audit repro: value_get() advances by key_len after a failed match and only
 * then searches for the next *key, so a key occurrence starting inside the
 * skipped span is never examined. */
#include <stdio.h>
#include <string.h>

#include "blocks/procfs.h"

static int failures;

static void
check(const char *buf, const char *key, const char *want)
{
	const size_t len = strlen(buf);
	char *got = b_proc_value_get(buf, (unsigned int)len, key, (unsigned int)strlen(key), ':');
	printf("value_get(%s, key=%s) = %s (expected %s)\n",
	       buf, key, got ? "found" : "NULL", want);
	if (got == NULL)
		++failures;
}

int
main(void)
{
	/* Key starts at offset 1: the first probe misses, jumps 12 bytes and
	 * the memchr() scan starts past the real key. */
	check("xMemAvailable: 5\n", "MemAvailable", "found");
	/* Same shape with a shorter key. */
	check("yKey: 7\n", "Key", "found");
	return failures == 0 ? 0 : 1;
}
