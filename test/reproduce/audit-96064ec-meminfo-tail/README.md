# audit-96064ec - RAM block parses stale bytes past the valid meminfo length

**Finding:** `b_read_ram_usage_available()` passes `sizeof(b_meminfo)` (4097)
to `b_proc_value_getull()` instead of `b_meminfo_sz` (bytes actually read).
`b_meminfo` is static and is only overwritten up to the last read length plus
its NUL, so a shorter read leaves an older snapshot in the tail. The search
then returns a value from bytes that are not part of the current meminfo -
no `MemAvailable` in the valid region still yields the stale number. The
sibling `b_read_ram_usage_percent()` correctly uses `b_meminfo_sz`.

**File:line:**
- `blocks/ram.c:236-246` (`b_read_ram_usage_available`)
- `blocks/ram.c:100` (`static unsigned int b_meminfo_sz;`)
- `blocks/ram.c:145-160` (`b_meminfo_read`)

**Introduced by:** `96064ec` (2026-02-23, "disk: cache statvfs call") for the
`sizeof` search length; the buffer/size split was carried forward by
`06a1879` and `b70df9c`. Pre-boundary, still present.

**Expected vs actual:**
- Expected: with only 4 valid bytes, `MemAvailable` is not found and the
  function fails (placeholder) - or the search is bounded by `b_meminfo_sz`.
- Actual: `4343808` bytes (4242 KiB from the stale tail).

**Exact command** (from the repo root):

```sh
cc -std=gnu11 -O1 -g -I. test/reproduce/audit-96064ec-meminfo-tail/repro.c blocks/procfs.c -o /tmp/audit-meminfo-tail
/tmp/audit-meminfo-tail
```

**Evidence:** prints `avail=4343808 bytes (valid bytes=4)`; expected a
failure/placeholder or a value parsed only from `"MemA"`.

**Fix direction:** pass `b_meminfo_sz` in `b_read_ram_usage_available()`, and
stamp `b_meminfo_time` only after a successful read.
