/* Shrunk CBMC harness for g_status_get's single-row fast path
 * (dwmblocks-fast.c:1245-1254), checked on the real translation unit.
 *
 * Same invariants as status_fastpath_harness.c, but the model is kept small
 * enough for SAT:
 *   - only the first NSMALL rows are modelled; every later row is empty
 *     (len_l = len_r = blen = 0, empty pads), so the cached offsets are still
 *     the prefix sums of a full rebuild over all NBLOCKS rows;
 *   - the changed row index k is a compile-time constant, one run per k
 *     (-DK=0,1,2), so no symbolic indexing of the row table is needed;
 *   - the cached total is bounded (SMALLTOTAL), and only the live prefix of
 *     g_status_str is nondeterministic (the fast path never touches the rest).
 *
 * Goals checked (per run):
 *   - the returned end is the cached total and the total is unchanged;
 *   - every cached offset is unchanged and stays < G_STATUSLEN;
 *   - the memcpy span is exactly row k's content span, inside the total;
 *   - no byte outside that span changes (earlier rows included);
 *   - the span holds row k's rendered bytes afterwards;
 *   - g_status_start_idx is reset.
 *
 * Bounds: NSMALL = 3, pad lengths <= 3, row content lengths <= 4,
 * total <= SMALLTOTAL = 24, --unwind 30. Assumptions: the cached-layout
 * invariant above, the fast-path caller invariants (g_status_changed == 1,
 * g_status_changed_len == 0, blen[k] > 0). No production code is modified;
 * main is renamed only to include the TU.
 */
#include "cprover_stubs.h"

#define main dwmblocks_main
#include "../../dwmblocks-fast.c"
#undef main

#ifndef K
#	define K 0
#endif
#ifndef PL
#	define PL 0
#endif

enum { NBLOCKS = LEN(g_statusblocks), NSMALL = 3, SMALL_MODEL_BLEN = 4, SMALLTOTAL = 24 };

int main(void)
{
	static char pads_l[NSMALL][4];
	static char pads_r[NSMALL][4];
	unsigned int len_l[NBLOCKS];
	unsigned int len_r[NBLOCKS];
	unsigned int blen[NBLOCKS];
	unsigned int off = 0;

	for (unsigned int i = 0; i < NBLOCKS; ++i) {
		if (i < NSMALL) {
			/* Pad lengths are a fixed constant PL per run: a symbolic
			 * strlen inside g_status_get makes the formula blow up. */
			len_l[i] = PL;
			len_r[i] = PL;
			__CPROVER_assume(blen[i] <= SMALL_MODEL_BLEN);
			for (unsigned int j = 0; j < PL; ++j)
				pads_l[i][j] = 'L';
			pads_l[i][PL] = '\0';
			for (unsigned int j = 0; j < PL; ++j)
				pads_r[i][j] = 'R';
			pads_r[i][PL] = '\0';
			b_statuses[i].pad_left = pads_l[i];
			b_statuses[i].pad_right = pads_r[i];
		} else {
			len_l[i] = 0;
			len_r[i] = 0;
			blen[i] = 0;
			b_statuses[i].pad_left = "";
			b_statuses[i].pad_right = "";
		}
		b_statusblocks_len[i] = (unsigned char)blen[i];
		g_status_idx[i] = off;
		off += len_l[i] + blen[i] + len_r[i];
	}
	const unsigned int total = S_LEN(G_STATUS_PAD_LEFT) + off + S_LEN(G_STATUS_PAD_RIGHT);
	__CPROVER_assume(total <= SMALLTOTAL);
	__CPROVER_assume(total < G_STATUSLEN);
	g_status_str_len = total;

	__CPROVER_assume(K < NSMALL);
	__CPROVER_assume(blen[K] > 0);
	g_status_start_idx = K;
	g_status_changed = 1;
	g_status_changed_len = 0;

	/* Only the live prefix is nondeterministic; the tail is never written by
	 * the fast path. */
	for (unsigned int i = 0; i < SMALLTOTAL; ++i) {
		char c;
		g_status_str[i] = c;
	}
	for (unsigned int i = 0; i < NSMALL; ++i)
		for (unsigned int j = 0; j < SMALL_MODEL_BLEN; ++j) {
			char c;
			g_statusblocks[i][j] = c;
		}

	char before[SMALLTOTAL];
	for (unsigned int i = 0; i < SMALLTOTAL; ++i)
		before[i] = g_status_str[i];

	unsigned int idx_before[NBLOCKS];
	memcpy(idx_before, g_status_idx, sizeof idx_before);

	char *const end = g_status_get(g_status_str);

	const unsigned int p = S_LEN(G_STATUS_PAD_LEFT);
	const unsigned int w0 = p + idx_before[K] + len_l[K];
	const unsigned int w1 = w0 + blen[K];

	__CPROVER_assert(end == g_status_str + total, "fast path returns the cached total");
	__CPROVER_assert(g_status_str_len == total, "cached total unchanged");
	__CPROVER_assert(g_status_start_idx == (unsigned int)-1, "start index reset after the pass");
	__CPROVER_assert(end >= g_status_str && (unsigned int)(end - g_status_str) < G_STATUSLEN,
	                 "returned end within G_STATUSLEN");
	__CPROVER_assert(w1 <= total, "memcpy span inside the cached total");

	for (unsigned int i = 0; i < NBLOCKS; ++i) {
		__CPROVER_assert(g_status_idx[i] == idx_before[i], "cached offset unchanged by the fast path");
		__CPROVER_assert(g_status_idx[i] < G_STATUSLEN, "cached offset stays within G_STATUSLEN");
	}

	for (unsigned int i = 0; i < total; ++i) {
		if (i < w0 || i >= w1)
			__CPROVER_assert(g_status_str[i] == before[i],
			                 "no byte outside row k's content span changes (earlier rows untouched)");
	}

	for (unsigned int j = 0; j < blen[K]; ++j)
		__CPROVER_assert(g_status_str[w0 + j] == g_statusblocks[K][j], "row k content patched");
	return 0;
}
