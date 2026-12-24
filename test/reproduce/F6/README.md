# F6 - a renderer returning exactly 32 bytes writes its NUL past the row

**Finding:** `g_internal_getcmds()` trusts the end pointer returned by a
render callback. When a callback fills the whole 32-byte row and returns
`dst + 32`, `tmp_len` is 32 and `u_stpcpy_len(g_statusblocks[sti], tmp, 32)`
copies 32 bytes and then writes the NUL terminator at index 32 - one past the
row. For the last row this is past the entire `g_statusblocks` array; for any
other row it silently overwrites the first byte of the next row.

**File:line:**
- `dwmblocks-fast.c:996-1007` (`tmp_len = tmp_e - tmp; ... u_stpcpy_len(...)`)
- `dwmblocks-fast.c:149` (`G_STATUSBLOCKLEN 32`)
- `dwmblocks-fast.c:366` (`g_statusblocks[LEN(g_blocks)][G_STATUSBLOCKLEN]`)
- `utils.h:301-307` (`u_stpcpy_len` writes `*dst = '\0'` after `n` bytes)

**Expected vs actual:**
- Expected: a renderer that returns exactly `dst_len` bytes is either
  rejected or its row is terminated inside the 32-byte buffer (the engine
  documents `G_STATUSBLOCKLEN` as the row capacity).
- Actual: the NUL is written at `g_statusblocks[last][32]`, outside the array
  (ASan `global-buffer-overflow`).

**Exact commands** (from the repo root; sanitizer objects come from
`make asan-ubsan`):

```sh
cc -std=gnu11 -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined \
   -I. -Ilib/binaryfs -I test/include test/reproduce/F6/repro.c \
   test/build/asan-ubsan/blocks/*.o -o /tmp/opencode/dwmblocks-repro/F6 \
   -lasound -lX11 -L/opt/cuda/lib64 -lnvidia-ml
/tmp/opencode/dwmblocks-repro/F6
```

**Observed output** (exit 1):

```
sizeof(g_statusblocks[0]) = 32
calling g_internal_getcmds with a 32-byte renderer...
==...==ERROR: AddressSanitizer: global-buffer-overflow ... WRITE of size 1
    #0 ... in u_stpcpy_len utils.h:305
    #1 ... in g_internal_getcmds dwmblocks-fast.c:1007
    #2 ... in main test/reproduce/F6/repro.c:68
0x... is located 0 bytes after global variable 'g_statusblocks'
      defined in './dwmblocks-fast.c:366:13' ... of size 544
SUMMARY: AddressSanitizer: global-buffer-overflow utils.h:305 in u_stpcpy_len
==...==ABORTING
```

**Root cause:** the contract "renderers must return a pointer to the NUL
inside `dst`" is documented but not enforced. `g_internal_getcmds` computes
`tmp_len` from the returned pointer without checking `tmp_e < tmp +
sizeof(tmp)`, and `u_stpcpy_len` unconditionally terminates after `n` bytes.
The same unvalidated `tmp_len` is used for `memcmp` and the row length, and a
renderer returning a pointer *outside* the scratch buffer would also make
`tmp_len` read past `tmp`.

**Reproducibility:** always (deterministic) for any renderer returning
`dst_len` bytes. Real blocks normally stay under 32 bytes, so this needs a
misbehaving or user-supplied block writer (or a config whose pads consume
the row). Detection without ASan: the next row's first byte is clobbered
with NUL.

**Suggested fix direction (no code):** in `g_internal_getcmds`, reject or
clamp `tmp_e` to `tmp .. tmp + sizeof(tmp) - 1` (and treat a full row as a
failure/placeholder); alternatively make `u_stpcpy_len` capacity-aware
(`n` is the writable size, copy at most `n - 1`). Enforce the same bound in
`b_init`/writers via `dst_len`.
