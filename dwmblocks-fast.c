/* SPDX-License-Identifier: ISC */
/* Copyright 2020 torrinfail
 * Copyright 2025-2026 James Tirta Halim <tirtajames45 at gmail dot com>
 * This file is part of dwmblocks-fast, derived from dwmblocks with
 * modifications.
 *
 * Permission to use, copy, modify, and/or distribute this software
 * for any purpose with or without fee is hereby granted, provided that
 * the above copyright notice and this permission notice appear in all
 * copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL
 * WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE
 * AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR
 * CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM
 * LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT,
 * NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE. */

/* Must be at the top. */
#include "config.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <stdlib.h>
#include <assert.h>
#include <fcntl.h>
#include <stdint.h>
#include <time.h>
#include <sys/select.h>

/**
 * @anchor spec_HAVE_RT_SIGNALS
 * @brief Compile-time flag for POSIX realtime signal support.
 *
 * @pre N/A (macro).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; selects g_handler_sig_dummy installation and G_SIGNAL_MAX/SIGMINUS definitions.
 * @par Threading and Reentrancy:
 *   Immutable compile-time configuration.
 * @note Defined only when `_POSIX_REALTIME_SIGNALS > 0`.
 */

#if defined _POSIX_REALTIME_SIGNALS && (_POSIX_REALTIME_SIGNALS > 0)
#	define HAVE_RT_SIGNALS 1
#endif

/* Maximum user signal number.
 * Must accommodate all SIG_* defines in config.h. */
#ifdef HAVE_RT_SIGNALS
/**
 * @anchor spec_G_SIGNAL_MAX
 * @brief Maximum user signal index accepted by b_init/g_init_signals/g_status_mainloop/g_handler_sig.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note `SIGRTMAX - SIGRTMIN` with HAVE_RT_SIGNALS, otherwise 31; config `SIG_*` must fit.
 */

#	define G_SIGNAL_MAX ((int)SIGRTMAX - (int)SIGRTMIN)
#else
#	define G_SIGNAL_MAX 31
#endif

#ifdef USE_X11
#	include <X11/Xlib.h>
#	include <X11/Xatom.h>
#endif

#include "blocks.h"
#include "macros.h"
#include "utils.h"
#include "path.h"

#include "dwmblocks-fast.h"
/**
 * @anchor spec_g_time
 * @brief Coarse seconds counter used as a cache generation by disk and RAM blocks.
 *
 * @details Advanced only by g_ticks_advance; read by b_read_statvfs and b_meminfo_read.
 * @pre N/A (global object).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by g_ticks_advance; read by disk/RAM cache helpers.
 * @par Threading and Reentrancy:
 *   Main-loop state; no synchronization; handlers do not touch it.
 * @note Zero-initialized; `unsigned int` wraps after roughly 136 years. The
 *       extern declaration in `dwmblocks-fast.h` is the same entity, not a
 *       second contract.
 */

unsigned int g_time;

#ifdef HAVE_RT_SIGNALS
/**
 * @anchor spec_SIGMINUS
 * @brief Base signal number for user signal index conversion.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note `SIGRTMIN` with HAVE_RT_SIGNALS, else `SIGUSR1 - 1`; index 0 is reserved and ignored.
 */

#	define SIGMINUS (SIGRTMIN)
#else
#	define SIGMINUS (SIGUSR1 - 1)
#endif

/**
 * @anchor spec_G_STATUSBLOCKLEN
 * @brief Canonical byte capacity of one rendered block row.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note Value 32; passed as `dst_len` by g_getcmd and used by b_init for pad validation.
 */

#define G_STATUSBLOCKLEN 32
/* Length of pad_left and pad_right < sizeof(g_statusblocks[0]). */
/**
 * @anchor spec_G_STATUSLEN
 * @brief Compile-time byte size of the composed status buffer.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note Uses `sizeof(g_statusblocks)` twice to over-provision; the final +1
 *       covers g_status_write_stdout's newline.
 */

#define G_STATUSLEN (S_LEN(G_STATUS_PAD_LEFT) + (sizeof(g_statusblocks)) + sizeof(g_statusblocks) + S_LEN(G_STATUS_PAD_RIGHT) + 1)

/**
 * @anchor spec_g_write_ty
 * @brief Destination selector enum for published status text.
 *
 * @details `G_WRITE_STATUSBAR = 0` selects g_status_write_x11; `G_WRITE_STDOUT` selects g_status_write_stdout.
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A (compile-time type).
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable type; no runtime state or synchronization.
 * @note Defined in the .c file, not the public header; g_write_dst is its only instance.
 */

typedef enum {
	G_WRITE_STATUSBAR = 0,
	G_WRITE_STDOUT
} g_write_ty;

/**
 * @anchor spec_b_sleeps
 * @brief Per-block countdown in seconds, indexed by sorted scheduler index.
 *
 * @details Decremented by g_ticks_advance, reloaded by g_internal_getcmds, and rewritten directly by
 *          render callbacks through g_getcmd's interval pointer.
 * @pre N/A (global array).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Mutated by b_init/g_internal_getcmds/g_ticks_advance and by block writers.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Unsigned short; clamped to zero on large elapsed times; interval 65535
 *       reloads as 65534 for signal-only blocks.
 */

static unsigned short b_sleeps[LEN(g_blocks)];
/* Smallest countdown across all blocks, maintained by whichever pass
 * touched the countdowns last (getcmds / getcmds_sig / b_init), so
 * the mainloop never rescans b_sleeps[] to schedule its sleep. */
/**
 * @anchor spec_g_wake_min
 * @brief Minimum countdown across all blocks, used to schedule g_sleep_till's sleep.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_init/g_internal_getcmds; read by g_next_deadline.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Recomputed on signal passes too; initialized to 0 by b_init so the first
 *       deadline is immediate.
 */

static unsigned int g_wake_min;
/**
 * @anchor spec_b_blocks
 * @brief Parallel array of render callbacks and opaque arguments.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_init; read via B_FUNC/B_ARG in g_internal_getcmds.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note `arg` may be NULL or a heap pointer installed by g_paths_sysfs_resolve; NULL `func` is
 *       rejected by b_init.
 */

static struct {
	char *(*func)(char *, unsigned int, const char *, unsigned short *);
	const char *arg;
} b_blocks[LEN(g_blocks)];
/**
 * @anchor spec_b_intervals
 * @brief Configured interval copy in seconds for each scheduler entry.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_init; read by g_internal_getcmds.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Signal-only blocks hold 65535 after g_getcmds_init; callback-rewritten intervals
 *       update only `b_sleeps`, not this array.
 */

static unsigned short b_intervals[LEN(g_blocks)];

/**
 * @anchor spec_b_tostatus_idxs
 * @brief Permutation from sorted scheduler index to original print index.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_init; read via B_TOSTATUS.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Must fit in unsigned char; g_blocks must stay within 32 entries.
 */

static unsigned char b_tostatus_idxs[LEN(g_blocks)];
/* G_STATUSBLOCKLEN fits in an unsigned char. */
/**
 * @anchor spec_b_statusblocks_len
 * @brief Rendered text length for each print index.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by g_internal_getcmds; read by g_internal_getcmds and g_status_get via B_STATUSBLOCKS_LEN.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Drives per-block change detection and g_status_get's layout; values above 32
 *       indicate a misbehaving block writer.
 */

static unsigned char b_statusblocks_len[LEN(g_blocks)];
/**
 * @anchor spec_b_statuses
 * @brief Pad strings for each print index.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_init; read by g_status_get via B_PAD_LEFT/B_PAD_RIGHT.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Indexed by `B_TOSTATUS(i)`, not by scheduler index; pad pointers are
 *       borrowed from `g_blocks[]` for process lifetime.
 */

static struct {
	const char *pad_left;
	const char *pad_right;
} b_statuses[LEN(g_blocks)];
/**
 * @anchor spec_b_signals
 * @brief User signal index for each scheduler entry.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_init; read by g_internal_getcmds and g_init_signals via B_SIGNAL.
 * @par Threading and Reentrancy:
 *   Main-loop/startup state; no locking.
 * @note 0 denotes timer-only; values above G_SIGNAL_MAX are rejected by b_init.
 */

static unsigned char b_signals[LEN(g_blocks)];

/**
 * @anchor spec_g_statusblocks
 * @brief Matrix of last rendered text for each print index.
 *
 * @details 32 bytes per row (G_STATUSBLOCKLEN); written with u_stpcpy_len and compared with memcmp.
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by g_internal_getcmds; read by g_internal_getcmds/g_status_get.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Rows are NUL-terminated by u_stpcpy_len; bytes past the terminator are stale and
 *       never compared.
 */

static char g_statusblocks[LEN(g_blocks)][G_STATUSBLOCKLEN];
/**
 * @anchor spec_g_status_str
 * @brief Single composed status buffer published to X11 or stdout.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by g_getcmds_init, g_status_get and g_status_write_stdout (newline).
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Sized by G_STATUSLEN; statically zero-initialized so g_getcmds_init's memcpy leaves a NUL.
 */

static char g_status_str[G_STATUSLEN];
/**
 * @anchor spec_g_status_str_len
 * @brief Length of the last published status, excluding the newline.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by g_status_write; read by g_status_get's fast path.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Valid only when g_status_get's single-change fast path is taken.
 */

static unsigned int g_status_str_len;

/**
 * @anchor spec_B_FUNC
 * @brief Lvalue accessor for a block's render callback.
 *
 * @pre N/A (macro); index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_blocks[idx].func`; assignment through it writes the array.
 * @par Threading and Reentrancy:
 *   No synchronization; main-loop context only.
 * @note Written by b_init, read by g_internal_getcmds.
 */

#define B_FUNC(idx) (b_blocks[(idx)].func)
/**
 * @anchor spec_B_ARG
 * @brief Lvalue accessor for a block's opaque argument.
 *
 * @pre N/A (macro); index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_blocks[idx].arg`; may be assigned by b_init.
 * @par Threading and Reentrancy:
 *   Main-loop context only; no synchronization.
 * @note The pointer may be NULL, a string literal, or a malloc'd sysfs path.
 */

#define B_ARG(idx)  (b_blocks[(idx)].arg)

/**
 * @anchor spec_B_PAD_LEFT
 * @brief Lvalue accessor for a block's left pad string, indexed by print index.
 *
 * @pre N/A (macro); print index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_statuses[idx].pad_left`; assignment writes the array.
 * @par Threading and Reentrancy:
 *   Main-loop context only; no synchronization.
 * @note Unlike most B_* macros this uses the print index from B_TOSTATUS; read by g_status_get.
 */

#define B_PAD_LEFT(idx)  (b_statuses[(idx)].pad_left)
/**
 * @anchor spec_B_PAD_RIGHT
 * @brief Lvalue accessor for a block's right pad string, indexed by print index.
 *
 * @pre N/A (macro); print index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_statuses[idx].pad_right`; assignment writes the array.
 * @par Threading and Reentrancy:
 *   Main-loop context only; no synchronization.
 * @note Pads are validated for total length by b_init; read by g_status_get.
 */

#define B_PAD_RIGHT(idx) (b_statuses[(idx)].pad_right)

/**
 * @anchor spec_B_SLEEP
 * @brief Lvalue accessor for a block's countdown.
 *
 * @pre N/A (macro); scheduler index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_sleeps[idx]`; frequently assigned by b_init/g_internal_getcmds/g_ticks_advance and blocks.
 * @par Threading and Reentrancy:
 *   Main-loop context only; no synchronization.
 * @note The folded `left` value in g_internal_getcmds is read through this macro.
 */

#define B_SLEEP(idx)            (b_sleeps[(idx)])
/**
 * @anchor spec_B_INTERVAL
 * @brief Lvalue accessor for a block's configured interval.
 *
 * @pre N/A (macro); scheduler index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_intervals[idx]`; written by b_init, read by g_internal_getcmds.
 * @par Threading and Reentrancy:
 *   Main-loop context only; no synchronization.
 * @note Callback rewrites go to B_SLEEP, not here.
 */

#define B_INTERVAL(idx)         (b_intervals[(idx)])
/**
 * @anchor spec_B_TOSTATUS
 * @brief Lvalue accessor for the scheduler-to-print index permutation.
 *
 * @pre N/A (macro); scheduler index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_tostatus_idxs[idx]`; written by b_init, read by b_init/g_internal_getcmds.
 * @par Threading and Reentrancy:
 *   Main-loop context only; no synchronization.
 * @note Preserves g_blocks's original layout after g_getcmds_init's qsort.
 */

#define B_TOSTATUS(idx)         (b_tostatus_idxs[(idx)])
/**
 * @anchor spec_B_STATUSBLOCKS_LEN
 * @brief Lvalue accessor for a rendered row's byte length.
 *
 * @pre N/A (macro); print index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_statusblocks_len[idx]`; written by g_internal_getcmds, read by g_internal_getcmds/g_status_get.
 * @par Threading and Reentrancy:
 *   Main-loop context only; no synchronization.
 * @note Must remain <= G_STATUSBLOCKLEN.
 */

#define B_STATUSBLOCKS_LEN(idx) (b_statusblocks_len[(idx)])
/**
 * @anchor spec_B_SIGNAL
 * @brief Lvalue accessor for a block's user signal index.
 *
 * @pre N/A (macro); scheduler index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_signals[idx]`; written by b_init, read by g_internal_getcmds/g_init_signals.
 * @par Threading and Reentrancy:
 *   Main-loop/startup context only; no synchronization.
 * @note 0 means timer-only; upper bound is G_SIGNAL_MAX.
 */

#define B_SIGNAL(idx)           (b_signals[(idx)])

#if HAVE_RT_SIGNALS
static void
g_handler_sig_dummy(int num);
#endif
static int
g_getcmds(void);
static int
g_getcmds_sig(unsigned int signal);
static int
g_init_signals(void);
static void
g_handler_sig(int signum);
static char *
g_status_get(char *str);
static int
g_status_write(char *status);
static int
g_status_mainloop(void);
static void
g_handler_term(int signum);
static void
g_handler_restart(int signum);
#ifdef USE_X11
static int
g_init_x11(void);

/**
 * @anchor spec_g_dpy
 * @brief Open X display pointer used for status publication.
 *
 * @pre N/A (`USE_X11` build).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by g_init_x11; read by g_status_write_x11/g_status_cleanup.
 * @par Threading and Reentrancy:
 *   Main-loop only; Xlib connection is not protected for concurrent use.
 * @note NULL before g_init_x11; absent in non-X11 builds.
 */

static Display *g_dpy;
/**
 * @anchor spec_g_screen
 * @brief Default X screen number cached during initialization.
 *
 * @pre N/A (`USE_X11` build).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written and read by g_init_x11.
 * @par Threading and Reentrancy:
 *   Main-loop/startup only.
 * @note Used only to obtain g_win_root.
 */

static int g_screen;
/**
 * @anchor spec_g_win_root
 * @brief Root window of the default screen, target of WM_NAME updates.
 *
 * @pre N/A (`USE_X11` build).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by g_init_x11; read by g_status_write_x11.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Absent in non-X11 builds.
 */

static Window g_win_root;
/**
 * @anchor spec_g_write_dst
 * @brief Selected output destination for published status text.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by main in X11 builds; read by g_status_write.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Mutable G_WRITE_STATUSBAR under USE_X11, G_WRITE_STDOUT otherwise;
 *       main may still assign it when `-p` is given in either build.
 */

static g_write_ty g_write_dst = G_WRITE_STATUSBAR;
#else
static g_write_ty g_write_dst = G_WRITE_STDOUT;
#endif
/**
 * @anchor spec_g_signal_mask
 * @brief Atomic bitmask of pending user signals.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   ORed by g_handler_sig, saturated by g_handler_restart, read-and-cleared by g_status_mainloop.
 * @par Threading and Reentrancy:
 *   Explicit handler/main-loop handoff using `__sync_fetch_and_and` on a
 *   `volatile sig_atomic_t`.
 * @note Bit 0 is unused; width limits high user signal numbers on narrow
 *       `sig_atomic_t` platforms.
 */

static volatile sig_atomic_t g_signal_mask;
/**
 * @anchor spec_g_restart
 * @brief Flag requesting a scheduler reinitialization on the next pass.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Set by g_handler_restart; cleared by g_status_mainloop before calling b_init.
 * @par Threading and Reentrancy:
 *   Signal-handler/main-loop handoff via `volatile sig_atomic_t`.
 * @note Multiple SIGHUPs coalesce into one reinit; restart wins over pending bits.
 */

static volatile sig_atomic_t g_restart;
/**
 * @anchor spec_g_status_changed
 * @brief Count of blocks whose text changed in the current pass.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Incremented by g_internal_getcmds; read by g_status_get/g_status_mainloop; cleared by g_status_write.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note 0 suppresses publishing; values other than 1 force g_status_get's slow path.
 */

static int g_status_changed;
/**
 * @anchor spec_g_status_changed_len
 * @brief Count of length changes observed in the current pass.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Incremented by g_internal_getcmds; read by g_status_get; cleared by g_status_write.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Per-block suppression uses a local flag, so unchanged blocks are not
 *       copied merely because this global is nonzero.
 */

static int g_status_changed_len;
/**
 * @anchor spec_g_status_start_idx
 * @brief Earliest print index changed in the current pass.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Lowered by g_internal_getcmds; read and reset to `UINT_MAX` by g_status_get.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note g_status_get is called only when g_status_changed is nonzero, so a valid index is available.
 */

static unsigned int g_status_start_idx;
/**
 * @anchor spec_g_status_idx
 * @brief Cached byte offsets of print blocks within `g_status_str`.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Rebuilt by g_status_get's slow path; reused by its fast path.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Offsets are relative to the position after the left pad; a length
 *       change always forces a full rebuild.
 */

static unsigned int g_status_idx[LEN(g_blocks)];

/**
 * @anchor spec_sigset_rt
 * @brief Signal set blocked in the main thread during normal execution.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Initialized by g_init_signals; read by g_sig_block.
 * @par Threading and Reentrancy:
 *   Static process-wide set, read-only after initialization.
 * @note Contains all RT signals when HAVE_RT_SIGNALS is enabled plus configured block signals.
 */

static sigset_t sigset_rt;
/**
 * @anchor spec_sigset_empty
 * @brief Empty signal mask passed to `pselect` in g_sleep_till.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Initialized by g_init_signals; read by g_sleep_till.
 * @par Threading and Reentrancy:
 *   Static, read-only after initialization.
 * @note Empty means all signals are unblocked only while the wait is in progress.
 */

static sigset_t sigset_empty;

/* Run command or execute C function. */
/**
 * @anchor spec_g_getcmd
 * @brief Invoke a block renderer with the canonical 32-byte row buffer size.
 *
 * @pre `func` is non-NULL; `dst` has room for one status row; `interval` is writable.
 * @param dst Destination scratch buffer for one rendered block.
 * @param func Block render callback to invoke.
 * @param arg Opaque argument forwarded unchanged to `func`.
 * @param interval In/out countdown pointer forwarded to `func`, which may rewrite it.
 * @return Exactly the callback's return value (end pointer, or NULL on failure).
 * @post No wrapper state changes; buffer and `*interval` are as written by `func`.
 *
 * @par Side Effects:
 *   Only those of the invoked callback.
 * @par Threading and Reentrancy:
 *   Pure adapter; use from the single main loop; no locking or handler use.
 * @note The size passed to `func` is always `sizeof(g_statusblocks[0])`; callers
 *       must validate `func` and buffer capacity (G_STATUSBLOCKLEN, b_init).
 */

static ATTR_INLINE char *
g_getcmd(char *dst, char *(*func)(char *dst, unsigned int dst_len, const char *arg, unsigned short *interval), const char *arg, unsigned short *interval)
{
	return func(dst, sizeof(g_statusblocks[0]), arg, interval);
}

/**
 * @anchor spec_compare_interval_and_signal
 * @brief qsort comparator for `g_block_ty` by interval, then signal.
 *
 * @pre `a` and `b` point to live `g_block_ty` objects for the call duration.
 * @param a First qsort element.
 * @param b Second qsort element.
 * @return 1 if `a` follows `b`, -1 if `a` precedes `b`, 0 when both keys tie.
 * @post Neither object is modified; ordering is conveyed by the return value.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant; safe from any thread with valid inputs.
 * @note Used by g_getcmds_init; equal keys return 0, so original print order is preserved by
 *       `internal_tostatus_idx` rather than by sort stability.
 */

int
compare_interval_and_signal(const void *a, const void *b)
{
	const g_block_ty *p = (const g_block_ty *)a;
	const g_block_ty *q = (const g_block_ty *)b;
	if (p->interval > q->interval)
		return 1;
	if (p->interval < q->interval)
		return -1;
	if (p->signal > q->signal)
		return 1;
	if (p->signal < q->signal)
		return -1;
	return 0;
}

/**
 * @anchor spec_b_init
 * @brief Validate `g_blocks[]` and populate the scheduler's parallel arrays.
 *
 * @pre g_getcmds_init has assigned `internal_tostatus_idx` and remapped zero intervals.
 * @post On 0, all `b_*` arrays mirror `g_blocks[]`, every countdown is 0 and
 *       `g_wake_min == 0`; on -1, DIE has printed/asserted.
 *
 * @par Side Effects:
 *   Writes all parallel arrays and `g_wake_min`; may print to stderr and assert.
 * @par Threading and Reentrancy:
 *   Main-loop init and SIGHUP-restart context only; no locking.
 * @note Rejects pad sums above G_STATUSBLOCKLEN, NULL callbacks, and signals above G_SIGNAL_MAX;
 *       re-running after restart does not re-sort or re-run g_getcmds_init.
 * @return 0 on success; -1 after DIE on a validation failure.
 * @param void No parameters.
 */

static int
b_init(void)
{
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		/* Check too long padding. */
		const size_t pad_len = strlen(g_blocks[i].pad_left) + strlen(g_blocks[i].pad_right);
		if (unlikely(pad_len > sizeof(g_statusblocks[0])))
			DIE(return -1);
		/* Verify function pointer is non-NULL. */
		if (unlikely(g_blocks[i].func == NULL))
			DIE(return -1);
		/* Verify signal number is in range for the bitmask. */
		if (unlikely(g_blocks[i].signal > G_SIGNAL_MAX))
			DIE(return -1);
		B_INTERVAL(i) = g_blocks[i].interval;
		B_FUNC(i) = g_blocks[i].func;
		B_ARG(i) = g_blocks[i].arg;
		B_TOSTATUS(i) = g_blocks[i].internal_tostatus_idx;
		B_ASSERT(B_TOSTATUS(i) < LEN(g_statusblocks));
		B_PAD_LEFT(B_TOSTATUS(i)) = g_blocks[i].pad_left;
		B_PAD_RIGHT(B_TOSTATUS(i)) = g_blocks[i].pad_right;
		B_SIGNAL(i) = g_blocks[i].signal;
		/* Run every block on the next pass; also keeps the
		 * g_wake_min invariant fresh after a restart. */
		B_SLEEP(i) = 0;
	}
	g_wake_min = 0;
	return 0;
}

/* Run commands or functions according to their interval. */
/**
 * @anchor spec_g_getcmds_init
 * @brief Seed the status buffer, sort blocks by interval/signal, then call b_init.
 *
 * @pre `g_blocks[]` is fully initialized; `g_status_str` is writable.
 * @post `g_blocks[]` sorted by (interval, signal); signal-only blocks carry
 *       interval `(unsigned short)-1`; print indices and `b_*` arrays initialized.
 *
 * @par Side Effects:
 *   Mutates `g_blocks[]`, `g_status_str`, and all arrays written by b_init.
 * @par Threading and Reentrancy:
 *   Startup only; single-threaded, no locking.
 * @note The left pad is copied with `memcpy` and relies on static zero-init for
 *       its terminator; this is the only in-place sort of `g_blocks[]`.
 * @return void; no value.
 * @param void No parameters.
 */

static void
g_getcmds_init(void)
{
	memcpy(g_status_str, S_LITERAL(G_STATUS_PAD_LEFT));
	/* Initialize the original order of the staturbar. */
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		g_blocks[i].internal_tostatus_idx = i;
		/* Larger intervals mean less likely to need to update,
		 * needed for sort. */
		if (g_blocks[i].interval == 0)
			g_blocks[i].interval = (unsigned short)-1;
	}
	/* Sort blocks from their intervals. */
	qsort(g_blocks, LEN(g_blocks), sizeof(g_blocks[0]), compare_interval_and_signal);
	/* Initialize all statusblockss. */
	b_init();
}

/* Run blocks and track the smallest remaining countdown for the
 * scheduler.  Countdowns are decremented by g_ticks_advance; this pass
 * runs the blocks whose countdown reached zero (tick path) or the
 * block bound to the received signal (signal path) and folds the
 * result into g_wake_min. */
/**
 * @anchor spec_g_internal_getcmds
 * @brief Run due or signal-matched blocks and refresh scheduler/change state.
 *
 * @pre b_init initialized the parallel arrays; `B_SLEEP` values are consistent.
 * @param use_signal 0 selects the tick pass; nonzero selects the signal pass.
 * @param signal User signal index matched against `B_SIGNAL(i)` in signal mode.
 * @return 0 after a complete pass; -1 after DIE if a renderer returns NULL or an
 *         end pointer outside its row.
 * @post `g_wake_min` is the minimum countdown over all blocks; due blocks have
 *       fresh text; change flags and `g_status_start_idx` reflect this pass.
 *
 * @par Side Effects:
 *   Invokes render callbacks; writes countdowns, block rows, lengths, and
 *   change counters; may print/assert via DIE.
 * @par Threading and Reentrancy:
 *   Main-loop tick/signal passes only; callbacks are non-reentrant; no locking.
 * @note Every block is visited even in signal mode so `g_wake_min` stays a full
 *       snapshot; a renderer may rewrite its own countdown after the call;
 *       identical same-length output is suppressed per block.
 */

static inline int
g_internal_getcmds(int use_signal, unsigned int signal)
{
	g_wake_min = (unsigned int)-1;
	unsigned short left;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i, g_wake_min = MIN(g_wake_min, (unsigned int)left)) {
		left = B_SLEEP(i);
		if (use_signal) {
			if (B_SIGNAL(i) != signal)
				continue;
		} else {
			if (left)
				continue;
			B_SLEEP(i) = B_INTERVAL(i) - 1;
			left = B_SLEEP(i);
		}
		/* Skip blocks with NULL function pointer. */
		if (unlikely(B_FUNC(i) == NULL))
			continue;
		/* May need update. */
		char tmp[sizeof(g_statusblocks[0])];
		/* Get the result of g_getcmd. */
		const char *tmp_e = g_getcmd(tmp, B_FUNC(i), B_ARG(i), &B_SLEEP(i));
		if (unlikely(tmp_e == NULL))
			DIE(return -1);
		left = B_SLEEP(i); /* countdown after render; the function may
			* have rewritten its own interval (e.g. audio retry) */
		/* A renderer must return a pointer to the NUL inside tmp; a
		 * full row leaves no room for the terminator. */
		const uintptr_t tmp_base = (uintptr_t)tmp;
		const uintptr_t tmp_addr = (uintptr_t)tmp_e;
		if (unlikely(tmp_addr < tmp_base || tmp_addr - tmp_base >= sizeof(tmp)))
			DIE(return -1);
		const unsigned int tmp_len = (unsigned int)(tmp_addr - tmp_base);
		B_ASSERT(tmp_len < G_STATUSBLOCKLEN);
		const unsigned char sti = B_TOSTATUS(i);
		/* Accumulate: any length change this pass must force the
		 * slow path. */
		const int status_changed = tmp_len != B_STATUSBLOCKS_LEN(sti);
		g_status_changed_len += status_changed;
		/* Check if there has been change.  Suppression depends only
		 * on this block's own lengths, never on the accumulated flag. */
		if (!status_changed && !memcmp(tmp, g_statusblocks[sti], tmp_len))
			continue;
		/* Get the latest change. */
		u_stpcpy_len(g_statusblocks[sti], tmp, tmp_len);
		B_STATUSBLOCKS_LEN(sti) = tmp_len;
		/* Mark change. */
		++g_status_changed;
		/* Get latest rightmost. */
		g_status_start_idx = MIN(g_status_start_idx, sti);
	}
	return 0;
}

/**
 * @anchor spec_g_getcmds
 * @brief Perform one tick pass by calling g_internal_getcmds with signal mode disabled.
 *
 * @pre b_init initialized the scheduler arrays.
 * @return g_internal_getcmds's result: 0 on success, -1 after DIE.
 * @post Due blocks have been rendered and scheduler state refreshed.
 *
 * @par Side Effects:
 *   Those of g_internal_getcmds.
 * @par Threading and Reentrancy:
 *   Main-loop tick pass only; no locking.
 * @note The `signal` argument of g_internal_getcmds is passed as 0 and ignored in this mode.
 * @param void No parameters.
 */

static int
g_getcmds(void)
{
	return g_internal_getcmds(0, 0);
}

/* Same as g_getcmds but executed when receiving a signal.  Visits
 * every block so g_wake_min stays a full snapshot of b_sleeps[] even
 * though only signal-matched blocks render (their functions may
 * rewrite their own countdown, e.g. audio retry intervals). */
/**
 * @anchor spec_g_getcmds_sig
 * @brief Perform one signal pass, rendering only blocks bound to `signal`.
 *
 * @pre b_init initialized the scheduler arrays; `signal` is a configured user index.
 * @param signal User signal index offset from SIGMINUS.
 * @return g_internal_getcmds's result: 0 on success, -1 after DIE.
 * @post Matching blocks rendered; `g_wake_min` still covers all blocks.
 *
 * @par Side Effects:
 *   Those of g_internal_getcmds for signal-matched blocks.
 * @par Threading and Reentrancy:
 *   Main-loop signal pass only; handlers only set g_signal_mask, never call this directly.
 * @note Signal passes do not decrement countdowns and do not change the absolute
 *       deadline computed by g_next_deadline.
 */

static int
g_getcmds_sig(unsigned int signal)
{
	return g_internal_getcmds(1, signal);
}

/**
 * @anchor spec_g_sigaction
 * @brief Install a signal handler with SA_RESTART and all signals blocked.
 *
 * @pre `signum` is a valid signal number; `handler` is a valid handler value.
 * @param signum Signal whose disposition is replaced.
 * @param handler Handler function pointer for the new disposition.
 * @return 0 on success; -1 after DIE on sigfillset/sigaction failure.
 * @post Process-wide disposition for `signum` changed; handler runs with all
 *       signals blocked and interrupted syscalls restarted.
 *
 * @par Side Effects:
 *   Modifies the process signal table and may print/assert on failure.
 * @par Threading and Reentrancy:
 *   Initialization only; process-wide effect; no locking.
 * @note `sigfillset(&sa.sa_mask)` prevents nested handlers; handlers therefore
 *       never race each other within this process.
 */

static int
g_sigaction(int signum, void(handler)(int))
{
	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = handler;
	sa.sa_flags = SA_RESTART;
	if (unlikely(sigfillset(&sa.sa_mask)) == -1)
		DIE(return -1);
	if (unlikely(sigaction(signum, &sa, NULL)) == -1)
		DIE(return -1);
	return 0;
}

/**
 * @anchor spec_g_sig_block
 * @brief Add the configured signal set to the calling thread's mask.
 *
 * @pre sigset_rt initialized by g_init_signals.
 * @return void; no value.
 * @post All signals in sigset_rt are blocked in the calling thread.
 *
 * @par Side Effects:
 *   Changes the calling thread's signal mask; failures are ignored.
 * @par Threading and Reentrancy:
 *   Called at the end of g_init_signals; meaningful only in this single-threaded process.
 * @note g_sleep_till temporarily unblocks signals via an empty `pselect` mask; there is
 *       no permanent unblock path.
 * @param void No parameters.
 */

static ATTR_INLINE void
g_sig_block(void)
{
	sigprocmask(SIG_BLOCK, &sigset_rt, NULL);
}

/**
 * @anchor spec_g_init_signals
 * @brief Initialize signal sets, install all handlers, then block RT signals.
 *
 * @pre b_init populated `b_signals`; sigset_rt/sigset_empty are writable.
 * @return 0 on success; -1 after DIE on any failure or out-of-range signal.
 * @post Handlers installed for RT dummies, block signals, SIGTERM/SIGINT/SIGHUP;
 *       SIGPIPE ignored; sigset_rt blocked in the calling thread.
 *
 * @par Side Effects:
 *   Changes process signal dispositions and thread mask; may print to stderr.
 * @par Threading and Reentrancy:
 *   Startup only; no locking; process-wide side effects.
 * @note Under HAVE_RT_SIGNALS, every RT signal gets g_handler_sig_dummy first; user signal `n` maps to
 *       SIGMINUS + n and must not exceed G_SIGNAL_MAX or SIGRTMAX. SIGHUP maps to g_handler_restart.
 * @param void No parameters.
 */

static int
g_init_signals(void)
{
	if (unlikely(sigemptyset(&sigset_rt)) == -1)
		DIE(return -1);
	if (unlikely(sigemptyset(&sigset_empty)) == -1)
		DIE(return -1);
	/* A closed stdout/stderr consumer must not kill the bar from
	 * inside write(); the write fails with EPIPE instead. */
	if (unlikely(g_sigaction(SIGPIPE, SIG_IGN) == -1))
		DIE(return -1);
	/* Initialize RT signals. */
#if HAVE_RT_SIGNALS
	for (int i = SIGRTMIN; i <= SIGRTMAX; ++i) {
		if (unlikely(g_sigaction(i, g_handler_sig_dummy) == -1))
			DIE(return -1);
		if (unlikely(sigaddset(&sigset_rt, i) == -1))
			DIE(return -1);
	}
#endif
	/* Handle signals for blocks. */
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		if (B_SIGNAL(i) > 0) {
			int target_sig = SIGMINUS + (int)B_SIGNAL(i);
#ifdef HAVE_RT_SIGNALS
			if (unlikely(target_sig > SIGRTMAX)) {
				fprintf(stderr, "dwmblocks-fast: Trying to handle signal (%u) over SIGRTMAX (%d).\n", B_SIGNAL(i), SIGRTMAX);
				DIE(return -1);
			}
#endif
			/* Add fallback or RT signal to the block mask. */
			if (unlikely(sigaddset(&sigset_rt, target_sig) == -1))
				DIE(return -1);

			if (unlikely(g_sigaction(target_sig, g_handler_sig) == -1))
				DIE(return -1);
		}
	}
	/* Handle termination signals. */
	if (unlikely(g_sigaction(SIGTERM, g_handler_term) == -1))
		DIE(return -1);
	if (unlikely(g_sigaction(SIGINT, g_handler_term) == -1))
		DIE(return -1);
	if (unlikely(g_sigaction(SIGHUP, g_handler_restart) == -1))
		DIE(return -1);
	g_sig_block();
	return 0;
}

/* Construct the status string. */
/**
 * @anchor spec_g_status_get
 * @brief Compose the current status string, rebuilding only changed regions.
 *
 * @pre `dst == g_status_str`; the left pad is present; g_status_start_idx was set by g_internal_getcmds.
 * @param dst Base of the composed status buffer.
 * @return Pointer one past the last status byte, before any newline.
 * @post `g_status_str` reflects current blocks; g_status_idx/g_status_str_len updated; g_status_start_idx reset to
 *       `(unsigned int)-1`.
 *
 * @par Side Effects:
 *   Writes the status buffer and g_status_idx; resets g_status_start_idx.
 * @par Threading and Reentrancy:
 *   Main-loop only; relies on shared mutable layout state; no locking.
 * @note The fast path applies only to exactly one same-length change and reuses
 *       g_status_str_len; zero changes or any length change force a full rebuild from g_status_start_idx.
 */

static char *
g_status_get(char *dst)
{
	B_ASSERT(dst == g_status_str);
	B_ASSERT(g_status_start_idx < LEN(g_statusblocks));
	dst += S_LEN(G_STATUS_PAD_LEFT);
	char *start = dst;
	/* Skip things we don't need to update. */
	B_ASSERT(g_status_idx[g_status_start_idx] < G_STATUSLEN);
	dst += g_status_idx[g_status_start_idx];
	/* Slow path: multiple bars need to be updated, or there is length change. */
	if (g_status_changed_len || g_status_changed != 1) {
		for (unsigned int i = g_status_start_idx; i < LEN(g_statusblocks); ++i) {
			g_status_idx[i] = dst - start;
			B_ASSERT(g_status_idx[i] < G_STATUSLEN);
			if (B_STATUSBLOCKS_LEN(i)) {
				B_ASSERT(B_STATUSBLOCKS_LEN(i) <= G_STATUSBLOCKLEN);
				dst = u_stpcpy(dst, B_PAD_LEFT(i));
				dst = u_mempcpy(dst, g_statusblocks[i], B_STATUSBLOCKS_LEN(i));
				dst = u_stpcpy(dst, B_PAD_RIGHT(i));
				B_ASSERT((size_t)(dst - g_status_str) < G_STATUSLEN);
				DBG(fprintf(stderr, "%s:%d:%s: Printing pad_left: %s\n", __FILE__, __LINE__, ASSERT_FUNC, B_PAD_LEFT(i)));
				DBG(fprintf(stderr, "%s:%d:%s: Printing g_statusblocks[%d]: %s\n", __FILE__, __LINE__, ASSERT_FUNC, i, g_statusblocks[i]));
				DBG(fprintf(stderr, "%s:%d:%s: Printing pad_right: %s\n", __FILE__, __LINE__, ASSERT_FUNC, B_PAD_RIGHT(i)));
			}
		}
		dst = u_stpcpy_len(dst, S_LITERAL(G_STATUS_PAD_RIGHT));
		B_ASSERT((size_t)(dst - g_status_str) < G_STATUSLEN);
	} else {
		/* Fast path: only one bar needs to be updated and no length change. */
		if (B_STATUSBLOCKS_LEN(g_status_start_idx)) {
			B_ASSERT(B_STATUSBLOCKS_LEN(g_status_start_idx) <= G_STATUSBLOCKLEN);
			B_ASSERT(g_status_str_len < G_STATUSLEN);
			B_ASSERT((size_t)(dst - g_status_str) + strlen(B_PAD_LEFT(g_status_start_idx)) + B_STATUSBLOCKS_LEN(g_status_start_idx) < G_STATUSLEN);
			memcpy(dst + strlen(B_PAD_LEFT(g_status_start_idx)), g_statusblocks[g_status_start_idx], B_STATUSBLOCKS_LEN(g_status_start_idx));
			dst = g_status_str + g_status_str_len;
			DBG(fprintf(stderr, "%s:%d:%s: Printing g_statusblocks[%d]: %s\n", __FILE__, __LINE__, ASSERT_FUNC, g_status_start_idx, g_statusblocks[g_status_start_idx]));
		}
	}
	g_status_start_idx = (unsigned int)-1;
	B_ASSERT(dst >= g_status_str && (size_t)(dst - g_status_str) < G_STATUSLEN);
	return dst;
}

/* CLOCK_MONOTONIC as nanoseconds. */
/**
 * @anchor spec_g_mono_ns
 * @brief Return CLOCK_MONOTONIC time as unsigned nanoseconds.
 *
 * @pre CLOCK_MONOTONIC is available.
 * @return Nanoseconds since the monotonic epoch as `unsigned long long`.
 * @post No program state changes.
 *
 * @par Side Effects:
 *   None; only reads the system clock.
 * @par Threading and Reentrancy:
 *   Safe from any thread; no shared state.
 * @note The `clock_gettime` return value is ignored, so a failing clock leaves
 *       the result undefined; callers assume success.
 * @param void No parameters.
 */

static ATTR_INLINE unsigned long long
g_mono_ns(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (unsigned long long)ts.tv_sec * 1000000000ULL + (unsigned long long)ts.tv_nsec;
}

/**
 * @anchor spec_g_sched_ns
 * @brief Absolute monotonic deadline used for the current sleep.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by g_status_mainloop; read by g_status_mainloop when calling g_sleep_till.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Recomputed after every pass from g_next_deadline.
 */

static unsigned long long g_sched_ns; /* next wake deadline */
/**
 * @anchor spec_g_last_ns
 * @brief Last monotonic timestamp observed by the tick scheduler.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by g_ticks_advance/g_status_mainloop; read by g_ticks_advance/g_next_deadline.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Signal passes do not update it, which keeps deadlines stable.
 */

static unsigned long long g_last_ns;  /* previous pass, for deltas */
/**
 * @anchor spec_g_rem_ns
 * @brief Sub-second nanosecond carry between tick passes.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by g_ticks_advance; read by g_next_deadline.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Left accumulated when no whole second has elapsed; g_next_deadline subtracts it to
 *       recover the exact tick boundary.
 */

static unsigned long long g_rem_ns;   /* sub-second carry across passes */

/* Advance the scheduler clock by the real elapsed time.  Ticks come
 * from CLOCK_MONOTONIC with the sub-second remainder carried across
 * passes, so g_time tracks wall time exactly instead of assuming each
 * iteration costs one second (block rendering and X11 writes made the
 * old fixed increment drift).  Countdowns are decremented by the same
 * amount; blocks reaching zero are due on the next pass. */
/**
 * @anchor spec_g_ticks_advance
 * @brief Advance wall-clock counters by elapsed whole seconds and decrement sleeps.
 *
 * @pre `now >= g_last_ns`; scheduler globals seeded by g_status_mainloop.
 * @param now Current monotonic nanoseconds (normally from g_mono_ns).
 * @return void; no value.
 * @post g_last_ns == `now`; g_rem_ns carries the sub-second remainder; g_time and every
 *       `B_SLEEP` reduced by elapsed whole seconds.
 *
 * @par Side Effects:
 *   Writes g_sched_ns/g_last_ns/g_rem_ns of the scheduler and all countdowns.
 * @par Threading and Reentrancy:
 *   Main-loop tick path only; no locking.
 * @note Sub-second calls leave g_rem_ns accumulated; `now < g_last_ns` would underflow;
 *       long stalls clamp countdowns to zero instead of bursting.
 */

static void
g_ticks_advance(unsigned long long now)
{
	g_rem_ns += now - g_last_ns;
	g_last_ns = now;
	const unsigned int secs = (unsigned int)(g_rem_ns / 1000000000ULL);
	if (unlikely(secs == 0))
		return;
	g_rem_ns %= 1000000000ULL;
	g_time += secs;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		const unsigned int left = B_SLEEP(i);
		B_SLEEP(i) = (unsigned short)(left > secs ? left - secs : 0);
	}
}

/* Next due moment: start of the current tick bucket plus the nearest
 * block's countdown.  A pure function of scheduler state, so passes
 * made between tick boundaries (e.g. right after a signal) neither
 * lose nor extend the wait. */
/**
 * @anchor spec_g_next_deadline
 * @brief Compute the next absolute monotonic deadline from scheduler state.
 *
 * @pre g_last_ns/g_rem_ns and g_wake_min reflect the current pass.
 * @return Absolute monotonic nanoseconds for the next tick boundary.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None (pure expression over scheduler globals).
 * @par Threading and Reentrancy:
 *   Main-loop only; reentrant given stable state.
 * @note Derived from state, so signal passes never shift the deadline; assumes
 *       at least one block keeps g_wake_min below `UINT_MAX`.
 * @param void No parameters.
 */

static ATTR_INLINE unsigned long long
g_next_deadline(void)
{
	return g_last_ns - g_rem_ns + ((unsigned long long)g_wake_min + 1) * 1000000000ULL;
}

/* Sleep until the absolute deadline.  Returns nonzero if a signal cut
 * the wait short so the caller loops and services the mask at once —
 * signal-triggered updates stay realtime, exactly like the fixed
 * 1 s sleep they replaced.  The deadline itself survives: it is
 * recomputed from state on the next pass. */
/**
 * @anchor spec_g_sleep_till
 * @brief Sleep until an absolute deadline, returning early on interruption.
 *
 * @pre Relevant signals are blocked (g_sig_block/g_init_signals); sigset_empty is initialized empty.
 * @param deadline Absolute monotonic nanoseconds to wait for.
 * @return 0 when the deadline was reached; 1 if `pselect` failed or was interrupted.
 * @post Wall time advanced to the deadline or the call returned early.
 *
 * @par Side Effects:
 *   Sleeps the process; no globals written.
 * @par Threading and Reentrancy:
 *   Main-loop only; `pselect` temporarily unblocks all signals during the wait.
 * @note The loop retries short waits; a handler setting g_signal_mask yields return 1 and
 *       g_status_mainloop services the mask immediately while recomputing the same deadline.
 */

static ATTR_INLINE int
g_sleep_till(unsigned long long deadline)
{
	for (;;) {
		const unsigned long long now = g_mono_ns();
		if (now >= deadline)
			return 0;
		const unsigned long long rem = deadline - now;
		if (pselect(0, NULL, NULL, NULL, &(struct timespec){ .tv_sec = (time_t)(rem / 1000000000ULL), .tv_nsec = (long)(rem % 1000000000ULL) }, &sigset_empty) == -1)
			return 1; /* EINTR: pending signal, service it now */
	}
}

#ifdef USE_X11
/**
 * @anchor spec_g_XStoreNameLen
 * @brief Replace the root window WM_NAME property using an explicit byte length.
 *
 * @pre `USE_X11`; `dpy` open; `w` valid; `name` readable for `len` bytes.
 * @param dpy Open X display.
 * @param w Window whose WM_NAME is replaced.
 * @param name Raw status bytes (need not be NUL-terminated).
 * @param len Exact number of bytes to write.
 * @return Xlib Status: nonzero on success, 0 on failure.
 * @post WM_NAME holds exactly `len` bytes from `name`.
 *
 * @par Side Effects:
 *   Queues an XChangeProperty request; no state in this process changes.
 * @par Threading and Reentrancy:
 *   Main-loop only; Xlib is not generally thread-safe.
 * @note Avoids a `strlen`; g_status_write_x11 ignores the returned Status.
 */

static ATTR_INLINE int
g_XStoreNameLen(Display *dpy, Window w, const char *name, int len)
{
	/* Directly use XChangeProperty to save a strlen. */
	return XChangeProperty(dpy, w, XA_WM_NAME, XA_STRING, 8, PropModeReplace, (_Xconst unsigned char *)name, len);
}

/**
 * @anchor spec_g_init_x11
 * @brief Open the default display and cache screen and root window.
 *
 * @pre `USE_X11` and a usable DISPLAY.
 * @return 0 on success; -1 after DIE if the display cannot be opened.
 * @post g_dpy/g_screen/g_win_root initialized to the display, default screen and root window.
 *
 * @par Side Effects:
 *   Opens an X connection; may print to stderr and assert.
 * @par Threading and Reentrancy:
 *   Startup only; single-threaded.
 * @note No X error handler is installed; runtime display loss is not handled.
 * @param void No parameters.
 */

static int
g_init_x11(void)
{
	g_dpy = XOpenDisplay(NULL);
	if (unlikely(g_dpy == NULL)) {
		fprintf(stderr, "dwmblocks-fast: Failed to open display.\n");
		DIE(return -1);
	}
	g_screen = DefaultScreen(g_dpy);
	g_win_root = RootWindow(g_dpy, g_screen);
	return 0;
}
#endif

#ifdef USE_X11
/**
 * @anchor spec_g_status_write_x11
 * @brief Publish the status string to the X root window and flush X output.
 *
 * @pre `USE_X11`; g_init_x11 initialized g_dpy/g_win_root; `status` readable for `status_len` bytes.
 * @param status Composed status bytes.
 * @param status_len Exact byte count (from g_status_get's end pointer).
 * @return void; no value.
 * @post WM_NAME updated and the X connection flushed.
 *
 * @par Side Effects:
 *   XChangeProperty and XFlush traffic; no program globals written.
 * @par Threading and Reentrancy:
 *   Main-loop only; Xlib is not generally thread-safe.
 * @note g_XStoreNameLen's Status is ignored here, so X failures do not propagate to g_status_write.
 */

static void
g_status_write_x11(const char *status, int status_len)
{
	g_XStoreNameLen(g_dpy, g_win_root, status, status_len);
	XFlush(g_dpy);
}
#endif

/**
 * @anchor spec_g_status_write_stdout
 * @brief Append a newline to the status buffer and write the whole line to stdout.
 *
 * @pre `status` writable for `status_len + 1` bytes; stdout open.
 * @param status Mutable composed status buffer.
 * @param status_len Byte count before the newline.
 * @return 0 on a full write; 1 when the stdout consumer is gone (EPIPE);
 *         -1 after DIE on a short or failed write.
 * @post One newline-terminated line written to fd 1; buffer terminator replaced.
 *
 * @par Side Effects:
 *   Writes to stdout; may print to stderr and assert.
 * @par Threading and Reentrancy:
 *   Main-loop only; `write` itself is async-signal-safe but is not used in handlers.
 * @note Partial writes are fatal (no retry); b_intervals reserves the extra byte.
 */

static int
g_status_write_stdout(char *status, int status_len)
{
	B_ASSERT(status_len >= 0);
	B_ASSERT((size_t)status_len < G_STATUSLEN);
	status[status_len++] = '\n';
	ssize_t ret = write(STDOUT_FILENO, status, (unsigned int)status_len);
	if (unlikely(ret == -1)) {
		if (errno == EPIPE)
			return 1; /* consumer exited; exit quietly */
		DIE(return -1);
	}
	if (unlikely(ret != status_len))
		DIE(return -1);
	return 0;
}

/**
 * @anchor spec_g_status_write
 * @brief Compose and publish the status string to the configured destination.
 *
 * @pre `g_status_changed != 0`; `status == g_status_str`; g_write_dst initialized.
 * @param status Status buffer to compose and publish.
 * @return 0 on success; 1 when the stdout consumer is gone; -1 after DIE on a
 *         stdout failure.
 * @post Status published; g_status_str_len set; g_status_changed/g_status_changed_len cleared.
 *
 * @par Side Effects:
 *   Writes to stdout or X11 depending on g_write_dst; mutates three globals.
 * @par Threading and Reentrancy:
 *   Main-loop only; no locking.
 * @note In non-X11 builds only G_WRITE_STDOUT exists; unknown g_write_dst values publish
 *       nothing but still clear the flags.
 */

static int
g_status_write(char *status)
{
	/* TODO: optimize stdout path, use writev from uio.h.  */
	const char *end = g_status_get(status);
	B_ASSERT(end >= status);
	B_ASSERT((size_t)(end - status) < G_STATUSLEN);
	switch (g_write_dst) {
#ifdef USE_X11
	case G_WRITE_STATUSBAR:
		g_status_write_x11(status, end - status);
		break;
#endif
	case G_WRITE_STDOUT: {
		const int wret = g_status_write_stdout(status, end - status);
		if (unlikely(wret == -1))
			DIE(return -1);
		if (unlikely(wret == 1))
			return 1;
		break;
	}
	}
	g_status_str_len = end - status;
	g_status_changed = 0;
	g_status_changed_len = 0;
	return 0;
}

/* Update hwmon/hwmon[0-9]* and thermal/thermal_zone[0-9]* to point to
 * the real file, given that the number may change between reboots. */
/**
 * @anchor spec_g_paths_sysfs_resolve
 * @brief Rewrite configured sysfs paths whose enumerated component may change.
 *
 * @pre `g_blocks[]` initialized; path_sysfs_resolve may return malloc'd strings.
 * @return 0 on success; -1 after DIE if resolution fails.
 * @post Every `/sys/` arg points to an existing original or resolved path.
 *
 * @par Side Effects:
 *   May allocate via path_sysfs_resolve, mutates `g_blocks[i].arg`, and prints under -DDEBUG.
 * @par Threading and Reentrancy:
 *   Startup only; single-threaded.
 * @note Detection uses `strstr`, so any arg containing `/sys/` is rewritten;
 *       replaced literals are intentionally never freed. Must precede g_getcmds_init.
 * @param void No parameters.
 */

static int
g_paths_sysfs_resolve(void)
{
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		if (g_blocks[i].arg && (strstr(g_blocks[i].arg, "/sys/"))) {
			const char *p = path_sysfs_resolve(g_blocks[i].arg);
			if (unlikely(p == NULL))
				DIE(return -1);
			if (p != g_blocks[i].arg) {
				DBG(fprintf(stderr, "%s:%d:%s: %s doesn't exist, resolved to %s (which is malloc'd).\n", __FILE__, __LINE__, ASSERT_FUNC, g_blocks[i].arg, p));
				/* Set new path. */
				g_blocks[i].arg = p;
			} else {
				DBG(fprintf(stderr, "%s:%d:%s %s exists.\n", __FILE__, __LINE__, ASSERT_FUNC, p));
			}
		}
	}
	return 0;
}

/**
 * @anchor spec_g_status_init
 * @brief Run sysfs resolution, X11 setup, block init, and signal setup in order.
 *
 * @pre `g_blocks[]` and compile-time config are available.
 * @return 0 on success; -1 after DIE from any initializer.
 * @post Sysfs paths resolved; X connection open when USE_X11 and the destination
 *       is not stdout; scheduler arrays and signal handlers installed; RT signals blocked.
 *
 * @par Side Effects:
 *   Aggregates g_paths_sysfs_resolve/g_init_x11/g_getcmds_init/g_init_signals side effects.
 * @par Threading and Reentrancy:
 *   Startup only; single-threaded; no locking.
 * @note Order matters: paths are resolved before g_getcmds_init copies `arg`, and signals
 *       are installed after scheduler arrays exist. `-p` (G_WRITE_STDOUT) runs headless:
 *       g_init_x11 is skipped so no DISPLAY is required.
 * @param void No parameters.
 */

static int
g_status_init(void)
{
	if (unlikely(g_paths_sysfs_resolve() == -1))
		DIE(return -1);
#ifdef USE_X11
	if (g_write_dst != G_WRITE_STDOUT) {
		if (unlikely(g_init_x11() == -1))
			DIE(return -1);
	}
#endif
	g_getcmds_init();
	if (unlikely(g_init_signals() == -1))
		DIE(return -1);
	return 0;
}

/**
 * @anchor spec_g_status_cleanup
 * @brief Close the X display during normal shutdown.
 *
 * @pre g_init_x11 succeeded in an `USE_X11` build with a non-stdout destination.
 * @return void; no value.
 * @post X display closed; no other resources released.
 *
 * @par Side Effects:
 *   XCloseDisplay closes the connection; g_handler_term does not call this path.
 * @par Threading and Reentrancy:
 *   Called once from main after the loop; single-threaded.
 * @note Sysfs paths, ALSA/NVML state and cached fds are not freed here. In stdout
 *       mode no display was opened, so nothing is closed.
 * @param void No parameters.
 */

static void
g_status_cleanup(void)
{
#ifdef USE_X11
	if (g_write_dst != G_WRITE_STDOUT)
		XCloseDisplay(g_dpy);
#endif
}

/* Main loop. */
/**
 * @anchor spec_g_status_mainloop
 * @brief Run the event loop: service signals or ticks, publish changes, sleep.
 *
 * @pre g_status_init completed and g_signal_mask/g_restart are clear.
 * @return 0 after one pass under -DTEST; otherwise the loop never returns.
 * @post Each pass leaves scheduler globals, status text, and g_signal_mask consistent.
 *
 * @par Side Effects:
 *   Reads/clears g_signal_mask atomically; invokes b_init/g_getcmds/g_getcmds_sig/g_ticks_advance/g_next_deadline/g_status_write/g_sleep_till; sleeps.
 * @par Threading and Reentrancy:
 *   Main loop only; `__sync_fetch_and_and` avoids losing handler bits; no locking.
 * @note Restart takes precedence over pending signal bits; missed deadlines
 *       collapse to one catch-up pass; the trailing return 0 is unreachable.
 * @param void No parameters.
 */

static int
g_status_mainloop(void)
{
	g_last_ns = g_sched_ns = g_mono_ns();
	for (;;) {
		/* Atomic read-and-clear so a handler racing between read
		 * and clear cannot lose its bit. */
		const sig_atomic_t mask = __sync_fetch_and_and(&g_signal_mask, 0);
		if (unlikely(mask != 0)) {
			if (unlikely(g_restart != 0)) {
				g_restart = 0;
				b_init();
				/* Sleeps and g_wake_min are zeroed by
				 * b_init: g_next_deadline() schedules the
				 * full refresh within a second. */
			} else {
				for (unsigned int s = 1; s <= (unsigned int)G_SIGNAL_MAX; ++s)
					if (mask & (sig_atomic_t)(1u << s))
						if (unlikely(g_getcmds_sig(s) == -1))
							DIE(return -1);
			}
		} else {
			/* Tick pass: advance the scheduler clock by real
			 * elapsed time and run due blocks.  Signal passes
			 * never touch the countdowns, so signals arriving
			 * mid-wait cannot delay periodic updates; conversely
			 * the deadline is derived from scheduler state, so
			 * servicing a signal early never extends it. */
			g_ticks_advance(g_mono_ns());
			if (unlikely(g_getcmds() == -1))
				DIE(return -1);
		}
		g_sched_ns = g_next_deadline();
		if (g_status_changed) {
			const int wret = g_status_write(g_status_str);
			if (unlikely(wret == -1))
				DIE(return -1);
			if (unlikely(wret == 1))
				return 0; /* stdout consumer is gone */
		}
#ifdef TEST
		return 0;
#endif
		g_sleep_till(g_sched_ns); /* returns early on signal */
	}
	return 0;
}

#ifdef HAVE_RT_SIGNALS
/* Handle errors gracefully. */
/**
 * @anchor spec_g_handler_sig_dummy
 * @brief Report an unexpected realtime signal to stderr from a handler.
 *
 * @pre HAVE_RT_SIGNALS enabled; installed by g_init_signals as a signal handler.
 * @param signum Unexpected signal number.
 * @return void; no value.
 * @post Best-effort diagnostic line written; no program state changed.
 *
 * @par Side Effects:
 *   Writes to stderr with `write`.
 * @par Threading and Reentrancy:
 *   Async-signal context; uses only stack buffers and async-signal-safe helpers.
 * @note Avoids `fprintf` deliberately; negative numbers get a leading '-'.
 */

static void
g_handler_sig_dummy(int signum)
{
	char buf[S_LEN("dwmblocks-fast: sending unknown signal: ") + sizeof(size_t) * 8 + S_LEN("\n") + 1];
	char *end = buf;
	end = u_stpcpy_len(end, S_LITERAL("dwmblocks-fast: sending unknown signal: "));
	if (signum < 0)
		*end++ = '-';
	end = u_utoa_p((unsigned int)signum, end);
	*end++ = '\n';
	*end = '\0';
	/* fprintf is not reentrant. Best-effort write. */
	write(STDERR_FILENO, buf, (size_t)(end - buf));
}
#endif

/**
 * @anchor spec_g_handler_sig
 * @brief Record a user signal in the pending bitmask.
 *
 * @pre Installed by g_init_signals; `signum` within the configured RT/fallback range.
 * @param signum Delivered signal number.
 * @return void; no value.
 * @post The bit for `signum - SIGMINUS` is set in g_signal_mask; other bits preserved.
 *
 * @par Side Effects:
 *   Writes a `volatile sig_atomic_t` global.
 * @par Threading and Reentrancy:
 *   Async-signal context; single `sig_atomic_t` store; no locking needed.
 * @note Index 0 is ignored and out-of-range indices are dropped; multiple
 *       signals accumulate rather than overwriting each other.
 */

static void
g_handler_sig(int signum)
{
	int sig_num = signum - (int)SIGMINUS;
	if (sig_num > 0 && sig_num <= G_SIGNAL_MAX)
		g_signal_mask |= (sig_atomic_t)(1u << sig_num);
}

/**
 * @anchor spec_g_handler_term
 * @brief Print an exit message and terminate immediately with success status.
 *
 * @pre Installed on SIGTERM/SIGINT by g_init_signals.
 * @param signum Delivered signal (unused).
 * @return void; no value; never returns.
 * @post Process terminated with EXIT_SUCCESS; no cleanup runs.
 *
 * @par Side Effects:
 *   Writes to stderr and calls `_Exit`.
 * @par Threading and Reentrancy:
 *   Async-signal context; `write` and `_Exit` are async-signal-safe.
 * @note g_status_cleanup is bypassed; the exit code is success even on a termination signal.
 */

static void
g_handler_term(int signum)
{
	write(STDERR_FILENO, S_LITERAL("Exiting!\n"));
	_Exit(EXIT_SUCCESS);
	(void)signum;
}

/**
 * @anchor spec_g_handler_restart
 * @brief Mark all signal bits pending and request a scheduler reinit.
 *
 * @pre Installed on SIGHUP by g_init_signals.
 * @param signum Delivered signal (unused).
 * @return void; no value.
 * @post g_signal_mask is all bits set and g_restart is 1; g_status_mainloop will consume both next pass.
 *
 * @par Side Effects:
 *   Writes two `volatile sig_atomic_t` globals.
 * @par Threading and Reentrancy:
 *   Async-signal context; two `sig_atomic_t` stores; no locking.
 * @note Pending signal bits are overwritten deliberately; restart wins and
 *       triggers b_init without re-running g_getcmds_init.
 */

static void
g_handler_restart(int signum)
{
	g_signal_mask = (sig_atomic_t)(~(sig_atomic_t)0);
	g_restart = 1;
	(void)signum;
}

/**
 * @anchor spec_main
 * @brief Parse `-p`, initialize the statusbar, run the loop, and clean up.
 *
 * @pre Standard process arguments.
 * @param argc Number of argv entries.
 * @param argv Argument vector; only the exact string "-p" is recognized.
 * @return EXIT_SUCCESS after normal loop completion and cleanup.
 * @post Process exits with status 0; all init/loop work has completed.
 *
 * @par Side Effects:
 *   May set g_write_dst; runs g_status_init, g_status_mainloop and g_status_cleanup and all their side effects.
 * @par Threading and Reentrancy:
 *   Single-threaded entry point; no locking.
 * @note argv[0] is inspected too; unknown arguments are ignored. In non-X11
 *       builds the `-p` assignment is a no-op because the destination is
 *       already G_WRITE_STDOUT.
 */

int
main(int argc, char **argv)
{
	/* Handle command line arguments. */
	for (int i = 0; i < argc; ++i)
		/* Check if printing to stdout. */
		if (!strcmp("-p", argv[i]))
			g_write_dst = G_WRITE_STDOUT;
	if (unlikely(g_status_init() == -1))
		DIE(return EXIT_FAILURE);
	if (unlikely(g_status_mainloop() == -1))
		DIE(return EXIT_FAILURE);
	g_status_cleanup();
	return EXIT_SUCCESS;
}
