# F1 - 3-byte temperature read writes `dst[-1]` and returns a ~4 GiB length

**Finding:** `b_temp_format()` assumes at least 4 readable bytes once the
`read_sz < 3` guard passes. A 3-byte read ending in `\n` (e.g. `"45\n"`) is
newline-stripped to 2 and then reduced by the 3 millidegree digits to `-1`:
it writes `dst[-1] = '\0'` and returns `dst - 1`. The engine converts the
pointer difference to `unsigned int` (`~4 GiB`) and passes it to
`u_stpcpy_len()`, which copies out of bounds.

**File:line:**
- `blocks/temp.c:96-101` (`b_temp_format`)
- reachable from `blocks/temp.c:126-128` (`b_write_tempfd_internal`, used by
  CPU/GPU temperature blocks; the `read()`-based path at `:156-162` has a
  `read_sz <= 3` guard, the `pread()` path has none)

**Expected vs actual:**
- Expected: a short read degrades to the `?` placeholder (or is rejected),
  and the returned end pointer is inside the destination buffer.
- Actual: `dst[-1]` is overwritten with NUL and the returned pointer is one
  byte *before* `dst`; `(unsigned)(end - dst) == 4294967295`.

**Exact commands** (from the repo root):

```sh
cc -std=gnu11 -O1 -g -fno-omit-frame-pointer -fsanitize=address \
   -I. -I test/include test/reproduce/F1/repro.c -o /tmp/opencode/dwmblocks-repro/F1
/tmp/opencode/dwmblocks-repro/F1        # dst[-1] write
/tmp/opencode/dwmblocks-repro/F1 copy   # the resulting 4 GiB copy
```

**Observed output** (exit 1 for both runs):

```
phase 1: arena[0] canary = 0x00 (was 'X')
phase 1: end - dst = -1  =>  (unsigned)(end - dst) = 4294967295 (0xffffffff)
phase 2: calling b_write_tempfd_internal(buf[8])...
==...==ERROR: AddressSanitizer: stack-buffer-underflow ... WRITE of size 1
    #0 ... in b_temp_format blocks/temp.c:100
    #1 ... in b_write_tempfd_internal blocks/temp.c:128
    #2 ... in main test/reproduce/F1/repro.c:67
    ... 'buf' (line 64) <== Memory access at offset 31 underflows this variable
==...==ABORTING
```

and with `copy`:

```
phase 2: copying 4294967295 bytes into a 32-byte row...
AddressSanitizer:DEADLYSIGNAL
==...==ERROR: AddressSanitizer: SEGV ... The signal is caused by a READ memory access.
    #0 ... (/usr/lib/libc.so.6+0x176acc)
    #1 ... in u_stpcpy_len blocks/../utils.h:304
    #2 ... in main test/reproduce/F1/repro.c:60
==...==ABORTING
```

**Root cause:** `b_temp_format` validates only `read_sz < 3` *before*
stripping the newline. After `--read_sz` for `\n`, `read_sz` can be 2, and
`read_sz -= 3` underflows the signed int to `-1`. There is no re-check, and
the pointer arithmetic `dst + read_sz` is performed without bounds
validation. `b_write_tempfd_internal` also ignores `dst_size` and the
`pread()` result beyond passing it through.

**Reproducibility:** always (deterministic). Every 3-byte sensor read whose
last byte is `\n`, or any 4-byte read ending in `\n` (`"123\n"` -> 3 -> 0 is
fine, but `"12\n"` -> 1), triggers the underflow. Only the `pread()`-based
`b_write_tempfd_internal` path is affected; `b_write_temp_internal` guards
`read_sz <= 3`.

**Suggested fix direction (no code):** re-check the length after newline
stripping (and after subtracting the millidegree digits), falling back to the
placeholder when fewer than four significant bytes remain; additionally have
`b_write_tempfd_internal` validate that the pread result is a full
`"100000\n"`-style value and clamp the returned end pointer to the buffer.
