/* SPDX-License-Identifier: ISC */
/* Multi-target libFuzzer harness for dwmblocks-fast.
 *
 * Targets (selected by the first input byte):
 *   0: u_strtoull10 / u_atoull10 / u_strtoull10_len
 *   1: procfs key/value iterator and key lookups
 *   2: b_temp_format
 *   3: g_status_get single-change fast path
 *
 * The production translation units are included so their static helpers
 * (b_temp_format, value_get, g_status_get) are reachable, exactly like the
 * unit fixtures under test/support/.
 *
 * Build and run: test/fuzz/run.sh (see test/fuzz/README.md).
 */
#define _GNU_SOURCE 1
#define DIE_ASSERT_DISABLED 1

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "config.h"
#include "blocks/procfs.c"
#include "blocks/temp.c"

#define main production_main
#include "dwmblocks-fast.c"
#undef main

#ifdef FUZZ_SOFT_CHECKS
/* Bounded campaigns in run.sh count contract violations instead of aborting,
 * so known production defects keep being reported without ending the run. */
static unsigned long fuzz_violations;

__attribute__((destructor)) static void
fuzz_report(void)
{
	if (fuzz_violations)
		fprintf(stderr, "fuzz contract violations: %lu\n", fuzz_violations);
}

static void
fuzz_check(int cond)
{
	if (!cond)
		++fuzz_violations;
}
#else
static void
fuzz_check(int cond)
{
	if (!cond)
		__builtin_trap();
}
#endif

/* selector 0: fixed-width decimal parsers (test_parse.c vectors). */
static void
fuzz_parse(const uint8_t *d, size_t n)
{
	char buf[256];
	const size_t m = n < sizeof(buf) - 1 ? n : sizeof(buf) - 1;
	if (m)
		memcpy(buf, d, m);
	buf[m] = '\0';

	const char *end = buf;
	(void)u_strtoull10(buf, &end);
	fuzz_check(end >= buf && end <= buf + m);
	(void)u_strtoull10(buf, NULL);
	(void)u_atoull10(buf);

	const size_t bound = m ? d[0] % (m + 1) : 0;
	end = buf;
	(void)u_strtoull10_len(buf, buf + bound, &end);
	fuzz_check(end >= buf && end <= buf + bound);
	(void)u_strtoull10_len(buf, buf + bound, NULL);
}

/* selector 1: procfs line iterator and key lookup (test_iterator.c,
 * test_value_get.c vectors). */
static void
fuzz_procfs(const uint8_t *d, size_t n)
{
	char buf[512];
	const size_t m = n < sizeof(buf) ? n : sizeof(buf);
	if (m)
		memcpy(buf, d, m);
	const int delim = m ? d[0] : ':';

	struct b_proc_iter it;
	b_proc_iter_init(&it, buf, (unsigned int)m);
	const char *key, *val;
	unsigned int key_len, val_len;
	unsigned int pairs = 0;
	while (b_proc_iter_next(&it, &key, &key_len, &val, &val_len, delim)) {
		fuzz_check(key >= buf && key + key_len <= buf + m);
		fuzz_check(val >= buf && val + val_len <= buf + m);
		if (++pairs > 512)
			break;
	}

	if (m) {
		const unsigned int off = d[0] % m;
		const unsigned int avail = (unsigned int)m - off;
		const unsigned int klen = 1 + d[0] % (avail < 8 ? avail : 8);
		char *got = b_proc_value_get(buf, (unsigned int)m, buf + off, klen, delim);
		fuzz_check(got == NULL || (got >= buf && got <= buf + m));
		(void)b_proc_value_getull(buf, (unsigned int)m, buf + off, klen, delim, ' ');
	}
}

/* selector 2: millidegree formatting (test_b_write_temp.c vectors). */
static void
fuzz_temp(const uint8_t *d, size_t n)
{
	char dst[64];
	const size_t m = n < 32 ? n : 32;
	if (m)
		memcpy(dst, d, m);
	const int read_sz = m ? (int)(d[0] % (m + 1)) : 0;
	char *end = b_temp_format(dst, read_sz);
	fuzz_check(end >= dst && end < dst + sizeof(dst));
}

static void
status_reset(void)
{
	memset(g_statusblocks, 0, sizeof(g_statusblocks));
	memset(b_statusblocks_len, 0, sizeof(b_statusblocks_len));
	memset(g_status_idx, 0, sizeof(g_status_idx));
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		b_tostatus_idxs[i] = (unsigned char)i;
		B_PAD_LEFT(i) = "";
		B_PAD_RIGHT(i) = "";
	}
	g_status_str[0] = '\0';
	g_status_str_len = 0;
	g_status_start_idx = 0;
	g_status_changed = 0;
	g_status_changed_len = 0;
}

/* selector 3: g_status_get fast path (test_status_get_fast.c vectors). */
static void
fuzz_status(const uint8_t *d, size_t n)
{
	status_reset();
	const unsigned int rows = n ? 1 + d[0] % 4 : 1;
	for (unsigned int i = 0; i < rows; ++i) {
		const unsigned int len = n > 1 ? d[(i + 1) % n] % 9 : 1;
		memset(g_statusblocks[i], (int)('a' + (int)i), len);
		B_STATUSBLOCKS_LEN(i) = (unsigned char)len;
		B_PAD_LEFT(i) = (i % 2) ? "<" : "";
		B_PAD_RIGHT(i) = (i % 2) ? ">" : "";
	}

	g_status_start_idx = 0;
	g_status_changed = 2;
	g_status_changed_len = 0;
	char *end = g_status_get(g_status_str);
	fuzz_check(end >= g_status_str && end < g_status_str + G_STATUSLEN);
	g_status_str_len = (unsigned int)(end - g_status_str);

	const unsigned int row = n ? d[0] % rows : 0;
	const int row_has_text = B_STATUSBLOCKS_LEN(row) != 0;
	if (row_has_text)
		g_statusblocks[row][0] = (char)('A' + (n ? d[0] % 26 : 0));
	g_status_start_idx = row;
	g_status_changed = 1;
	g_status_changed_len = 0;
	char *fast_end = g_status_get(g_status_str);
	if (row_has_text)
		fuzz_check(fast_end == g_status_str + g_status_str_len);
	else
		fuzz_check(fast_end >= g_status_str && fast_end < g_status_str + G_STATUSLEN);

	g_status_start_idx = n ? d[0] % rows : 0;
	g_status_changed = 1;
	g_status_changed_len = 1;
	end = g_status_get(g_status_str);
	fuzz_check(end >= g_status_str && end < g_status_str + G_STATUSLEN);
}

int
LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size == 0)
		return 0;
	const uint8_t sel = data[0];
	const uint8_t *d = data + 1;
	const size_t n = size - 1;
	switch (sel % 4) {
	case 0:
		fuzz_parse(d, n);
		break;
	case 1:
		fuzz_procfs(d, n);
		break;
	case 2:
		fuzz_temp(d, n);
		break;
	default:
		fuzz_status(d, n);
		break;
	}
	return 0;
}

/* gcov build only: replay corpus files through the entry point. */
#ifdef FUZZ_COVERAGE_DRIVER
int
main(int argc, char **argv)
{
	uint8_t buf[4096];
	for (int i = 1; i < argc; ++i) {
		FILE *f = fopen(argv[i], "rb");
		if (!f)
			continue;
		const size_t n = fread(buf, 1, sizeof(buf), f);
		fclose(f);
		LLVMFuzzerTestOneInput(buf, n);
	}
	return 0;
}
#endif
