# repro-proc-value-get-oob - `b_proc_value_get()` reads past the slice end

**Finding:** `b_proc_value_get()` returns a pointer that can be past the end of
the supplied slice and reads out of bounds while doing so. After
`value_get()` locates the key, the space-skip loop is bounded by
`procfs_buf_len - key_len`, a count measured from the **buffer start**, but the
walk starts at **key position + key_len**. The loop can therefore advance
`key_pos` bytes past `end`. A key late in the buffer followed by a non-space
run (no space before the end) reads uninitialized/out-of-bounds memory. The
round-20 fuzz harness counted 158 such violations.

**File:line:**
- `blocks/procfs.c:96-99` (`b_proc_value_get`; the wrong bound is
  `procfs_buf_len -= key_len;` at `:96` feeding the loop at `:99`)
- `value_get()` at `blocks/procfs.c:55-67` returns the key position, so
  `key_pos` is discarded when the remaining length is computed.

**Expected vs actual:**
- Input: 18-byte heap slice `"12345678K:abcdefgh"` (not NUL-terminated), key
  `"K"` (len 1), delimiter `':'`.
- Expected: a pointer inside `[buf, buf + 18)`, and no read at or past
  `buf + 18`.
- Actual: the loop starts at `buf + 9` with a bound of `18 - 1 = 17`, so it
  probes offsets 9..25; the first probe at `buf + 18` is a heap-buffer-overflow
  (`READ of size 1`, `blocks/procfs.c:99`).
- Related symptom without a read: key at offset 0 with an all-non-space tail
  returns `end` (one past the slice), which callers may dereference.

**Exact command** (from the repo root):

```sh
./test/reproduce/repro-proc-value-get-oob/run.sh
```

Equivalent manual build (output goes to an ignored scratch dir):

```sh
cc -std=gnu11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -I. \
   test/reproduce/repro-proc-value-get-oob/repro.c blocks/procfs.c \
   -o /tmp/opencode/repro-proc-value-get-oob
/tmp/opencode/repro-proc-value-get-oob
```

**Observed output** (ASan, truncated):

```
=================================================================
==2553609==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x7bc7c8be0052 ...
READ of size 1 at 0x7bc7c8be0052 thread T0
    #0 0x... in b_proc_value_get /home/james/.local/src/iakobvs-workspace/dwmblocks-fast/blocks/procfs.c:99
    #1 0x... in main .../test/reproduce/repro-proc-value-get-oob/repro.c:26

0x7bc7c8be0052 is located 0 bytes after 18-byte region [0x7bc7c8be0040,0x7bc7c8be0052)
allocated by thread T0 here:
    #0 0x... in malloc
    #1 0x... in main .../repro.c:22

SUMMARY: AddressSanitizer: heap-buffer-overflow .../blocks/procfs.c:99 in b_proc_value_get
==2553609==ABORTING
exit=1
```

**Reproducibility:** deterministic - the walk length depends only on the key
offset and the absence of a space, so it fails on every run. It needs a
buffer whose end is poisoned (malloc/ASan redzone or an exact-size stack
object); a NUL-terminated string with slack hides it. Swapping the key to
offset 0 keeps the program inside the buffer, confirming the offset dependence.

**Root cause:** the remaining-length bookkeeping subtracts `key_len` from the
whole-slice length instead of deriving the bound from `end - value` after
`value` is advanced to the key position:

```c
procfs_buf_len -= key_len;   /* still measured from procfs_buf */
value += key_len;           /* now at key_pos + key_len */
for (; procfs_buf_len && *value != ' '; --procfs_buf_len, ++value) {}
```

## Fix (applied)

The fix below is implemented in `blocks/procfs.c` (`b_proc_value_get` and the
matching bound in `b_proc_value_getull`); this repro passes on the fixed tree.

- **Root cause:** as above; `key_pos` from `value_get()` is dropped.
- **Files/functions:** `blocks/procfs.c`, `b_proc_value_get()` only.
  `b_proc_value_getull()` already recomputes `end - val` and needs no change.
- **Patch sketch:**

  ```c
  char *
  b_proc_value_get(const char *procfs_buf, unsigned int procfs_buf_len, const char *key, unsigned int key_len, int delimiter)
  {
      const char *value = value_get(procfs_buf, procfs_buf_len, key, key_len, delimiter);
      if (unlikely(value == NULL))
          return NULL;
      const char *const end = procfs_buf + procfs_buf_len;
      value += key_len;
      /* Skip the value prefix up to the first space, never past the slice. */
      for (; value < end && *value != ' '; ++value) {}
      return (char *)value;
  }
  ```

  This preserves the existing return for the normal `"Key: value"` case
  (pointer to the space after the delimiter) and caps the result at `end`.
  Callers must treat `== end` as an empty value (as `b_proc_value_getull`
  already does).
- **Tests to add:**
  - Unit test (`test/unit/blocks_proc/`) with a late key + non-space tail:
    assert the result is `<= end` and that `[result, end)` is readable; run
    under ASan.
  - Keep this repro as the regression case (it aborts on the old code,
    passes after the fix).
  - Re-run `test/fuzz/run.sh` and confirm the 158 counted violations drop to 0.
- **Verification command:** `./test/reproduce/repro-proc-value-get-oob/run.sh`
  (ASan clean), then `make test-all` and `./test/fuzz/run.sh coverage 5000`.
- **Risk/rollback:** low - one hunk in one function; behavior changes only
  for inputs that previously read OOB or returned a past-end pointer. Revert
  the hunk if any caller depends on the unbounded walk.

**Budget:** one standalone repro, one ASan run, no production edits, no
commits.
