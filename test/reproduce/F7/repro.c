/* F7 reproduction: /proc/meminfo with "MemTotal: 0 kB".
 *
 * b_read_ram_usage_percent() computes
 *   percent = 100 - (int)((long double)avail / (long double)total * 100)
 * with total == 0: the division is +inf, the float-to-int cast is UB
 * (UBSan float-cast-overflow), and `100 - INT_MIN` overflows (UBSan
 * signed-integer-overflow).  The resulting percent is negative and is then
 * cast to unsigned int in b_write_ram_usage_percent() -> u_utoa_le3_p(),
 * whose contract is n <= 999.
 *
 * Build (from the repo root):
 *   cc -std=gnu11 -O1 -g -fsanitize=undefined -fno-sanitize-recover=all \
 *      -I. test/reproduce/F7/repro.c -o /tmp/opencode/dwmblocks-repro/F7
 *
 * Run:
 *   UBSAN_OPTIONS=print_stacktrace=1 /tmp/opencode/dwmblocks-repro/F7
 */
#define _GNU_SOURCE 1
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static const char repro_meminfo[] =
    "MemTotal:            0 kB\n"
    "MemAvailable:     1234 kB\n";

static int
repro_open(const char *path, int flags, ...)
{
	(void)path;
	(void)flags;
	return 42;
}

static ssize_t
repro_pread(int fd, void *buf, size_t n, off_t off)
{
	(void)fd;
	(void)off;
	size_t len = strlen(repro_meminfo);
	if (len > n)
		len = n;
	memcpy(buf, repro_meminfo, len);
	return (ssize_t)len;
}

#define open repro_open
#define pread repro_pread
#include "blocks/procfs.c"
#include "blocks/ram.c"
#undef open
#undef pread

unsigned int g_time;

int
main(void)
{
	g_time = 1;
	b_meminfo_time = 0;
	const int percent = b_read_ram_usage_percent();
	printf("b_read_ram_usage_percent() = %d\n", percent);
	printf("(unsigned int)percent      = %u\n", (unsigned int)percent);
	return 0;
}
