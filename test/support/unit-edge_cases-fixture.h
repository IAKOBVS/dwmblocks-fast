/* SPDX-License-Identifier: ISC */
/* Copyright 2025-2026 James Tirta Halim <tirtajames45 at gmail dot com>
 *
 * Edge-case tests that exercise block functions directly.
 *
 * NOTE: The DIE macro calls assert(0) which aborts, so we only
 * test code-paths that succeed.  Error recovery (NULL return)
 * is handled by DIE's abort, which is tested implicitly by the
 * crash tests in the shell runner.
 *
 * Build:
 *   cc -o tests/test-edge-cases-bin tests/test-edge-cases.c \
 *      $(OBJS) $(REQ) $(LDFLAGS)
 */

/* spec_DIE: fatal-error paths are asserted in child processes. */

#define _GNU_SOURCE 1
#include "test-support.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>

#include "blocks/procfs.h"
#include "utils.h"

/* Satisfy extern reference from block object files. */
unsigned int g_time;

/* Block function prototypes */
extern char *b_write_date(char *dst, unsigned int dst_size,
                          const char *unused, unsigned short *interval);
extern char *b_write_time(char *dst, unsigned int dst_size,
                          const char *unused, unsigned short *interval);
extern char *b_write_cpu_usage(char *dst, unsigned int dst_size,
                               const char *unused, unsigned short *interval);
extern char *b_write_ram_usage_percent(char *dst, unsigned int dst_size,
                                       const char *unused, unsigned short *interval);
extern char *b_write_ram_usage_available(char *dst, unsigned int dst_size,
                                         const char *unused, unsigned short *interval);
extern char *b_write_disk_usage_percent(char *dst, unsigned int dst_size,
                                        const char *path, unsigned short *interval);
extern char *b_write_disk_usage_free(char *dst, unsigned int dst_size,
                                     const char *path, unsigned short *interval);
extern unsigned long long b_cpu_energy_diff(unsigned long long curr,
                                            unsigned long long last,
                                            unsigned long long max_range_uj);


#define CHECK(cond, msg) do {                                   \
        if (!(cond)) {                                          \
                fprintf(stderr, "  FAIL  %s:%d: %s\n",          \
                        __FILE__, __LINE__, msg);               \
                ++test_nfail;                                        \
        }                                                       \
} while (0)

/* ------------------------------------------------------------------ */
/*  Test 1 — NULL arg on a block that ignores arg                     */
/* ------------------------------------------------------------------ */


/* ------------------------------------------------------------------ */
/*  Test 2 — empty-string arg on a block that ignores arg             */
/* ------------------------------------------------------------------ */


/* ------------------------------------------------------------------ */
/*  Test 3 — interval modified by block function                      */
/* ------------------------------------------------------------------ */


/* ------------------------------------------------------------------ */
/*  Test 4 — b_write_disk_usage_percent on a valid path               */
/* ------------------------------------------------------------------ */
/* NOTE: block writers are unbounded and require an adequately sized
 * dst (production rows are G_STATUSBLOCKLEN bytes). */


/* ------------------------------------------------------------------ */
/*  Test 5 — consecutive calls to same block produce different output */
/* ------------------------------------------------------------------ */


/* ------------------------------------------------------------------ */
/*  Test 6 — procfs iterator                                          */
/* ------------------------------------------------------------------ */


/* ------------------------------------------------------------------ */
/*  Test 7 — u_strtoull10 must return the full 64-bit value           */
/* ------------------------------------------------------------------ */
/* Regression: u_strtoull10 used to return unsigned int, truncating the
 * RAPL energy_uj counter (max 262143328850 uJ > UINT32_MAX) to 32 bits,
 * producing bogus power readings. */


/* ------------------------------------------------------------------ */
/*  Test 8 — RAPL energy counter wrap must not produce negative power  */
/* ------------------------------------------------------------------ */
/* Regression: b_read_cpu_usage_power computed curr-last in int; when
 * the counter wrapped (max 262143328850 uJ, not a multiple of 2^32),
 * the result could be exactly -1, which the caller treated as an error
 * and aborted with assert(0) at cpu.c:136. */


/* ------------------------------------------------------------------ */
/*  Test 9 — value_get must find keys late in the buffer              */
/* ------------------------------------------------------------------ */
/* Regression: value_get's length bookkeeping over-subtracted the
 * absolute offset each iteration, shrinking the scan window faster
 * than the data and even underflowing into OOB reads for keys late
 * in the buffer. */


/* ------------------------------------------------------------------ */
/*  Test 10 — utils boundary matrix                                   */
/* ------------------------------------------------------------------ */


/* ------------------------------------------------------------------ */
/*  main                                                              */
/* ------------------------------------------------------------------ */

