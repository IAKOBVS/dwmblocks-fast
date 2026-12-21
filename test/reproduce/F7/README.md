# F7 - `MemTotal: 0 kB` gives an inf-to-int cast and a negative percent

**Finding:** `b_read_ram_usage_percent()` divides by `total` without
checking for zero. With `MemTotal: 0 kB` the long-double division is `+inf`,
the cast to `int` is undefined (UBSan `float-cast-overflow`), and
`100 - INT_MIN` overflows `int` (UBSan `signed-integer-overflow`). The result
is a large negative percent, which `b_write_ram_usage_percent()` casts to
`unsigned int` and passes to `u_utoa_le3_p()` whose contract is `n <= 999`
(assert in debug builds; garbage 3-digit output otherwise).

**File:line:**
- `blocks/ram.c:208`
  (`const int percent = 100 - (int)((long double)avail / (long double)total * (long double)100);`)
- `blocks/ram.c:265-272` (`b_write_ram_usage_percent` -> `u_utoa_le3_p`)
- `utils.h:155` (`assert(num <= 999)`)

**Expected vs actual:**
- Expected: a zero total is treated as a failed/unknown read (`DIE` to the
  placeholder path) or percent is clamped to 0..100.
- Actual: UB in the cast and the subtraction; the function returns
  `-2147483548` (`2147483748` after the unsigned cast).

**Exact commands** (from the repo root):

```sh
cc -std=gnu11 -O1 -g -fsanitize=undefined,float-cast-overflow \
   -I. test/reproduce/F7/repro.c -o /tmp/opencode/dwmblocks-repro/F7
UBSAN_OPTIONS=print_stacktrace=1 /tmp/opencode/dwmblocks-repro/F7
```

(`-fsanitize=undefined` alone does not include `float-cast-overflow` on this
GCC; the explicit group is needed for the `inf` cast report.)

**Observed output** (exit 0 - UBSan recovers; both reports printed):

```
blocks/ram.c:208:74: runtime error: inf is outside the range of representable values of type 'int'
    #0 ... in b_read_ram_usage_percent blocks/ram.c:208
    #1 ... in main test/reproduce/F7/repro.c:63
blocks/ram.c:208:12: runtime error: signed integer overflow: 100 - -2147483648 cannot be represented in type 'int'
    #0 ... in b_read_ram_usage_percent blocks/ram.c:208
    #1 ... in main test/reproduce/F7/repro.c:63
b_read_ram_usage_percent() = -2147483548
(unsigned int)percent      = 2147483748
```

With `-fno-sanitize-recover=all` the process aborts at the signed overflow
(exit 1) after the first report.

**Root cause:** no `total == 0` guard before the division, and the
floating-point result is cast to `int` without a range check. On x86-64 the
inf cast yields `INT_MIN`; `100 - INT_MIN` wraps. The function's documented
contract says "Percent used, or -1 after DIE" but nothing enforces the range
of the arithmetic. `/proc/meminfo` normally reports a nonzero `MemTotal`, but
the value is environment-controllable (containers, malformed procfs, test
fixtures) and a stale/partial read can also yield 0.

**Reproducibility:** always, given a meminfo buffer whose `MemTotal` parses to
0 (and any `MemAvailable`, including 0 - `0/0` is NaN, which is also an
invalid int cast).

**Suggested fix direction (no code):** treat `total == 0` as an error
(DIE/placeholder, like the missing-key path), and clamp/validate the computed
percent to 0..100 before narrowing to `int` (or compute in integer
arithmetic with a guard).
