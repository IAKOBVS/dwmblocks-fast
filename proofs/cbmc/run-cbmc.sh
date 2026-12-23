#!/bin/sh
# Run the dwmblocks-fast CBMC harnesses. No build artifacts are produced.
#
# Verified at HEAD 5cf8e48 (CBMC 6.11.0):
#   value_get_harness:    VERIFICATION SUCCESSFUL (the overrun documented in
#     an earlier revision was fixed by ef76c0d "bound value lookups to the
#     slice end").
#   value_getull_harness: VERIFICATION SUCCESSFUL.
#   strtoull_len_overflow_harness: expected FAILURE of
#     main.assertion.2 - u_strtoull10 saturates on overflow while
#     u_strtoull10_len wraps modulo 2^64 (utils.h:217 vs :253).
#   strtoull_len_saturation_harness: VERIFICATION SUCCESSFUL - concrete N3
#     witness (2^64 saturates to ULLONG_MAX vs wraps to 0) and fix-model check.
#   strtoull_len_bound_harness: MAXLEN 19 - accumulator overflow unreachable
#     (only u_isdigit's deliberate unsigned wrap fails); MAXLEN 20 -
#     accumulator overflow reachable (N3).
set -u
dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
echo "== b_proc_value_get =="
cbmc --unwind 12 --bounds-check --pointer-check "$dir/value_get_harness.c" || true

echo "== b_proc_value_getull =="
cbmc --unwind 12 --bounds-check --pointer-check "$dir/value_getull_harness.c" || true

echo "== u_strtoull10 vs u_strtoull10_len overflow =="
cbmc --unwind 24 "$dir/strtoull_len_overflow_harness.c" || true

echo "== u_strtoull10_len saturation (N3) =="
cbmc --unwind 24 "$dir/strtoull_len_saturation_harness.c" || true

echo "== u_strtoull10_len bound: 19 digits (no accumulator overflow) =="
cbmc --unwind 22 --unsigned-overflow-check "$dir/strtoull_len_bound_harness.c" || true

echo "== u_strtoull10_len bound: 20 digits (overflow reachable) =="
cbmc --unwind 22 --unsigned-overflow-check -DMAXLEN=20 "$dir/strtoull_len_bound_harness.c" || true

# g_status_get fast path on a shrunk model, all K,PL in 0..2. Slowest pairs
# ((2,1), (2,2)) take ~6-7 min of propositional reduction; run the script
# unattended for those.
for cfg in "0 0" "1 0" "2 0" "0 1" "1 1" "2 1" "0 2" "1 2" "2 2"; do
	set -- $cfg
	echo "== g_status_get fast path (K=$1, PL=$2) =="
	cbmc --unwind 30 --slice-formula --bounds-check --pointer-check \
		"-DK=$1" "-DPL=$2" "$dir/status_fastpath_small_harness.c" || true
done
