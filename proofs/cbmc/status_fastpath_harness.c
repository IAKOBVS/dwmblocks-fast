/* CBMC harness for g_status_get's single-row fast path
 * (dwmblocks-fast.c:1245-1254), checked on the real translation unit.
 *
 * Setup models the cached layout a preceding full rebuild leaves behind:
 *   g_status_idx[i]    = sum_{j<i}(|pad_left_j| + len_j + |pad_right_j|)
 *   g_status_str_len   = |G_STATUS_PAD_LEFT| + sum_j(...) + |G_STATUS_PAD_RIGHT|
 * and the caller invariant for the fast path: exactly one block changed, no
 * length changed (g_status_changed == 1, g_status_changed_len == 0), and that
 * block's row is non-empty (a zero-length row never counts as changed, see
 * g_internal_getcmds). The buffer and block rows are havoc'd.
 *
 * Goals checked:
 *   - the returned end is the cached total and the total is unchanged;
 *   - every cached offset is unchanged and stays < G_STATUSLEN;
 *   - the memcpy span is exactly row k's content span, inside the total;
 *   - no byte outside that span changes (earlier rows included);
 *   - the span holds row k's rendered bytes afterwards;
 *   - g_status_start_idx is reset.
 *
 * Bounds: NBLOCKS = LEN(g_statusblocks); pad lengths <= 3; row content
 * lengths <= 4 (SMALL_MODEL_BLEN - the layout property is independent of
 * the row length, the bound only keeps the symbolic write chain short);
 * --unwind 40 covers every loop. Assumptions: the cached-layout invariant above, the
 * caller invariants above, and blen[k] > 0. No production code is modified;
 * main is renamed only to include the TU.
 */
#include "cprover_stubs.h"

#define main dwmblocks_main
#include "../../dwmblocks-fast.c"
#undef main

enum { NBLOCKS = LEN(g_statusblocks), SMALL_MODEL_BLEN = 4 };

int main(void)
{
	static char pads_l[NBLOCKS][4];
	static char pads_r[NBLOCKS][4];
	unsigned int len_l[NBLOCKS];
	unsigned int len_r[NBLOCKS];
	unsigned int blen[NBLOCKS];
	unsigned int off = 0;
	unsigned int k;

	for (unsigned int i = 0; i < NBLOCKS; ++i) {
		__CPROVER_assume(len_l[i] <= 3);
		__CPROVER_assume(len_r[i] <= 3);
		__CPROVER_assume(blen[i] <= SMALL_MODEL_BLEN);
		pads_l[i][len_l[i]] = '\0';
		pads_r[i][len_r[i]] = '\0';
		b_statuses[i].pad_left = pads_l[i];
		b_statuses[i].pad_right = pads_r[i];
		b_statusblocks_len[i] = (unsigned char)blen[i];
		g_status_idx[i] = off;
		off += len_l[i] + blen[i] + len_r[i];
	}
	const unsigned int total = S_LEN(G_STATUS_PAD_LEFT) + off + S_LEN(G_STATUS_PAD_RIGHT);
	__CPROVER_assume(total < G_STATUSLEN);
	g_status_str_len = total;

	__CPROVER_assume(k < NBLOCKS);
	__CPROVER_assume(blen[k] > 0);
	g_status_start_idx = k;
	g_status_changed = 1;
	g_status_changed_len = 0;

	__CPROVER_havoc_object(g_statusblocks);
	__CPROVER_havoc_object(g_status_str);

	unsigned int idx_before[NBLOCKS];
	memcpy(idx_before, g_status_idx, sizeof idx_before);
	char before[G_STATUSLEN];
	__CPROVER_array_replace(before, g_status_str);

	char *const end = g_status_get(g_status_str);

	const unsigned int p = S_LEN(G_STATUS_PAD_LEFT);
	const unsigned int w0 = p + idx_before[k] + len_l[k];
	const unsigned int w1 = w0 + blen[k];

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

	/* The only bytes that may change are row k's content span [w0, w1).
	 * Checked byte by byte (a symbolic-length memcpy here explodes the
	 * formula): every index below the span (earlier rows included) and
	 * every index from the span end to the total must be unchanged. */
	for (unsigned int i = 0; i < total; ++i) {
		if (i < w0 || i >= w1)
			__CPROVER_assert(g_status_str[i] == before[i],
			                 "no byte outside row k's content span changes (earlier rows untouched)");
	}
	for (unsigned int j = 0; j < blen[k]; ++j)
		__CPROVER_assert(g_status_str[w0 + j] == g_statusblocks[k][j], "row k content patched");
	return 0;
}
