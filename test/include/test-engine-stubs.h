/* SPDX-License-Identifier: ISC */
/* Deterministic block writers for engine tests.  Include AFTER
 * dwmblocks-fast.c so g_blocks and G_STATUSBLOCKLEN are visible. */

#ifndef TEST_ENGINE_STUBS_H
#define TEST_ENGINE_STUBS_H 1

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct test_engine_writer {
	int calls;
	int return_null;
	/* 1: return one past the row (dst + dst_size); -1: before it. */
	int return_bad;
	unsigned int seen_size;
	const char *seen_arg;
	unsigned short rewrite;
	char text[8];
};

static struct test_engine_writer test_engine_writers[LEN(g_blocks)];

static char *
test_engine_write(unsigned int idx, char *dst, unsigned int dst_size,
                  const char *arg, unsigned short *interval)
{
	struct test_engine_writer *w = &test_engine_writers[idx];
	++w->calls;
	w->seen_size = dst_size;
	w->seen_arg = arg;
	if (w->return_null)
		return NULL;
	if (w->return_bad == 1)
		return dst + dst_size;
	if (w->return_bad == -1)
		/* Integer round-trip, not pointer arithmetic: the engine check
		 * compares (uintptr_t) values, and `dst - 1` would form an
		 * out-of-bounds pointer (UB). */
		return (char *)((uintptr_t)dst - 1);
	char *p = dst;
	for (const char *s = w->text; *s; ++s)
		*p++ = *s;
	*p = '\0';
	if (w->rewrite)
		*interval = w->rewrite;
	return p;
}

#define TEST_ENGINE_STUB(name, idx)                                           \
	char *name(char *dst, unsigned int dst_size,                              \
	           const char *arg, unsigned short *interval)                     \
	{                                                                          \
		return test_engine_write((idx), dst, dst_size, arg, interval);        \
	}

TEST_ENGINE_STUB(b_write_webcam_on, 0)
TEST_ENGINE_STUB(b_write_obs_on, 1)
TEST_ENGINE_STUB(b_write_obs_recording, 2)
TEST_ENGINE_STUB(b_write_mic_vol, 3)
TEST_ENGINE_STUB(b_write_date, 4)
TEST_ENGINE_STUB(b_write_disk_usage_percent, 5)
TEST_ENGINE_STUB(b_write_disk_usage_free, 6)
TEST_ENGINE_STUB(b_write_disk_usage_percent_2, 7)
TEST_ENGINE_STUB(b_write_disk_usage_free_2, 8)
TEST_ENGINE_STUB(b_write_ram_usage_percent, 9)
TEST_ENGINE_STUB(b_write_ram_usage_available, 10)
TEST_ENGINE_STUB(b_write_cpu_temp, 11)
TEST_ENGINE_STUB(b_write_cpu_usage, 12)
TEST_ENGINE_STUB(b_write_cpu_usage_power, 13)
TEST_ENGINE_STUB(b_write_gpu_temp, 14)
TEST_ENGINE_STUB(b_write_speaker_vol, 15)
TEST_ENGINE_STUB(b_write_time, 16)

static char *(*const test_engine_funcs[LEN(g_blocks)])(char *, unsigned int,
                                                       const char *, unsigned short *) = {
	b_write_webcam_on,
	b_write_obs_on,
	b_write_obs_recording,
	b_write_mic_vol,
	b_write_date,
	b_write_disk_usage_percent,
	b_write_disk_usage_free,
	b_write_disk_usage_percent_2,
	b_write_disk_usage_free_2,
	b_write_ram_usage_percent,
	b_write_ram_usage_available,
	b_write_cpu_temp,
	b_write_cpu_usage,
	b_write_cpu_usage_power,
	b_write_gpu_temp,
	b_write_speaker_vol,
	b_write_time,
};

static g_block_ty test_engine_orig_blocks[LEN(g_blocks)];
static int test_engine_have_snapshot;

static ATTR_MAYBE_UNUSED void
test_set_block_signal(unsigned int idx, unsigned char signal)
{
	struct mutable_g_block {
		char *(*func)(char *, unsigned int, const char *, unsigned short *);
		const char *arg;
		const char *pad_left;
		const char *pad_right;
		unsigned short interval;
		unsigned char signal;
		unsigned char internal_tostatus_idx;
	} copy;

	memcpy(&copy, &g_blocks[idx], sizeof(copy));
	copy.signal = signal;
	memcpy(&g_blocks[idx], &copy, sizeof(copy));
}

static void
test_engine_reset(void)
{
	if (!test_engine_have_snapshot) {
		memcpy(test_engine_orig_blocks, g_blocks, sizeof(g_blocks));
		test_engine_have_snapshot = 1;
	}
	memcpy(g_blocks, test_engine_orig_blocks, sizeof(g_blocks));
	memset(test_engine_writers, 0, sizeof(test_engine_writers));
	memset(g_statusblocks, 0, sizeof(g_statusblocks));
	memset(b_statusblocks_len, 0, sizeof(b_statusblocks_len));
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		g_blocks[i].func = test_engine_funcs[i % LEN(test_engine_funcs)];
		g_blocks[i].arg = NULL;
		g_blocks[i].pad_left = "";
		g_blocks[i].pad_right = "";
		g_blocks[i].interval = 2;
		g_blocks[i].internal_tostatus_idx = i;
		snprintf(test_engine_writers[i].text,
		         sizeof(test_engine_writers[i].text), "b%u", i);
	}
	g_status_changed = 0;
	g_status_changed_len = 0;
	g_status_start_idx = (unsigned int)-1;
	g_signal_mask = 0;
	g_restart = 0;
	g_status_str_len = 0;
	g_status_str[0] = '\0';
	g_wake_min = 0;
	errno = 0;
}

#endif /* TEST_ENGINE_STUBS_H */
