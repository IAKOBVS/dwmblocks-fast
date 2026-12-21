/* F1 reproduction: b_temp_format() on a 3-byte pread ending in '\n'.
 *
 * b_temp_format(dst, 3) strips the newline (read_sz = 2) and then subtracts
 * the three millidegree digits (read_sz = -1): it writes dst[-1] = '\0' and
 * returns dst - 1.  The caller computes `tmp_len = tmp_e - tmp` as an
 * unsigned int, so the end pointer becomes 0xFFFFFFFF (~4 GiB) and the
 * following u_stpcpy_len() copies out of bounds.
 *
 * Build (from the repo root):
 *   cc -std=gnu11 -O1 -g -fno-omit-frame-pointer -fsanitize=address \
 *      -I. -I test/include test/reproduce/F1/repro.c -o /tmp/opencode/dwmblocks-repro/F1
 *
 * Run:
 *   /tmp/opencode/dwmblocks-repro/F1          # dst[-1] write (ASan trace)
 *   /tmp/opencode/dwmblocks-repro/F1 copy     # ~4 GiB length drives OOB copy
 */
#define _GNU_SOURCE 1
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* A 3-byte sensor read "45\n" (45000 millidegrees would be "45000\n", but the
 * read was short).  b_write_tempfd_internal() does not validate the size. */
static ssize_t
repro_pread(int fd, void *buf, size_t n, off_t off)
{
	(void)fd;
	(void)n;
	(void)off;
	memcpy(buf, "45\n", 3);
	return 3;
}

#define pread repro_pread
#include "blocks/temp.c"
#undef pread

int
main(int argc, char **argv)
{
	/* Phase 1: dst is interior to an array so dst[-1] is valid memory.
	 * The canary shows the out-of-row write, and the pointer difference
	 * shows the length the engine would use. */
	char arena[16];
	memset(arena, 'X', sizeof(arena));
	char *dst = arena + 1;
	char *end = b_write_tempfd_internal(dst, (unsigned int)(sizeof(arena) - 1), 0);
	printf("phase 1: arena[0] canary = 0x%02x (was 'X')\n",
	       (unsigned char)arena[0]);
	printf("phase 1: end - dst = %td  =>  (unsigned)(end - dst) = %u (0x%08x)\n",
	       end - dst, (unsigned)(end - dst), (unsigned)(end - dst));

	if (argc > 1 && strcmp(argv[1], "copy") == 0) {
		/* What g_internal_getcmds() does with the returned pointer:
		 * unsigned int tmp_len = tmp_e - tmp; u_stpcpy_len(row, tmp, tmp_len). */
		char row[32];
		const unsigned int tmp_len = (unsigned int)(end - dst);
		printf("phase 2: copying %u bytes into a 32-byte row...\n", tmp_len);
		fflush(stdout);
		u_stpcpy_len(row, dst, tmp_len);
		printf("phase 2: survived (unexpected)\n");
	} else {
		/* Phase 2: a real 8-byte row makes dst[-1] a stack underflow. */
		char buf[8];
		printf("phase 2: calling b_write_tempfd_internal(buf[8])...\n");
		fflush(stdout);
		b_write_tempfd_internal(buf, (unsigned int)sizeof(buf), 0);
		printf("phase 2: survived (unexpected)\n");
	}
	return 0;
}
