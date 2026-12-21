/* SPDX-License-Identifier: ISC */
/* Copyright 2025-2026 James Tirta Halim <tirtajames45 at gmail dot com>
 *
 * Engine tests: interval/signal sort, tostatus permutation integrity,
 * OBS ordering constraint, and status-string construction.
 *
 * Includes the production translation unit directly to reach statics;
 * its main() is renamed out of the way.
 *
 * Build:
 *   cc -o tests/test-status-bin tests/test-status.c $(OBJS) $(REQ) $(LDFLAGS)
 */

/* Spec contracts exercised here:
 * spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN
 * spec_G_STATUSLEN spec_compare_interval_and_signal spec_g_status_str
 * spec_g_status_str_len spec_g_statusblocks
 */

#define DIE_ASSERT_DISABLED 1
#define TEST 1
#define _GNU_SOURCE 1
#include "test-support.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define main production_main
#include "dwmblocks-fast.c"
#undef main


#define CHECK(cond, msg) do {                                   \
        if (!(cond)) {                                          \
                fprintf(stderr, "  FAIL  %s:%d: %s\n",          \
                        __FILE__, __LINE__, msg);               \
                ++test_nfail;                                        \
        }                                                       \
} while (0)




