/* Audit repro: b_read_ram_usage_available() searches sizeof(b_meminfo) bytes
 * instead of the b_meminfo_sz bytes actually read, so stale tail bytes from an
 * earlier, longer snapshot are still parsed. */
#include <stdio.h>
#include <string.h>

unsigned int g_time = 7;

#include "blocks/ram.c"

int
main(void)
{
	/* Valid region is 4 bytes; the rest of the static buffer still holds an
	 * older snapshot (a short read leaves the tail untouched). */
	memcpy(b_meminfo, "MemAvailable: 4242 kB\n", 22);
	b_meminfo_sz = 4;
	b_meminfo_time = g_time; /* skip the read for this call */
	const unsigned long long avail = b_read_ram_usage_available();
	printf("avail=%llu bytes (valid bytes=%u)\n", avail, b_meminfo_sz);
	return 0;
}
