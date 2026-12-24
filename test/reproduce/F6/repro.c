/* F6 reproduction: a renderer returning exactly 32 bytes.
 *
 * G_STATUSBLOCKLEN is 32 (dwmblocks-fast.c:149) and g_statusblocks rows are
 * exactly 32 bytes (dwmblocks-fast.c:366).  g_internal_getcmds() trusts the
 * renderer's end pointer (dwmblocks-fast.c:996-1007):
 *     const unsigned int tmp_len = tmp_e - tmp;   // 32
 *     u_stpcpy_len(g_statusblocks[sti], tmp, tmp_len);
 * u_stpcpy_len() copies tmp_len bytes and then writes a NUL terminator at
 * dst[tmp_len] - index 32, one past the row.  For the last row that is past
 * the whole array (ASan global-buffer-overflow); for any other row it
 * silently clobbers the first byte of the next row.
 *
 * Build (from the repo root, sanitizer objects already produced by
 * `make asan-ubsan`):
 *   cc -std=gnu11 -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined \
 *      -I. -Ilib/binaryfs -I test/include test/reproduce/F6/repro.c \
 *      test/build/asan-ubsan/blocks/*.o -o /tmp/opencode/dwmblocks-repro/F6 \
 *      -lasound -lX11 -L/opt/cuda/lib64 -lnvidia-ml
 *
 * Run:
 *   /tmp/opencode/dwmblocks-repro/F6
 */
#define DIE_ASSERT_DISABLED 1
#define _GNU_SOURCE 1
#include <stdio.h>
#include <string.h>

#define main production_main
#include "dwmblocks-fast.c"
#undef main

/* Well-behaved in every respect except that it fills the whole row and
 * returns dst + dst_len, i.e. it returns exactly 32 bytes and no NUL. */
static char *
repro_full_row(char *dst, unsigned int dst_len, const char *arg,
               unsigned short *interval)
{
	(void)arg;
	(void)interval;
	memset(dst, 'R', dst_len);
	return dst + dst_len;
}

int
main(void)
{
	const unsigned int last = LEN(g_blocks) - 1;

	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		b_sleeps[i] = 1;
		b_intervals[i] = 2;
		b_tostatus_idxs[i] = (unsigned char)i;
	}
	/* Run only block 0, and map it to the last print row so the extra NUL
	 * lands past g_statusblocks[][]. */
	b_blocks[0].func = repro_full_row;
	b_blocks[0].arg = NULL;
	b_tostatus_idxs[0] = (unsigned char)last;
	b_sleeps[0] = 0;
	b_intervals[0] = 1;

	g_status_changed = 0;
	g_status_changed_len = 0;
	g_status_start_idx = (unsigned int)-1;
	printf("sizeof(g_statusblocks[0]) = %zu\n", sizeof(g_statusblocks[0]));
	printf("calling g_internal_getcmds with a 32-byte renderer...\n");
	fflush(stdout);
	const int ret = g_internal_getcmds(0, 0);
	printf("g_internal_getcmds returned %d, B_STATUSBLOCKS_LEN(%u) = %u\n",
	       ret, last, (unsigned int)B_STATUSBLOCKS_LEN(last));
	return 0;
}
