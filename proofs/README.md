# dwmblocks-fast proofs

Verdict: **MODEL-ONLY** (see `projects/LEAN-VERIFICATION-FEASIBILITY.md` §4).
A full functional proof of the C code is not feasible: the program is
dominated by X11/ALSA/NVML/procfs I/O, signal-asynchronous state and a
generated config. What is feasible is a small model of the pure core plus
invariant checking inside that model.

## Tool

**TLA+ / TLC** (`tlc` 2.19 is installed here; no `lean`/`lake`/`elan` is).
TLA+ fits the two state-machine-shaped targets (scheduler tick math and the
status fast path) better than a theorem prover, and TLC finishes in seconds on
the bounded models below.

**CBMC** (`cbmc` 6.11.0) for the pure procfs parsers, which are ordinary C over
an untrusted `(buf, len)` pair rather than state machines.

## Model candidates (with locations)

| Candidate | Location | Model |
|---|---|---|
| interval/signal comparator | `dwmblocks-fast.c:844` (`compare_interval_and_signal`), used at `:939` | total order over `(interval, signal)`; trivially checkable, not modelled |
| status permutation | `dwmblocks-fast.c:275` (`b_tostatus_idxs`), built in `g_getcmds_init` `:926-941` and `b_init` `:878-904` | a permutation of print indices; checked by the unit suite, not modelled |
| fast-path index math | `dwmblocks-fast.c:1218-1259` (`g_status_get`), cache `:761` | **`tla/StatusFastPath.tla`** |
| tick math | `g_ticks_advance` `dwmblocks-fast.c:1364-1378`, `g_next_deadline` `:1401-1405` | **`tla/Scheduler.tla`** |

The parsers (`utils.h:247`, `blocks/procfs.c:55,126`) are also covered by the
fuzz harness in `test/fuzz/`; CBMC adds a bounded exhaustive check of the
slice arithmetic (`proofs/cbmc/`).

## Models

- `tla/Scheduler.tla` - absolute-deadline scheduler: monotonic clock,
  sub-second carry, countdown clamp, and the invariant that the next
  deadline is always strictly in the future (`g_next_deadline > g_last_ns`)
  and that `g_last_ns - g_rem_ns` is a tick boundary. Bounded by
  `MAX_NOW`; `SECOND` is scaled down from 1e9 for a small state space.
- `tla/StatusFastPath.tla` - status layout: cached offsets are prefix sums of
  the last composed row lengths, the total is their sum, and the single-row
  fast path is only enabled when exactly one row changed, no length changed,
  and the write stays inside the buffer. Modeled invariant: a fast patch
  changes no length and no cached offset. `TotalIsSum` additionally checks
  `total = GLOBALPAD + SumRows(N)` against the recursive `Prefix` definition.
  Two configurations: `StatusFastPath.cfg` (`N = 2`) and
  `StatusFastPath-bigger.cfg` (`N = 3`, tighter row length, larger buffer).

## CBMC harnesses

The two parser harnesses `#include "../../blocks/procfs.c"` and call the
parser on a `malloc(len)` buffer (len nondeterministic) rather than a fixed
array, so
`--bounds-check` treats the *logical slice length* as the object bound and a
read past `buf + len` is flagged. A `memchr` model is supplied because CBMC
6.11 has no body for it; without one every counterexample is spurious.

- `cbmc/value_get_harness.c` - `b_proc_value_get`, `len <= 8`, `key_len <= 3`.
- `cbmc/value_getull_harness.c` - `b_proc_value_getull`, `len <= 6`,
  `key_len <= 3`.
- `cbmc/strtoull_len_overflow_harness.c` - `u_strtoull10` vs
  `u_strtoull10_len` on a digit-only slice (`len <= 20`): the two parsers must
  agree on the value. No overrun property is checked here; it is the
  saturation-vs-wrap contract.
- `cbmc/status_fastpath_harness.c` - `g_status_get` single-row fast path on
  the real TU (`#include "../../dwmblocks-fast.c"` with `main` renamed).
  Nondeterministic per-row pad/row lengths (`pad <= 3`, `row <= 4`), cached
  offsets as prefix sums, `g_status_str_len` as the cached total, and the
  changed row `k` (`g_status_changed == 1`, `g_status_changed_len == 0`,
  `blen[k] > 0`). Goals: returned end equals the cached total, total
  unchanged, start index reset, every cached offset unchanged and
  `< G_STATUSLEN`, the memcpy span `[w0, w1)` inside the total, no byte
  outside that span changes (earlier rows included, checked per byte), and
  the span holds row `k`. **No result: harness-limited** (see below).
- `cbmc/status_fastpath_small_harness.c` - the same fast-path invariants on
  the real TU with a SAT-sized model: only `NSMALL = 3` rows are modelled
  (later rows empty, so cached offsets remain full-rebuild prefix sums), the
  changed row `k` is a per-run constant (`-DK=0,1,2`), pad lengths are a
  per-run constant `PL` (`-DPL`), row content lengths `<= 4`, cached total
  `<= 24`, `--unwind 30`. **PROVED** for `(K, PL)` in
  `{(K,PL) : K,PL in 0..2}` (nine configurations, the slow ones polled to
  completion).

## How to run

```sh
./proofs/tla/run-tlc.sh
./proofs/cbmc/run-cbmc.sh
```

TLC state directories go under `$TMPDIR` (default `/tmp`); nothing is written
into the repository and nothing is wired into the build. `run-cbmc.sh` prints
every property result (including the expected failures described below) and
always exits 0.

## Results (TLC 2.19)

| Model | Constants | States generated / distinct | Result |
|---|---|---|---|
| `Scheduler.tla` | 2 blocks, `SECOND = 4`, `MAX_NOW = 8` | 1181 / 173 | no invariant violation |
| `StatusFastPath.tla` | `N = 2`, `MAXLEN = 3`, `MAXPAD = 1`, `GLOBALPAD = 2`, `BufferLen = 12` | 111360 / 12288 | no invariant violation, ~1 s |
| `StatusFastPath.tla` | `N = 3`, `MAXLEN = 2`, `MAXPAD = 1`, `GLOBALPAD = 2`, `BufferLen = 16` | 2788992 / 278208 | no invariant violation, 12 s |

Invariants checked: `RemBound` (`rem < SECOND`), `TickBoundary`
(`(last - rem) % SECOND = 0`), `DeadlineInFuture`
(`g_next_deadline > now`), `WakeMinIsMin`; `Layout`
(`idx` is the prefix sum of composed row widths and `total` their sum),
`TotalIsSum` (`total` equals the global pad plus the direct sum of the rows),
`SameLenSameLayout` (`~changedLen => cur = comp`), `FastPatchesOneRow`
(the fast path writes one row inside the buffer) and `InBuffer`.

## Results (CBMC 6.11.0)

| Harness | Target | Bounds | Result (HEAD 5cf8e48, re-run 2026-12-23) |
|---|---|---|---|
| `value_get_harness.c` | `b_proc_value_get` | `len <= 8`, `key_len <= 3`, `--unwind 12` | **SUCCESS** (0 of 585 failed) |
| `value_getull_harness.c` | `b_proc_value_getull` | `len <= 6`, `key_len <= 3`, `--unwind 12` | **SUCCESS** (0 of 560 failed) |
| `strtoull_len_overflow_harness.c` | `u_strtoull10` / `u_strtoull10_len` | digit slice `len <= 20`, `--unwind 24` | **VIOLATED** `main.assertion.2` (1 of 94 failed) |
| `strtoull_len_bound_harness.c` | `u_strtoull10_len` accumulator | digit slice `len <= 19`, `--unwind 22 --unsigned-overflow-check` | **no accumulator overflow** (only `u_isdigit.overflow.1` fails - deliberate wrap at `utils.h:182`) |
| `strtoull_len_bound_harness.c -DMAXLEN=20` | same | digit slice `len <= 20` | **VIOLATED** `u_strtoull10_len.overflow.{1,2,3}` (N3) |
| `strtoull_len_saturation_harness.c` | concrete witness + fix model | concrete `2^64` and `2^64-1` strings | **SUCCESS** (0 of 119 failed) |
| `status_fastpath_harness.c` | `g_status_get` fast path | `NBLOCKS = 17`, `pad <= 3`, `row <= 4`, `--unwind 40` (then `20 --slice-formula`, then `1100 --slice-formula`) | **NO RESULT - harness-limited**: every run was killed during "Running propositional reduction" (300 s, 480 s, 300 s budgets) |
| `status_fastpath_small_harness.c` | `g_status_get` fast path, shrunk | `NSMALL = 3`, `row <= 4`, `total <= 24`, `-DK=0..2 -DPL=0..2`, `--unwind 30 --slice-formula --bounds-check --pointer-check` | **SUCCESS** (0 of 703 failed) for all nine `(K,PL)` pairs; the slow ones (`(2,1)`, `(2,2)`) take ~6-7 min, the rest seconds to ~4 min |

**Status fast path - harness-limited (2026-12-23).** With the shipped block
table `LEN(g_blocks) == 17`, so `G_STATUSLEN = 1089` and the fast-path harness
carries ~1 KiB of havoc'd buffer plus 17x32 B of row storage. All three runs
(`cbmc --unwind 40 --bounds-check --pointer-check`,
`cbmc --unwind 20 --slice-formula --bounds-check --pointer-check`, and a
linear per-byte variant with `cbmc --unwind 1100 --slice-formula
--bounds-check --pointer-check`) stalled in propositional reduction before any
property was discharged; a symbolic-length `memcpy` over the buffer was
replaced by a per-index loop between the second and third run, with no change
in outcome. The properties are not violated - CBMC never got far enough to
report. The same invariants are already proved in `tla/StatusFastPath.tla`
(bounded model), so this CBMC harness adds no result and is not wired into
`run-cbmc.sh`.

**Status fast path - proved on a shrunk model (2026-12-23).** The SAT cost
comes from the full 1089-byte buffer and the symbolic index arithmetic, so
`status_fastpath_small_harness.c` models only 3 rows (the rest empty), fixes
`k` and the pad length `PL` per run, bounds the total to 24 and checks the
same goals. Proved (0 of 703 properties failed) for every
`K, PL in {0,1,2}`:

```
cbmc --unwind 30 --slice-formula --bounds-check --pointer-check -DK=<k> -DPL=<pl> proofs/cbmc/status_fastpath_small_harness.c
```

Runtime grows with `K` and `PL`: most pairs finish in seconds, `(K=2, PL=1)`
and `(K=2, PL=2)` need ~6-7 min of propositional reduction (polled, not
timed out). A first version of this harness had a genuine
model bug - it set only `pad[len] = '\0'` on zeroed arrays, so
`strlen(pad) == 0` while the expected span used `len`; the failed assertions
(`assertion.8`, `assertion.9`) exposed it, and the pads are now filled. Making
pad lengths symbolic (rather than a per-run constant) reintroduces the SAT
blow-up, so they stay fixed.

**Historical overrun (fixed).** An earlier revision's "skip space" loop in
`b_proc_value_get` counted down `procfs_buf_len - key_len` instead of the
distance from the matched value to `end`, so a match at offset `o > 0` read
up to `o` bytes past the slice. The fix in `ef76c0d` bounds the loop with
`value < end` (`blocks/procfs.c:100`); both parser harnesses now verify
successfully.

**Parser divergence, confirmed.** `u_strtoull10` saturates on overflow
(`utils.h:217-220`) while `u_strtoull10_len` wraps modulo 2^64
(`utils.h:253`). On a 20-digit digit-only slice the harness's counterexample
has `a = 18446744073709551615` (saturated) and `b = 6695491272624870831`
(wrapped); `end1 == end2 == buf + 20`. Callers of the length-bounded parser
(e.g. `blocks/ram.c` for `/proc/meminfo`) therefore see a small value for an
overflowing field instead of the saturation sentinel. Fix plan: apply the same
saturation check to the `u_strtoull10_len` loop.

**N3 formalized (2026-12-23, CBMC 6.11.0).** The wrap is now pinned by two
more harnesses, and the exact safe bound is proved:

- `strtoull_len_bound_harness.c`, `len <= 19`, digit-only slice
  (`cbmc --unwind 22 --unsigned-overflow-check proofs/cbmc/strtoull_len_bound_harness.c`):
  the accumulator properties `u_strtoull10_len.overflow.{1,2,3}` at
  `utils.h:253` are all **SUCCESS** - no 64-bit overflow is reachable with at
  most 19 digits. The only failing property is `u_isdigit.overflow.1`
  (`utils.h:182`), the intentional `(unsigned)c - '0'` wrap used as the digit
  test, not the accumulator. 19 is the exact bound: the largest 19-digit value
  is `10^19 - 1 < 2^64 - 1`, while `2^64` has 20 digits.
- Same harness with `-DMAXLEN=20`: `u_strtoull10_len.overflow.{1,2,3}` now
  **FAIL** - the overflow is reachable exactly at 20 digits (N3).
- `strtoull_len_saturation_harness.c` (concrete, no nondeterminism):
  **SUCCESS** on all assertions. It checks that
  `u_strtoull10("18446744073709551616") == ULLONG_MAX` while
  `u_strtoull10_len` returns `0` (2^64 wraps), that a model of the proposed
  fix (saturation check inside the length-bounded loop) returns `ULLONG_MAX`
  for the same input, and that both parsers agree on `2^64 - 1`.

Assumptions: the slice is `buf[0..len-1]` with `buf[len] == '\0'` and every
byte a decimal digit (`u_isdigit`); runs are bounded exhaustively at
`len <= 19/20` with `--unwind 22`. A harness that additionally asserted full
agreement with the saturating parser for every `len <= 20` (and equivalence of
the fix model over that range) did not finish within a 300 s timeout - the
64-bit division in the reference parser's saturation branch makes the UNSAT
proof much larger than the counterexample search - and is classified
**harness-limited** (same conclusion as the CBMC plan's note on the patched
parser).

## Limits

The models are bounded abstractions, not proofs of the C code: they assume
the arithmetic in `g_ticks_advance`/`g_status_get` matches the model and
ignore I/O, signals and concurrency. A full Lean development is out of scope
(no toolchain, and the C core is entangled with X11/ALSA/NVML/procfs).

The CBMC runs are bounded (small slice and key lengths) and use a hand-written
`memchr` model; they cover the parsers' slice arithmetic, not the file I/O
callers. The TLA+ models are bounded by their constants (`N`, `MAXLEN`,
`MAXPAD`, `BufferLen`, `MAX_NOW`); larger configurations are a matter of
runtime, not of a different argument.
