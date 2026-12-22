# audit-f535ada - `u_strtoull10` contract does not match its implementation

**Finding:** The `[AI]` spec commit documented `u_strtoull10` as accepting
"optionally preceded by whitespace and '+'/'-'" and returning a value
"saturating at ULLONG_MAX". The implementation (`utils.h:203-212`) never skips
whitespace, never handles a sign, and wraps on unsigned overflow. Callers that
trust the contract (e.g. anything that feeds a whitespace-prefixed field) get
`0` instead of the number. `2dd19e8` even rewrote the contract text around this
function without changing the code.

**File:line:**
- `utils.h:185-212` (`u_strtoull10` doc + body)
- `utils.h:237-258` (`u_atoull10` inherits the contract)
- `test/unit/utils/utils/test_parse.c:6-11` (tests only plain digit runs and
  the exact `ULLONG_MAX` value; neither whitespace, sign, nor saturation is
  covered)

**Introduced by:** contract text in `f535ada` (2026-11-28) and reworded in
`2dd19e8` (2026-11-29); implementation behavior predates the boundary
(`75b8e0b`, 2026-01-22).

**Expected vs actual:**
- Expected: `" 42" -> 42`, `"+42" -> 42`, `"-42" -> 0`,
  `"18446744073709551616" -> ULLONG_MAX`.
- Actual: `0`, `0`, `0`, `0` (overflow wraps).

**Exact command** (from the repo root):

```sh
cc -std=gnu11 -O1 -g -I. test/reproduce/audit-f535ada-strtoull10/repro.c -o /tmp/audit-strtoull10
/tmp/audit-strtoull10; echo "exit=$?"
```

**Evidence:** prints the four mismatches above and exits 1.

**Fix direction:** either implement the documented skip/sign/saturation
(clamp on `n > (ULLONG_MAX - digit) / 10`) or correct the contract to the
digit-run-only behavior and add tests for the actual semantics.
