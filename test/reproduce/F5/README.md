# F5 - `g_status_idx[]` byte offsets truncate at 256

**Finding:** `g_status_idx[]` is an array of `unsigned char` but stores byte
offsets into the composed status string, which can be up to `G_STATUSLEN`
(hundreds of bytes). Offsets >= 256 wrap modulo 256, so `g_status_get()`'s
fast path (one changed row, unchanged length) applies the update at the wrong
position and silently corrupts the status bar.

**File:line:**
- `dwmblocks-fast.c:761` (`static unsigned char g_status_idx[LEN(g_blocks)];`)
- `dwmblocks-fast.c:1210` (`dst += g_status_idx[g_status_start_idx];`)
- `dwmblocks-fast.c:1214` (`g_status_idx[i] = dst - start;` - the truncating
  store)
- `dwmblocks-fast.c:1228` (fast-path `memcpy`)

**Expected vs actual:**
- Expected: when row 8 changes, bytes 256..287 of the status string change.
- Actual: `g_status_idx[8]` is `0` (256 mod 256), so the fast path overwrites
  row 0's bytes at offset 0, and row 8 keeps its stale text.

**Exact commands** (from the repo root; sanitizer objects come from
`make asan-ubsan`):

```sh
cc -std=gnu11 -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined \
   -I. -Ilib/binaryfs -I test/include test/reproduce/F5/repro.c \
   test/build/asan-ubsan/blocks/*.o -o /tmp/opencode/dwmblocks-repro/F5 \
   -lasound -lX11 -L/opt/cuda/lib64 -lnvidia-ml
/tmp/opencode/dwmblocks-repro/F5
```

**Observed output** (exit 0 - a silent corruption, no sanitizer report):

```
row 8 true offset = 256, cached g_status_idx[8] = 0
fast path wrote at offset 0 instead of 256
g_status_str[0]   = 'Z' (expected 'A')
g_status_str[256] = 'I' (expected 'Z')
first mismatch at 0: got 0x5a want 0x41
status string corrupted: yes
```

**Root cause:** the element type of `g_status_idx` (`unsigned char`, chosen
when `G_STATUSBLOCKLEN` was assumed to bound everything) is narrower than the
values stored in it. The slow path assigns `dst - start` (an `int`/`ptrdiff_t`
up to `G_STATUSLEN`) into an `unsigned char`, and the fast path trusts the
truncated value as an absolute offset. `g_status_changed_len == 0` guarantees
only that the *total* length did not change, not that offsets fit in 8 bits.

**Reproducibility:** always, as soon as the byte offset of the single changed
row exceeds 255 (nine 32-byte rows, or fewer with non-empty pads). The
corruption is silent - no crash, no sanitizer report - which is why it is
"medium" severity.

**Suggested fix direction (no code):** widen `g_status_idx[]` to
`unsigned int` (or `size_t`), or store offsets relative to the previous row
with a type that can represent `G_STATUSLEN`.
