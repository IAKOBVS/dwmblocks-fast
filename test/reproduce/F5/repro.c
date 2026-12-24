/* F5 reproduction: g_status_idx[] offsets truncate at 256.
 *
 * dwmblocks-fast.c:761 declares
 *     static unsigned char g_status_idx[LEN(g_blocks)];
 * and g_status_get() caches byte offsets into it (slow path) and reuses them
 * (fast path).  Any offset >= 256 wraps modulo 256, so the single-row fast
 * path memcpy()s to the wrong position and silently corrupts the status
 * string.  G_STATUSLEN is far larger than 256, so this is reachable with
 * ordinary long pad/row combinations.
 *
 * Build (from the repo root, sanitizer objects already produced by
 * `make asan-ubsan`):
 *   cc -std=gnu11 -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined \
 *      -I. -Ilib/binaryfs -I test/include test/reproduce/F5/repro.c \
 *      test/build/asan-ubsan/blocks/*.o -o /tmp/opencode/dwmblocks-repro/F5 \
 *      -lasound -lX11 -L/opt/cuda/lib64 -lnvidia-ml
 *
 * Run:
 *   /tmp/opencode/dwmblocks-repro/F5
 */
#define DIE_ASSERT_DISABLED 1
#define _GNU_SOURCE 1
#include <stdio.h>
#include <string.h>

#define main production_main
#include "dwmblocks-fast.c"
#undef main

int
main(void)
{
	const unsigned int n = LEN(g_statusblocks);

	for (unsigned int i = 0; i < n; ++i) {
		B_PAD_LEFT(i) = "";
		B_PAD_RIGHT(i) = "";
		B_STATUSBLOCKS_LEN(i) = 0;
	}
	/* Nine full 32-byte rows: row 8 starts at byte offset 256. */
	for (unsigned int i = 0; i < 9; ++i) {
		memset(g_statusblocks[i], 'A' + (int)i, G_STATUSBLOCKLEN);
		B_STATUSBLOCKS_LEN(i) = G_STATUSBLOCKLEN;
	}

	/* Slow path builds the offset cache. */
	g_status_changed_len = 0;
	g_status_changed = 2;
	g_status_start_idx = 0;
	char *end = g_status_get(g_status_str);
	g_status_str_len = (unsigned int)(end - g_status_str);
	printf("row 8 true offset = %u, cached g_status_idx[8] = %u\n",
	       8 * G_STATUSBLOCKLEN, (unsigned int)g_status_idx[8]);

	/* Expected result: only row 8 changes. */
	char expected[G_STATUSLEN];
	memcpy(expected, g_status_str, sizeof(expected));
	memset(expected + 8 * G_STATUSBLOCKLEN, 'Z', G_STATUSBLOCKLEN);

	/* Fast path: exactly one changed row, same length, cached offset. */
	memset(g_statusblocks[8], 'Z', G_STATUSBLOCKLEN);
	g_status_changed = 1;
	g_status_changed_len = 0;
	g_status_start_idx = 8;
	end = g_status_get(g_status_str);
	(void)end;

	printf("fast path wrote at offset %u instead of %u\n",
	       (unsigned int)g_status_idx[8], 8 * G_STATUSBLOCKLEN);
	printf("g_status_str[0]   = '%c' (expected 'A')\n", g_status_str[0]);
	printf("g_status_str[256] = '%c' (expected 'Z')\n", g_status_str[256]);

	int mismatch = 0;
	for (unsigned int i = 0; i < G_STATUSLEN; ++i) {
		if (expected[i] == g_status_str[i])
			continue;
		if (!mismatch)
			printf("first mismatch at %u: got 0x%02x want 0x%02x\n",
			       i, (unsigned char)g_status_str[i],
			       (unsigned char)expected[i]);
		mismatch = 1;
	}
	printf("status string corrupted: %s\n", mismatch ? "yes" : "no");
	return 0;
}
