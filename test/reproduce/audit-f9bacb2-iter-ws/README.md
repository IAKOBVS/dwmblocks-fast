# audit-f9bacb2 - procfs iterator whitespace trimming regressed to spaces only

**Finding:** `cbe3ba6` (jules) implemented `b_proc_iter_next()` trimming
spaces, tabs and `\r` around keys and values. `f9bacb2` ("ram: optimize")
reduced every trim loop to `' '` only, silently dropping tab and CR handling.
Tabs are the standard separator in `/proc/<pid>/status` (`Name:\tobs`,
`VmRSS:\t   1234 kB`) and CRLF shows up in CRLF sources; values from the
iterator are then handed to number parsers that stop at a tab.

**File:line:**
- `blocks/procfs.c:357-367` (trim loops in `b_proc_iter_next`)
- `blocks/procfs.h:99-106` (`b_proc_iter_init`/`b_proc_iter_next`)

**Introduced by:** tab/CR handling in `cbe3ba6` (2026-08-13), removed by
`f9bacb2` (2026-08-13). Still present.

**Expected vs actual:**
- Expected (pre-regression behavior): `key=[Name] val=[obs]` and
  `key=[VmRSS] val=[1234 kB]`.
- Actual: `key=[Name] val=[\tobs]` and `key=[VmRSS] val=[\t   1234 kB\r]`
  (the trailing `\r` is returned too).

**Exact command** (from the repo root):

```sh
cc -std=gnu11 -O1 -g -I. test/reproduce/audit-f9bacb2-iter-ws/repro.c blocks/procfs.c -o /tmp/audit-iter-ws
/tmp/audit-iter-ws
```

**Evidence:** output shown above (tabs and CR visible in the brackets).

**Fix direction:** restore `\t`/`\r` in the four trim loops (or use a
whitespace predicate), and add a tab-separated case to the iterator tests.
