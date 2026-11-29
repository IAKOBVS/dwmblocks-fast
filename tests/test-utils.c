/* SPDX-License-Identifier: ISC */
/* tests/test-utils.c — direct utils.h contract tests (P/N/B matrix).
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-utils-bin tests/test-utils.c
 */

#define _GNU_SOURCE 1
#include "test-support.h"

#include <limits.h>

#include "../utils.h"

/* spec_u_ulltoa_p / spec_u_utoa_p */
static void
test_ulltoa(void)
{
	printf("  [utils 1] u_ulltoa_p / u_utoa_p boundaries           ... ");
	char buf[32];
	char *end;

	end = u_ulltoa_p(0, buf);
	TEST_CHECK_STR(buf, "0", "ulltoa(0)");
	TEST_CHECK_EQ(*end, '\0', "u_ulltoa_p returns pointer at NUL");

	end = u_utoa_p(UINT_MAX, buf);
	TEST_CHECK_STR(buf, "4294967295", "utoa(UINT_MAX)");
	TEST_CHECK_EQ(end - buf, 10, "utoa end pointer offset");

	end = u_ulltoa_p(ULLONG_MAX, buf);
	TEST_CHECK_STR(buf, "18446744073709551615", "ulltoa(ULLONG_MAX)");
	TEST_CHECK_EQ(end - buf, 20, "maximum 20 digits");
	TEST_CHECK_EQ(*end, '\0', "ulltoa terminator");
}

/* spec_u_utoa_le2_p / spec_u_utoa_le3_p */
static void
test_fixed_width(void)
{
	printf("  [utils 2] u_utoa_le2_p / u_utoa_le3_p widths            ... ");
	char buf[8];
	char *end;

	end = u_utoa_le2_p(0, buf);
	TEST_CHECK_STR(buf, "0", "le2(0)");
	TEST_CHECK_EQ(end - buf, 1, "le2(0) width");
	u_utoa_le2_p(9, buf);
	TEST_CHECK_STR(buf, "9", "le2(9)");
	end = u_utoa_le2_p(99, buf);
	TEST_CHECK_STR(buf, "99", "le2(99)");
	TEST_CHECK_EQ(end - buf, 2, "le2(99) width");

	end = u_utoa_le3_p(10, buf);
	TEST_CHECK_STR(buf, "10", "le3(10)");
	TEST_CHECK_EQ(end - buf, 2, "le3(10) width");
	end = u_utoa_le3_p(100, buf);
	TEST_CHECK_STR(buf, "100", "le3(100)");
	TEST_CHECK_EQ(end - buf, 3, "le3(100) width");
	end = u_utoa_le3_p(999, buf);
	TEST_CHECK_STR(buf, "999", "le3(999)");
	TEST_CHECK_EQ(end - buf, 3, "le3(999) width");
	/* Values above 999 are outside the contract; callers must use
	 * u_utoa_p (assert catches violations in debug builds). */
}

/* spec_u_isdigit */
static void
test_isdigit(void)
{
	printf("  [utils 3] u_isdigit accepts only ASCII 0-9              ... ");
	for (int c = '0'; c <= '9'; ++c)
		TEST_CHECK(u_isdigit(c), "digit accepted");
	TEST_CHECK(!u_isdigit('/'), "slash rejected");
	TEST_CHECK(!u_isdigit(':'), "colon rejected");
	TEST_CHECK(!u_isdigit(-1), "negative int rejected");
	TEST_CHECK(!u_isdigit(256), "unsigned char boundary rejected");
}

/* spec_u_strtoull10 / spec_u_strtou10 / spec_u_atoull10 / spec_u_atou10 */
static void
test_parse(void)
{
	printf("  [utils 4] decimal parsers and end pointers              ... ");
	const char *end;

	TEST_CHECK_EQ(u_strtoull10("12345x", &end), 12345, "strtoull decimal run");
	TEST_CHECK_STR(end, "x", "strtoull end pointer");
	TEST_CHECK_EQ(u_strtoull10("", &end), 0, "empty string parses zero");
	TEST_CHECK_STR(end, "", "empty string end pointer stays at start");
	TEST_CHECK_EQ(u_strtoull10("00042", &end), 42, "leading zeros");
	TEST_CHECK(u_strtoull10("18446744073709551615", &end) == ULLONG_MAX,
	           "full 64-bit parse");

	TEST_CHECK_EQ(u_strtou10("4294967295", &end), 4294967295ULL, "UINT_MAX parse");
	TEST_CHECK_STR(end, "", "u_strtou10 consumes all digits");
	TEST_CHECK_EQ(u_atoull10("77 trailing"), 77, "atoull leading digits");
	TEST_CHECK_EQ(u_atoull10("nope"), 0, "non-digit prefix yields zero");
	TEST_CHECK_EQ(u_atou10("4294967295x"), 4294967295ULL, "atou10 UINT_MAX");
}

/* spec_u_stpcpy_len / spec_u_mempcpy / spec_u_stpcpy */
static void
test_copy(void)
{
	printf("  [utils 5] copy helpers return the correct end pointer   ... ");
	char dst[16];
	char *end;

	end = u_stpcpy_len(dst, "abcdef", 3);
	TEST_CHECK_STR(dst, "abc", "stpcpy_len copied exactly n bytes");
	TEST_CHECK_EQ(*end, '\0', "stpcpy_len terminates");
	end = u_stpcpy_len(dst, "ignored", 0);
	TEST_CHECK_EQ(end, dst, "n==0 returns dst");
	TEST_CHECK_EQ(*dst, '\0', "n==0 terminates");

	end = u_mempcpy(dst, "xy\0z", 4);
	TEST_CHECK_EQ(end - dst, 4, "mempcpy return offset");
	TEST_CHECK_EQ(dst[2], '\0', "mempcpy copies embedded NUL");
	TEST_CHECK_EQ(dst[3], 'z', "mempcpy copies bytes after NUL");

	end = u_stpcpy(dst, "");
	TEST_CHECK_EQ(end, dst, "empty stpcpy returns dst");
	end = u_stpcpy(dst, "longer-string");
	TEST_CHECK_STR(dst, "longer-string", "stpcpy content");
	TEST_CHECK_EQ(*end, '\0', "stpcpy terminator");
}

/* spec_u_strstr_len */
static void
test_strstr_len(void)
{
	printf("  [utils 6] u_strstr_len respects explicit lengths        ... ");
	const char *hs = "prefix-needle-suffix";

	TEST_CHECK_STR(u_strstr_len(hs, strlen(hs), "needle", 6),
	               "needle-suffix", "needle found inside bounded haystack");
	TEST_CHECK(u_strstr_len(hs, 6, "needle", 6) == NULL,
	           "needle outside bounded haystack not found");
	TEST_CHECK(u_strstr_len(hs, strlen(hs), "absent", 6) == NULL,
	           "missing needle returns NULL");
	TEST_CHECK(u_strstr_len(hs, strlen(hs), "prefix", 6) == hs,
	           "needle at start");
}

/* spec_u_humanize / spec_u_write_humanized */
static void
test_humanize(void)
{
	printf("  [utils 7] humanized boundaries 1024^n                   ... ");
	struct { unsigned long long in; const char *out; } cases[] = {
		{ 0ULL, "0" }, { 1023ULL, "1023" }, { 1024ULL, "1K" },
		{ U_MIB - 1, "1023K" }, { U_MIB, "1M" },
		{ U_GIB, "1G" }, { U_TIB, "1T" }, { U_PIB, "1P" },
		{ U_EIB, "1E" },
	};
	char buf[32];
	unsigned long long size;
	char *end;

	for (size_t i = 0; i < LEN(cases); ++i) {
		size = cases[i].in;
		TEST_CHECK((size < U_KIB && u_humanize(&size) == '\0') ||
		           (size >= U_KIB && u_humanize(&size) != '\0'),
		           "u_humanize unit selection");
		end = u_write_humanized(buf, cases[i].in);
		TEST_CHECK_STR(buf, cases[i].out, "u_write_humanized value");
		TEST_CHECK_EQ(*end, '\0', "u_write_humanized terminator");
	}
	size = 512;
	TEST_CHECK_EQ(u_humanize(&size), '\0', "below KiB has no unit");
	TEST_CHECK_EQ(size, 512ULL, "below KiB leaves size unchanged");
}

/* spec_LEN spec_S_LEN spec_MIN spec_MAX spec_S_LITERAL spec_U_units
 * spec_likely spec_unlikely spec_io_fileno */
static void
test_macros(void)
{
	printf("  [utils 8] LEN / S_LEN / MIN / MAX macros                 ... ");
	int a[] = { 1, 2, 3, 4 };
	TEST_CHECK_EQ(LEN(a), 4, "LEN");
	TEST_CHECK_EQ(S_LEN("hello"), 5, "S_LEN");
	TEST_CHECK_EQ(MIN(3, 7), 3, "MIN");
	TEST_CHECK_EQ(MAX(3, 7), 7, "MAX");
	struct { const char *text; size_t len; } literal = { S_LITERAL("literal") };
	TEST_CHECK_STR(literal.text, "literal", "S_LITERAL text");
	TEST_CHECK_EQ(literal.len, 7, "S_LITERAL length");
	TEST_CHECK_EQ(U_KIB, 1024ULL, "U_KIB value");
	TEST_CHECK(likely(1) && !likely(0), "likely preserves truth");
	TEST_CHECK(unlikely(1) && !unlikely(0), "unlikely preserves truth");
	TEST_CHECK_EQ(io_fileno(stdin), fileno(stdin), "io_fileno forwards fileno");
}

int
main(void)
{
	printf("dwmblocks-fast utils contract tests\n");
	printf("===================================\n\n");

	test_ulltoa();
	test_fixed_width();
	test_isdigit();
	test_parse();
	test_copy();
	test_strstr_len();
	test_humanize();
	test_macros();

	TEST_REPORT("utils");
	return test_nfail ? 1 : 0;
}
