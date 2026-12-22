# audit-89c5c87 - non-NUL-terminated iterator slice passed to `u_atoull10`

**Finding:** `b_proc_iter_next()` hands out `(pointer, length)` slices into the
source buffer; nothing guarantees a NUL at `val + val_len`. The jules ram
refactor then calls `u_atoull10(val)`, which is documented as requiring a
NUL-terminated string and has no length parameter (`utils.h:238-258`). The
parse therefore walks past the slice until it happens to hit a non-digit.
Today `/proc/meminfo` reads are made safe only by accident: `b_proc_read_filefd`
NUL-terminates the whole buffer, so the walk stops at the buffer NUL. Any
caller of the iterator with a length-delimited (non-terminated) buffer gets an
out-of-bounds read.

**File:line:**
- `blocks/ram.c:194` and `blocks/ram.c:199` (`u_atoull10(val)`, introduced by
  `89c5c87`)
- `blocks/procfs.c:143-156` (`b_proc_iter_next` returns slices, no terminator)
- `utils.h:203-212` (`u_strtoull10` reads until a non-digit, no bound)

**Introduced by:** `89c5c87` (google-labs-jules[bot], 2026-08-13),
"ram: refactor b_read_ram_usage_percent to use new procfs iterator API".

**Expected vs actual:**
- Expected: a length-bounded parse (`u_strtoull10` with an end pointer that is
  clamped to `val + val_len`, or a NUL-terminated copy).
- Actual: `u_strtoull10` reads one byte past the 5-byte allocation; ASan reports
  `heap-buffer-overflow READ of size 1` in `utils.h:208`.

**Exact command** (from the repo root, with `ulimit -c 0`):

```sh
ulimit -c 0
cc -std=gnu11 -O1 -g -fno-omit-frame-pointer -fsanitize=address -I. \
   test/reproduce/audit-89c5c87-iter-slice/repro.c blocks/procfs.c -o /tmp/audit-iter-slice
/tmp/audit-iter-slice
```

**Evidence:** ASan aborts with:

```
ERROR: AddressSanitizer: heap-buffer-overflow on address ... READ of size 1
    #0 ... in u_strtoull10 utils.h:208
    #1 ... in u_atoull10 utils.h:257
    #2 ... in main .../repro.c
0x... is located 0 bytes after 5-byte region
```

**Fix direction:** parse with an explicit end (`u_strtoull10` clamped to the
slice, or a bounded helper), or have the iterator NUL-terminate into a small
caller-provided scratch buffer.
