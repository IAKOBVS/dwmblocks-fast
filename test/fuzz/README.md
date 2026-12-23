# dwmblocks-fast fuzz harness

One multi-target libFuzzer harness (`fuzz_dwmblocks.c`). The first input byte
selects the target:

| Sel | Target | Production code |
|---|---|---|
| 0 | `u_strtoull10` / `u_atoull10` / `u_strtoull10_len` | `utils.h:204,247,299` |
| 1 | procfs key/value iterator + key lookups | `blocks/procfs.c:55,99,126,341` |
| 2 | `b_temp_format` | `blocks/temp.c:92` |
| 3 | `g_status_get` single-change fast path | `dwmblocks-fast.c:1218` |

The harness includes `blocks/procfs.c`, `blocks/temp.c` and
`dwmblocks-fast.c` directly (like the unit fixtures) so file-static helpers
are reachable. It checks the documented postconditions (end pointers stay in
their slice, iterator pointers stay in the buffer, fast path preserves the
composed length) and traps on a violation.

`run.sh` builds with `-DFUZZ_SOFT_CHECKS`: a contract violation is counted and
printed at exit instead of aborting, so one bad input does not end a bounded
campaign. Drop the define to make violations trap. The out-of-slice read in
`b_proc_value_get` (`blocks/procfs.c:99`) that motivated the soft mode was
fixed in `ef76c0d`; a 200k-run ASan+UBSan campaign at HEAD `5cf8e48`
(2026-12-23) reports no violations.

Seeds are the literal vectors from the unit suites
(`test_parse.c`, `test_iterator.c`, `test_value_get.c`,
`test_b_write_temp.c`, `test_status_get_fast.c`); `run.sh` regenerates them.

Nothing here is part of the default build or `make test-all`.

## Run

```sh
./test/fuzz/run.sh seeds            # just (re)generate the seed corpus
./test/fuzz/run.sh fuzz 20000       # build with clang and fuzz 20k runs
./test/fuzz/run.sh coverage 20000   # seed coverage, fuzz, then after coverage
```

`coverage` builds a gcc `--coverage` driver variant, runs the seed corpus,
runs the libFuzzer binary for the bounded run, replays the expanded corpus and
prints per-function `gcov -b -f` summaries. All outputs go to
`test/build/fuzz/` (ignored).

Requires `clang` (libFuzzer) and the usual X11/ALSA/NVML link libraries.

## Measured coverage (gcov, 5000-run bounded campaign)

`before` = seed corpus only; `after` = seed + fuzz-generated corpus.

| Function | Lines before -> after | Branches taken before -> after |
|---|---|---|
| `u_strtoull10` | 100% -> 100% | 88.89% -> 100% |
| `u_strtoull10_len` | 100% -> 100% | 100% -> 100% |
| `u_atoull10` | 100% -> 100% | n/a (inlined) |
| `value_get` | 90% -> 100% | 87.5% -> 100% |
| `b_proc_iter_next` | 100% -> 100% | 100% -> 100% |
| `b_proc_value_get` | 50% -> 100% | 16.67% -> 100% |
| `b_proc_value_getull` | 50% -> 100% | 12.5% -> 100% |
| `b_temp_format` | 80% -> 100% | 66.67% -> 100% |
| `g_status_get` | 100% -> 100% | 100% -> 100% |

Remaining uncovered arms in the target functions: none (checked with
`gcov -j` branch data). The non-target remainder is dominated by error paths
that need fault injection (`open`/`read`/`close` failures) and by code outside
the four targets.

## Finding

No contract violation at HEAD `5cf8e48` (2026-12-23). The harness was
written around an out-of-slice read in `b_proc_value_get`
(`blocks/procfs.c:99`): the space-skip loop ran for `len - key_len` bytes
from the key position instead of `end - value`, so a key late in the buffer
followed by a non-space run walked past `end` (reading uninitialized stack up
to the declared buffer size). That was fixed in `ef76c0d` by bounding the
loop with `value < end` (`blocks/procfs.c:100`); the CBMC harness
(`proofs/cbmc/value_get_harness.c`) now verifies successfully and a 200k-run
ASan+UBSan campaign reports no violations. Soft mode is kept so a future
finding does not end a bounded campaign.
