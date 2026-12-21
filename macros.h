/* SPDX-License-Identifier: ISC */
/* Copyright 2025-2026 James Tirta Halim <tirtajames45 at gmail dot com>
 * This file is part of dwmblocks-fast.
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

#ifndef MACROS_H
#	define MACROS_H 1

#	include <stdio.h>
#	include <stdlib.h>
#	include <assert.h>
#	include <errno.h>

/**
 * @anchor spec_ASSERT_FUNC
 * @brief Portable function-name macro used in assertion diagnostics.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; no parameters.
 * @return N/A Not a function; expands to a function-name string.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Compile-time configuration; no runtime state.
 * @note Resolves to `__ASSERT_FUNCTION` or `__func__`.
 */

#	ifdef __ASSERT_FUNCTION
#		define ASSERT_FUNC __ASSERT_FUNCTION
#	else
#		define ASSERT_FUNC __func__
#	endif

#	ifdef DEBUG
/**
 * @anchor spec_DBG
 * @brief Compile-time debug print gate: expands to `x` under DEBUG, empty otherwise.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; macro parameter is `x`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None unless DEBUG is defined, in which case `x` is evaluated.
 * @par Threading and Reentrancy:
 *   Compile-time configuration; no synchronization.
 * @note The empty build expands to nothing, so debug arguments are not evaluated.
 */

#		define DBG(x) x
#	else
#		define DBG(x)
#	endif

/**
 * @anchor spec_B_ASSERT
 * @brief Project assertion wrapper, disabled by default and enabled for test builds.
 *
 * @pre N/A (macro); `cond` is a side-effect-free boolean expression.
 * @param N/A Not a function; macro parameter is `cond`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   `cond` is evaluated exactly once only when `ENABLE_ASSERTS` is defined. On
 *   failure writes `file:line:function` and the failed expression to stderr,
 *   then aborts.
 * @par Threading and Reentrancy:
 *   Reentrant while `cond` holds; the failure path is not async-signal-safe.
 * @note Never put side effects in `cond`: they vanish when assertions are
 *       disabled. Assertions are off by default; test, debug, coverage, and
 *       sanitizer builds opt in with `ENABLE_ASSERTS`. Project sources use this
 *       instead of bare `assert`.
 */

#	if defined(ENABLE_ASSERTS)
#		define B_ASSERT(cond)                                                   \
			((cond) ? (void)0                                                \
				: (fprintf(stderr, "%s:%d: %s: assertion `%s' failed\n",  \
					   __FILE__, __LINE__, ASSERT_FUNC, #cond),       \
				   abort()))
#	else
#		define B_ASSERT(cond) ((void)0)
#	endif

/**
 * @anchor spec_DIE
 * @brief Print errno if set, assert, then evaluate the caller's failure expression.
 *
 * @pre N/A (macro); `errno` reflects the most recent failing operation.
 * @param N/A Not a function; macro parameter is `x`.
 * @return N/A Not a function; `x` supplies the caller's return value.
 * @post N/A.
 *
 * @par Side Effects:
 *   May write to stderr via `perror`, assert, then evaluate `x`.
 * @par Threading and Reentrancy:
 *   Main-loop error paths; uses `errno` and `assert`, not signal-safe.
 * @note Typical use is `DIE(return -1)`; the macro never returns on its own in
 *       debug builds.
 */

#	ifdef DIE_ASSERT_DISABLED
#		define DIE_ASSERT() ((void)0)
#	else
#		define DIE_ASSERT() B_ASSERT(0)
#	endif

#	define DIE(x)                                  \
		do {                                    \
			if (errno)                      \
				perror("errno error:"); \
			DIE_ASSERT();                   \
			x;                              \
		} while (0)

/**
 * @anchor spec_DIE_DO
 * @brief Evaluate `x`, then print errno if set and assert.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; macro parameter is `x`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Evaluates `x` (usually cleanup), may write stderr and assert.
 * @par Threading and Reentrancy:
 *   Main-loop error paths; not signal-safe.
 * @note Unlike DIE, cleanup runs before the diagnostic; used by ALSA and NVML
 *       error paths.
 */

#	define DIE_DO(x)                               \
		do {                                    \
			x;                              \
			if (errno)                      \
				perror("errno error:"); \
			DIE_ASSERT();                   \
		} while (0)

#	ifdef __glibc_has_builtin
/**
 * @anchor spec_HAS_BUILTIN
 * @brief Detect compiler support for a named builtin with a portable fallback.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; macro parameter is `name`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; compile-time detection only.
 * @par Threading and Reentrancy:
 *   Compile-time configuration.
 * @note Uses `__glibc_has_builtin`, `__has_builtin`, then `0`.
 */

#		define HAS_BUILTIN(name) __glibc_has_builtin(name)
#	elif defined __has_builtin
#		define HAS_BUILTIN(name) __has_builtin(name)
#	else
#		define HAS_BUILTIN(name) 0
#	endif /* has_builtin */

#	if defined __glibc_unlikely && defined __glibc_likely
/**
 * @anchor spec_likely
 * @brief Hint that a branch condition is expected to be true.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; macro parameter is `x`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; `x` is evaluated exactly once in each expansion.
 * @par Threading and Reentrancy:
 *   Compile-time hint; no runtime state.
 * @note Falls back to plain `(x)` when no builtin is available.
 */

#		define likely(x)   __glibc_likely(x)
/**
 * @anchor spec_unlikely
 * @brief Hint that a branch condition is expected to be false.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; macro parameter is `x`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; `x` is evaluated exactly once in each expansion.
 * @par Threading and Reentrancy:
 *   Compile-time hint; no runtime state.
 * @note Falls back to plain `(x)` when no builtin is available.
 */

#		define unlikely(x) __glibc_unlikely(x)
#	elif ((defined __GNUC__ && (__GNUC__ >= 3)) || defined __clang__) && HAS_BUILTIN(__builtin_expect)
#		define likely(x)   __builtin_expect((x), 1)
#		define unlikely(x) __builtin_expect((x), 0)
#	else
#		define likely(x)   (x)
#		define unlikely(x) (x)
#	endif /* unlikely */

/**
 * @anchor spec_ATTR_INLINE
 * @brief Portable always-inline attribute spelling.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; no parameters.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; affects compilation only.
 * @par Threading and Reentrancy:
 *   Compile-time attribute.
 * @note Resolves to `__inline`, `inline`, or empty depending on compiler support.
 */

#	ifndef ATTR_INLINE
#		ifdef __inline
#			define ATTR_INLINE __inline
#		elif (defined __cplusplus || (defined __STDC_VERSION__ && __STDC_VERSION__ >= 199901L))
#			define ATTR_INLINE inline
#		else
#			define ATTR_INLINE
#		endif
#	endif

#	ifdef __glibc_has_attribute
/**
 * @anchor spec_HAS_ATTRIBUTE
 * @brief Detect compiler support for a named attribute with a portable fallback.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; macro parameter is `attr`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; compile-time detection only.
 * @par Threading and Reentrancy:
 *   Compile-time configuration.
 * @note Uses `__glibc_has_attribute`, `__has_attribute`, then `0`.
 */

#		define HAS_ATTRIBUTE(attr) __glibc_has_attribute(attr)
#	elif defined __has_attribute
#		define HAS_ATTRIBUTE(attr) __has_attribute(attr)
#	else
#		define HAS_ATTRIBUTE(attr) 0
#	endif /* has_attribute */

#	ifdef __attribute_maybe_unused__
/**
 * @anchor spec_ATTR_MAYBE_UNUSED
 * @brief Portable maybe-unused attribute spelling.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; no parameters.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; suppresses -Wunused diagnostics at compile time.
 * @par Threading and Reentrancy:
 *   Compile-time attribute.
 * @note Used on static helpers that may be absent in some feature configurations.
 */

#		define ATTR_MAYBE_UNUSED __attribute_maybe_unused__
#	elif HAS_ATTRIBUTE(__unused__)
#		define ATTR_MAYBE_UNUSED __attribute__((__unused__))
#	else
#		define ATTR_MAYBE_UNUSED
#	endif

/**
 * @anchor spec_MAX
 * @brief Select the larger of two values.
 *
 * @pre N/A (macro); operands must be comparable without side effects.
 * @param N/A Not a function; macro parameters are `x` and `y`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None beyond operand evaluation; an operand may be evaluated twice.
 * @par Threading and Reentrancy:
 *   Pure expression when operands are pure.
 * @note Avoid arguments with side effects.
 */

#	define MAX(x, y)    (((x) > (y)) ? (x) : (y))
/**
 * @anchor spec_MIN
 * @brief Select the smaller of two values.
 *
 * @pre N/A (macro); operands must be comparable without side effects.
 * @param N/A Not a function; macro parameters are `x` and `y`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None beyond operand evaluation; an operand may be evaluated twice.
 * @par Threading and Reentrancy:
 *   Pure expression when operands are pure.
 * @note Used by b_write_date to clamp the date countdown to 65535 seconds.
 */

#	define MIN(x, y)    (((x) < (y)) ? (x) : (y))
/**
 * @anchor spec_S_LEN
 * @brief Byte length of a string literal excluding its trailing NUL.
 *
 * @pre N/A (macro); argument is a string literal.
 * @param N/A Not a function; macro parameter is `s`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Compile-time constant expression.
 * @note Wrong for runtime pointers; used by b_write_mic_exists and b_write_date for literal table widths.
 */

#	define S_LEN(s)     (sizeof(s) - 1)
/**
 * @anchor spec_S_LITERAL
 * @brief Expand a literal into pointer and length arguments.
 *
 * @pre N/A (macro); argument is a string literal.
 * @param N/A Not a function; macro parameter is `s`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Compile-time expansion; no synchronization.
 * @note Equivalent to `s, S_LEN(s)`; convenient for pointer/length APIs.
 */

#	define S_LITERAL(s) s, S_LEN(s)
/**
 * @anchor spec_LEN
 * @brief Return the element count of a fixed-size array.
 *
 * @pre N/A (macro); argument must be an array, not a decayed pointer.
 * @param N/A Not a function; macro parameter is `a`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Compile-time expression; reentrant.
 * @note Silent and wrong for pointers; only use with actual arrays.
 */

#	define LEN(a)       (sizeof(a) / sizeof((a)[0]))

#	ifdef __GLIBC_PREREQ
/**
 * @anchor spec_XGLIBC_PREREQ
 * @brief Check glibc version with a portable fallback.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; macro parameters are `maj` and `min`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; compile-time feature gate.
 * @par Threading and Reentrancy:
 *   Compile-time configuration.
 * @note Uses `__GLIBC_PREREQ` where available, otherwise compares encoded versions.
 */

#		define XGLIBC_PREREQ(maj, min) __GLIBC_PREREQ(maj, min)
#	elif defined __GLIBC__
#		define XGLIBC_PREREQ(maj, min) ((__GLIBC__ << 16) + __GLIBC_MINOR__ >= ((maj) << 16) + (min))
#	endif

/**
 * @anchor spec_macros_have_features
 * @brief Grouped compile-time feature gates for optional libc/OS facilities.
 *
 * @details Covers `HAVE_POPEN`, `HAVE_PCLOSE`, `HAVE_FILENO`, `HAVE_STPCPY`,
 *          `HAVE_MEMMEM`, `HAVE_MEMRCHR`, `HAVE_STRCHRNUL`, `HAVE_WMEMPCPY`,
 *          `HAVE_MEMPCPY`, `HAVE_STRCASESTR`, `HAVE_PROCFS`, `HAVE_SYSINFO`,
 *          `HAVE_SYSFS`, `HAVE_PROCFS_PID_COMM` and `HAVE_POWERCAP`.
 * @pre N/A (macro group).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; selects which block code is compiled.
 * @par Threading and Reentrancy:
 *   Immutable compile-time configuration.
 * @note These gates drive the conditional compilation paths documented in b_write_mic_exists,
 *       b_read_cpu_usage_power, b_write_cpu_temp, b_write_gpu_temp, b_proc_name_match, b_proc_exist, b_write_shell, b_write_webcam_on and b_audio_alsa_speaker, b_audio_alsa_mic, fd_cpu_usage, fd_cpu_usage_power, fd_cpu_temp, last, last_energy, energy_max_range, last_clock, b_statvfs, b_mountpoint, b_statvfs_time, b_mountpoint_root_fd, b_mountpoint_home_fd, b_gpu, b_gpu_temp_bfs, b_gpu_temp_fd, b_obs_recording_pid, b_obs_open_pid, fd_ram, b_meminfo, b_meminfo_time, b_meminfo_sz, utc_off, g_tm.
 */

#	if (defined __GLIBC__ && (__GLIBC__ < 2 || __GLIBC__ == 2 && __GLIBC_MINOR__ <= 19) && defined _BSD_SOURCE || defined _SVID_SOURCE) \
	|| (defined _POSIX_C_SOURCE && (_POSIX_C_SOURCE - 0) >= 2)
#		define HAVE_POPEN  1
#		define HAVE_PCLOSE 1
#	endif

#	ifdef _POSIX_C_SOURCE
#		define HAVE_FILENO 1
#	endif

#	if XGLIBC_PREREQ(2, 10) && (_POSIX_C_SOURCE - 0) >= 200809L \
	|| defined _GNU_SOURCE
#		define HAVE_STPCPY 1
#	endif

#	ifdef _GNU_SOURCE
#		define HAVE_MEMMEM     1
#		define HAVE_MEMRCHR    1
#		define HAVE_STRCHRNUL  1
#		define HAVE_WMEMPCPY   1
#		define HAVE_MEMPCPY    1
#		define HAVE_STRCASESTR 1
#	endif

/* Unlocked-stdio wrappers removed: none were reachable (the
 * USE_UNLOCKED_IO* gates were never defined) and several referenced
 * nonexistent functions. Reintroduce deliberately if ever needed. */
/**
 * @anchor spec_io_fileno
 * @brief Portable wrapper around `fileno(FILE *)`.
 *
 * @pre N/A (macro); `stream` is a valid open stream.
 * @param N/A Not a function; macro parameter is `stream`.
 * @return N/A Not a function; expands to the underlying fd.
 * @post N/A.
 *
 * @par Side Effects:
 *   None beyond calling `fileno`.
 * @par Threading and Reentrancy:
 *   Reentrant for distinct streams.
 * @note Used by b_write_shell to obtain the pipe fd from `popen`.
 */

#	define io_fileno(stream) fileno(stream)

#	ifdef __linux__
#		define HAVE_PROCFS   1
#		define HAVE_SYSINFO  1
#		define HAVE_SYSFS    1
#		include <linux/version.h>
#		if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 33)
#			define HAVE_PROCFS_PID_COMM 1
#		endif
#		if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 24)
#			define HAVE_POWERCAP 1
#		endif
#	endif

#endif /* MACROS_H */
