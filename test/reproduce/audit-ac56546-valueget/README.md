# audit-ac56546 - `value_get()` skips key occurrences that start inside a jump

**Finding:** `value_get()` probes at `value`, then on a miss advances
`value += key_len` and calls `memchr(value, *key, ...)`. The span
`[old_value, old_value + key_len)` is never re-examined, so a key whose first
byte lies inside that span is missed. `ac56546` (`[AI]`) rewrote exactly these
bounds lines ("fix oob read in value_get") and kept the skip. The current
`b_proc_value_get()` therefore returns `NULL` for a key that is present.

**File:line:**
- `blocks/procfs.c:55-68` (`value_get`; the `value += key_len;` at `:62` before
  the `memchr` at `:63`)

**Introduced by:** `07c345c` (2026-02-23) for the skip; `ac56546`
(2026-08-23, `[AI]`) rewrote the surrounding loop without fixing it. So the
defect predates the `eeafc20` boundary, but it survived the in-scope rewrite.

**Expected vs actual:**
- Input `"xMemAvailable: 5\n"`, key `"MemAvailable"`.
- Expected: a pointer to the key.
- Actual: `NULL` (the probe at offset 0 misses, jumps to 12, and `memchr`
  starts after the key at offset 1).

**Exact command** (from the repo root):

```sh
cc -std=gnu11 -O1 -g -I. test/reproduce/audit-ac56546-valueget/repro.c blocks/procfs.c -o /tmp/audit-valueget
/tmp/audit-valueget; echo "exit=$?"
```

**Evidence:** both cases print `NULL` and the program exits 1.

**Fix direction:** don't jump over bytes on a miss - advance to the next
occurrence of `*key` from `value + 1` (or use `memmem`-style search), keeping
the `end - value > key_len` bound.
