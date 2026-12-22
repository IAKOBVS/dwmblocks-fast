# audit-f1725a7 - a failed CPU power read is formatted with `u_utoa_le3_p`

**Finding:** `b_read_cpu_usage_power()` returns `-1` when the RAPL `energy_uj`
read or `clock_gettime()` fails. `b_write_cpu_usage_power()` never checks for
that sentinel: `usage == -1` satisfies `usage < 1000`, so `u_utoa_le3_p()` gets
`(unsigned)-1 == UINT_MAX`. Its contract is `n <= 999` and it asserts
(`assert(num <= 999)`); in assertion-enabled builds the whole status bar aborts,
in `-DNDEBUG` builds it emits three truncated garbage digits. The error check
was removed by `6d05919` and the 3-digit fast path was re-added by `f1725a7`.

**File:line:**
- `blocks/cpu.c:425-435` (`b_write_cpu_usage_power`)
- `blocks/cpu.c:321-363` (`b_read_cpu_usage_power`, `-1` on read/clock failure)
- `utils.h:136-160` (`u_utoa_le3_p`, `assert(num <= 999)`)

**Introduced by:** `6d05919` (2026-08-16) removed
`if (unlikely(usage == -1)) DIE(return NULL);`; `f1725a7` (2026-09-27) added the
`usage < 1000` fast path. Both are in scope.

**Expected vs actual:**
- Expected: a failed read renders a placeholder (or returns NULL), like
  `b_write_cpu_usage`/`b_write_cpu_temp` do.
- Actual: `u_utoa_le3_p(UINT_MAX)` - assertion abort (or "295"-style garbage
  under `-DNDEBUG`).

**Exact command** (from the repo root, with `ulimit -c 0`):

```sh
ulimit -c 0
cc -std=gnu11 -O1 -g -I. test/reproduce/audit-f1725a7-cpu-power/repro.c blocks/procfs.c -o /tmp/audit-cpu-power
/tmp/audit-cpu-power; echo "exit=$?"
```

**Evidence:**

```
errno error:: Bad file descriptor
cpu: ./blocks/../utils.h:155: u_utoa_le3_p: Assertion `num <= 999' failed.
exit=134
```

**Fix direction:** check `usage < 0` in the writer (placeholder / NULL), or
clamp the value before the 3-digit path.

**Fixed:** `b_write_cpu_usage_power()` now treats a negative
`b_read_cpu_usage_power()` result as fatal (`DIE(return NULL)`), matching
`b_write_cpu_usage()`. After the fix the repro prints
`end=NULL (error path returns NULL)` and exits 0; the unit case
`test_cpu_writers.c` covers the same path.
