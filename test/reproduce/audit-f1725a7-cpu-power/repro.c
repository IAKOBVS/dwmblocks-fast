/* Audit repro: a failed RAPL energy read returns -1 from
 * b_read_cpu_usage_power(), but b_write_cpu_usage_power() has no error check
 * and routes -1 through u_utoa_le3_p(), whose contract is n <= 999. */
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

unsigned int g_time;

/* Stub for the temp-block dependency not under test. */
char *b_write_tempfd(char *dst, unsigned int dst_size, int fd, unsigned short *interval);
char *
b_write_tempfd(char *dst, unsigned int dst_size, int fd, unsigned short *interval)
{
	(void)dst_size;
	(void)fd;
	(void)interval;
	return dst;
}

#include "blocks/cpu.c"

int
main(void)
{
	/* A valid-looking but closed fd makes pread() fail with EBADF, the
	 * same path taken when a RAPL sensor disappears at runtime. */
	const int fd = open("/dev/null", O_RDONLY);
	close(fd);
	fd_cpu_usage_power = fd;
	char buf[32] = "";
	char *end = b_write_cpu_usage_power(buf, sizeof(buf), NULL, NULL);
	if (end == NULL) {
		printf("end=NULL (error path returns NULL)\n");
		return 0;
	}
	printf("end=%td buf=%.*s\n", end - buf, (int)(end - buf), buf);
	return 0;
}
