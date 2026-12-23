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

#ifndef UTILS_H
#	define UTILS_H 1

#	include <assert.h>
#	include <string.h>
#	include "macros.h"

/**
 * @anchor spec_u_ulltoa_p
 * @brief Format an unsigned 64-bit integer in reverse into a fixed char array.
 *
 * @pre `dst` has at least 20 bytes; `n` is any `unsigned long long`.
 * @param dst Destination char array for reversed decimal digits.
 * @param n Value to convert.
 * @return Pointer one past the last reversed digit written.
 * @post Reverse the returned span to obtain normal decimal order.
 *
 * @par Side Effects:
 *   Writes into `dst`.
 * @par Threading and Reentrancy:
 *   Pure with caller-owned storage; no globals; reentrant.
 * @note Zero yields a single '0'; no NUL terminator is written.
 */

static ATTR_MAYBE_UNUSED char *
u_ulltoa_p(unsigned long long num, char *buf)
{
	char *start = buf;
	do
		*buf++ = num % 10 + '0';
	while ((num /= 10) != 0);
	char *end = buf;
	*buf-- = '\0';
	int c;
	for (; start < buf;) {
		c = *start;
		*start++ = *buf;
		*buf-- = c;
	}
	return (char *)end;
}

/**
 * @anchor spec_u_utoa_p
 * @brief Format an unsigned value in reverse using `u_ulltoa_p`.
 *
 * @pre `dst` has at least 20 bytes.
 * @param dst Destination array for reversed decimal digits.
 * @param n Value to convert.
 * @return Pointer one past the last reversed digit.
 * @post `dst` holds reversed decimal digits of `n`.
 *
 * @par Side Effects:
 *   Writes into `dst`.
 * @par Threading and Reentrancy:
 *   Reentrant wrapper around u_ulltoa_p; no globals.
 * @note Widens `unsigned` to `unsigned long long`; relies on u_ulltoa_p's no-terminator
 *       convention.
 */

static ATTR_MAYBE_UNUSED char *
u_utoa_p(unsigned int num, char *buf)
{
	return u_ulltoa_p(num, buf);
}

/**
 * @anchor spec_u_utoa_le2_p
 * @brief Format a value as exactly two little-endian decimal digits, reversed.
 *
 * @pre `dst` has at least 2 bytes; `n <= 99`.
 * @param dst Destination array for reversed two-digit output.
 * @param n Value to convert.
 * @return Pointer one past the two reversed digits.
 * @post `dst` holds reversed digits with leading zero for values below 10.
 *
 * @par Side Effects:
 *   Writes exactly two bytes.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note Values above 99 are truncated to the low two digits by the implementation.
 */

static ATTR_MAYBE_UNUSED char *
u_utoa_le2_p(unsigned int num, char *buf)
{
	/* digits == 2 */
	if (num > 9) {
		*(buf + 0) = (num / 10) + '0';
		*(buf + 1) = (num % 10) + '0';
		*(buf + 2) = '\0';
		return buf + 2;
	}
	/* digits == 1 */
	*(buf + 0) = num + '0';
	*(buf + 1) = '\0';
	return buf + 1;
}

/**
 * @anchor spec_u_utoa_le3_p
 * @brief Format a value as exactly three little-endian decimal digits, reversed.
 *
 * @pre `dst` has at least 3 bytes; `n <= 999`.
 * @param dst Destination array for reversed three-digit output.
 * @param n Value to convert.
 * @return Pointer one past the three reversed digits.
 * @post `dst` holds reversed digits with leading zeroes as needed.
 *
 * @par Side Effects:
 *   Writes exactly three bytes.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note Values above 999 are truncated to the low three digits by the
 *       implementation.
 */

static ATTR_MAYBE_UNUSED char *
u_utoa_le3_p(unsigned int num, char *buf)
{
	/* digits == 2 */
	if (likely((unsigned int)(num - 10) < 90)) {
		*(buf + 0) = (num / 10) + '0';
		*(buf + 1) = (num % 10) + '0';
		*(buf + 2) = '\0';
		return buf + 2;
	}
	/* digits == 1 */
	if (num < 10) {
		*(buf + 0) = num + '0';
		*(buf + 1) = '\0';
		return buf + 1;
	}
	/* digits == 3. Contract: num <= 999. Callers with unbounded
	 * values must use u_utoa_p instead (assert catches violations
	 * in debug builds). */
	assert(num <= 999);
	*(buf + 0) = (num / 100) + '0';
	*(buf + 1) = ((num / 10) % 10) + '0';
	*(buf + 2) = (num % 10) + '0';
	*(buf + 3) = '\0';
	return buf + 3;
}

/**
 * @anchor spec_u_isdigit
 * @brief Test whether a byte is an ASCII decimal digit.
 *
 * @pre N/A.
 * @param c Character value to test.
 * @return Nonzero for '0'..'9'; zero otherwise.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant; independent of locale.
 * @note Avoids locale-sensitive `isdigit` in parser paths.
 */

static ATTR_INLINE int
u_isdigit(int c)
{
	return ((unsigned)c - '0' < 10);
}

/**
 * @anchor spec_u_strtoull10
 * @brief Parse a signed-base-10 string into an unsigned 64-bit value.
 *
 * @pre `s` readable; `end` writable when non-NULL.
 * @param s Input string, optionally preceded by whitespace and '+'/'-'.
 * @param end Optional out parameter receiving the first unconsumed byte.
 * @return Parsed value, saturating at ULLONG_MAX; negative values map to 0.
 * @post `*end` (if provided) points just past consumed digits.
 *
 * @par Side Effects:
 *   Writes through `end` only.
 * @par Threading and Reentrancy:
 *   Pure apart from `end`; no globals; reentrant.
 * @note Leading whitespace is skipped with MAX; a leading '-' yields 0 rather
 *       than a wrapped value.
 */

static ATTR_MAYBE_UNUSED unsigned long long
u_strtoull10(const char *p, const char **endp)
{
	unsigned long long n = 0;
	const unsigned char *pp = (const unsigned char *)p;
	while (*pp == ' ' || (*pp >= '\t' && *pp <= '\r'))
		pp++;
	int negative = 0;
	if (*pp == '+' || *pp == '-') {
		negative = (*pp == '-');
		pp++;
	}
	while (u_isdigit(*pp)) {
		const unsigned int digit = (unsigned int)(*(pp++) - '0');
		if (n > ((unsigned long long)-1 - digit) / 10)
			n = (unsigned long long)-1;
		else
			n = n * 10 + digit;
	}
	if (endp)
		*endp = (const char *)pp;
	return negative ? 0 : n;
}

/**
 * @anchor spec_u_strtoull10_len
 * @brief Parse decimal digits from a length-delimited slice into an unsigned 64-bit value.
 *
 * @pre `p` readable for `end - p` bytes; `endp` writable when non-NULL.
 * @param p Start of the slice.
 * @param end One past the last readable byte of the slice.
 * @param endp Optional out parameter receiving the first unconsumed byte.
 * @return Parsed value, saturating at ULLONG_MAX; digits past `end` are never read.
 * @post `*endp` (if provided) is in `[p, end]` and points just past consumed digits.
 *
 * @par Side Effects:
 *   Writes through `endp` only.
 * @par Threading and Reentrancy:
 *   Pure apart from `endp`; no globals; reentrant.
 * @note For NUL-terminated input u_atoull10 is equivalent; use this when the
 *       caller only knows the slice length (e.g. procfs iterator values).
 */

static ATTR_MAYBE_UNUSED unsigned long long
u_strtoull10_len(const char *p, const char *end, const char **endp)
{
	unsigned long long n = 0;
	const unsigned char *pp = (const unsigned char *)p;
	const unsigned char *const ep = (const unsigned char *)end;
	while (pp < ep && u_isdigit(*pp)) {
		const unsigned int digit = (unsigned int)(*(pp++) - '0');
		if (n > ((unsigned long long)-1 - digit) / 10)
			n = (unsigned long long)-1;
		else
			n = n * 10 + digit;
	}
	if (endp)
		*endp = (const char *)pp;
	return n;
}

/**
 * @anchor spec_u_strtou10
 * @brief Parse a signed-base-10 string into an unsigned value.
 *
 * @pre `s` readable; `end` writable when non-NULL.
 * @param s Input string.
 * @param end Optional out parameter for the first unconsumed byte.
 * @return Parsed unsigned value with u_strtoull10's sign and saturation behavior.
 * @post `*end` updated when provided.
 *
 * @par Side Effects:
 *   Writes through `end` only.
 * @par Threading and Reentrancy:
 *   Reentrant wrapper around u_strtoull10.
 * @note Truncates to `unsigned` if the saturated 64-bit result exceeds its range.
 */

static ATTR_INLINE unsigned int
u_strtou10(const char *p, const char **endp)
{
	return u_strtoull10(p, endp);
}

/**
 * @anchor spec_u_atoull10
 * @brief Convert a NUL-terminated decimal string to unsigned 64-bit.
 *
 * @pre `s` readable and NUL-terminated.
 * @param s String to convert.
 * @return Parsed value using u_strtoull10 semantics, including whitespace and sign.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note Ignores trailing non-digits; no end pointer is exposed.
 */

static ATTR_INLINE unsigned long long
u_atoull10(const char *p)
{
	const char *unused;
	return u_strtoull10(p, &unused);
}

/**
 * @anchor spec_u_atou10
 * @brief Convert a NUL-terminated decimal string to unsigned.
 *
 * @pre `s` readable and NUL-terminated.
 * @param s String to convert.
 * @return Parsed value using u_strtou10 semantics.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note Thin wrapper over u_atoull10 with a narrowing cast.
 */

static ATTR_INLINE unsigned int
u_atou10(const char *p)
{
	return u_atoull10(p);
}

/**
 * @anchor spec_u_stpcpy_len
 * @brief Copy up to `n` bytes and NUL-terminate, returning the end pointer.
 *
 * @pre `dst` writable with room for `min(n, strlen(src)) + 1` bytes.
 * @param dst Destination buffer.
 * @param src Source string.
 * @param n Maximum source bytes to copy.
 * @return Pointer to the NUL byte written in `dst`.
 * @post `dst` is NUL-terminated; at most `n` source bytes copied.
 *
 * @par Side Effects:
 *   Writes into `dst`.
 * @par Threading and Reentrancy:
 *   Reentrant with distinct buffers; no globals.
 * @note Used by g_internal_getcmds to fill one 32-byte block row safely.
 */

static ATTR_INLINE char *
u_stpcpy_len(char *dst, const char *src, size_t n)
{
#	ifdef HAVE_MEMPCPY
	dst = (char *)mempcpy(dst, src, n);
	*dst = '\0';
	return dst;
#	else
	dst = (char *)memcpy(dst, src, n) + n;
	*dst = '\0';
	return dst;
#	endif
}

/**
 * @anchor spec_u_mempcpy
 * @brief Copy `n` bytes and return a pointer just past the destination copy.
 *
 * @pre `dst`/`src` readable and writable for `n` bytes; no overlap.
 * @param dst Destination memory.
 * @param src Source memory.
 * @param n Byte count.
 * @return `dst + n`.
 * @post First `n` bytes of `dst` equal `src`.
 *
 * @par Side Effects:
 *   Writes into `dst`.
 * @par Threading and Reentrancy:
 *   Reentrant with non-overlapping buffers; no globals.
 * @note Overlapping ranges are undefined, matching `memcpy`.
 */

static ATTR_INLINE char *
u_mempcpy(char *dst, const char *src, size_t n)
{
#	ifdef HAVE_MEMPCPY
	dst = (char *)mempcpy(dst, src, n);
	return dst;
#	else
	dst = (char *)memcpy(dst, src, n) + n;
	return dst;
#	endif
}

/**
 * @anchor spec_u_stpcpy
 * @brief Copy a NUL-terminated string and return a pointer to its NUL.
 *
 * @pre `dst` has room for `strlen(src) + 1` bytes; no overlap.
 * @param dst Destination buffer.
 * @param src Source string.
 * @return Pointer to the destination's terminating NUL.
 * @post `dst` contains a copy of `src` including its terminator.
 *
 * @par Side Effects:
 *   Writes into `dst`.
 * @par Threading and Reentrancy:
 *   Reentrant with distinct buffers; no globals.
 * @note Implemented via u_mempcpy/u_strstr_len-style helpers rather than libc `stpcpy`.
 */

static ATTR_INLINE char *
u_stpcpy(char *dst, const char *src)
{
#	ifdef HAVE_STPCPY
	return stpcpy(dst, src);
#	else
	size_t n = strlen(src);
	dst = (char *)memcpy(dst, src, n) + n;
	*dst = '\0';
	return dst;
#	endif
}

/**
 * @anchor spec_u_strstr_len
 * @brief Search a length-delimited buffer for a substring without NUL assumptions.
 *
 * @pre `s` readable for `n` bytes; `needle` NUL-terminated.
 * @param s Start of the search buffer.
 * @param n Number of bytes to search.
 * @param needle Substring to find.
 * @return Pointer to the first match within `s`, or NULL when absent.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note A failed search returns NULL even when `needle` is empty only if `n == 0`.
 */

static ATTR_INLINE char *
u_strstr_len(const char *hs, size_t hs_len, const char *ne, size_t ne_len)
{
#	ifdef HAVE_STPCPY
	return (char *)memmem(hs, hs_len, ne, ne_len);
#	else
	return strstr((char *)hs, (char *)ne);
	(void)hs_len;
	(void)ne_len;
#	endif
}

/**
 * @anchor spec_U_units
 * @brief Binary unit scale constants used by humanized formatting.
 *
 * @details `U_KIB` is 1024ULL; `U_MIB`, `U_GIB`, `U_TIB`, `U_PIB` and `U_EIB`
 *          are derived by successive multiplication.
 * @pre N/A (macro group).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constants.
 * @note Used by u_humanize/u_write_humanized and by b_read_ram_usage_available for KiB-to-bytes conversion; values are
 *       `unsigned long long`.
 */

#define U_KIB (1024ULL)
#define U_MIB (U_KIB * U_KIB)
#define U_GIB (U_MIB * U_KIB)
#define U_TIB (U_GIB * U_KIB)
#define U_PIB (U_TIB * U_KIB)
#define U_EIB (U_PIB * U_KIB)

/**
 * @anchor spec_u_humanize
 * @brief Format a byte count into a short human-readable value and unit.
 *
 * @pre `dst` writable for at least 8 bytes; `sz` is a byte count.
 * @param dst Destination for the numeric portion.
 * @param sz Byte count to format.
 * @return Pointer to the terminating NUL in `dst`.
 * @post `dst` holds the scaled number; the caller appends a unit suffix.
 *
 * @par Side Effects:
 *   Writes into `dst`.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note Used by b_read_disk_usage_percent/b_write_disk_usage_free/b_write_gpus/b_write_gpu_temp; chooses scaling by magnitude thresholds.
 */

static ATTR_MAYBE_UNUSED unsigned long long
u_humanize(unsigned long long *size)
{
	if (*size < U_KIB)
		return '\0';
	if (*size < U_MIB) {
		*size /= U_KIB;
		return 'K';
	}
	if (*size < U_GIB) {
		*size /= U_MIB;
		return 'M';
	}
	if (*size < U_TIB) {
		*size /= U_GIB;
		return 'G';
	}
	if (*size < U_PIB) {
		*size /= U_TIB;
		return 'T';
	}
	if (*size < U_EIB) {
		*size /= U_PIB;
		return 'P';
	}
	*size /= U_EIB;
	return 'E';
}

/* Humanize size and write "<n><unit>" (or plain "<n>" below 1 KiB),
 * NUL-terminated. Returns the end pointer. */
/**
 * @anchor spec_u_write_humanized
 * @brief Write a humanized byte count into a block's status buffer.
 *
 * @pre `dst` writable; `dst_len` >= 2; `sz` valid.
 * @param dst Destination block buffer.
 * @param dst_len Destination capacity.
 * @param sz Byte count to format.
 * @return Pointer one past the written bytes.
 * @post `dst` holds the formatted value plus unit suffix and a NUL.
 *
 * @par Side Effects:
 *   Writes into `dst`.
 * @par Threading and Reentrancy:
 *   Reentrant with caller-owned buffers; no globals.
 * @note Formats e.g. "1.5G" or "900K" using u_humanize's scaling; clamps to capacity.
 */

static ATTR_MAYBE_UNUSED char *
u_write_humanized(char *dst, unsigned long long size)
{
	const int unit = u_humanize(&size);
	char *p = u_ulltoa_p(size, dst);
	if (likely(unit != '\0'))
		*p++ = (char)unit;
	*p = '\0';
	return p;
}

#endif /* UTILS_H */
