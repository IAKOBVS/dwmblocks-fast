---------------- MODULE StatusFastPath ----------------
\* Model of g_status_get (dwmblocks-fast.c:1218-1259).
\* cur/comp are the current row lengths and the lengths as of the last
\* full composition; idx/total are the cached layout derived from comp.
EXTENDS Naturals, FiniteSets, TLC

CONSTANTS N, MAXLEN, MAXPAD, GLOBALPAD, BufferLen

VARIABLES cur, comp, padL, padR, idx, total, changed, changedLen, start, mode, patched

vars == <<cur, comp, padL, padR, idx, total, changed, changedLen, start, mode, patched>>

RECURSIVE Prefix(_, _)
\* Byte offset of row i, including each row's pads.
Prefix(c, i) ==
    IF i = 1
    THEN 0
    ELSE Prefix(c, i - 1) + padL[i - 1] + c[i - 1] + padR[i - 1]

NewCur(r, l) == [cur EXCEPT ![r] = l]

Init ==
    /\ padL \in [1..N -> 0..MAXPAD]
    /\ padR \in [1..N -> 0..MAXPAD]
    /\ cur \in [1..N -> 0..MAXLEN]
    /\ comp = cur
    /\ idx = [i \in 1..N |-> Prefix(cur, i)]
    /\ total = Prefix(cur, N + 1) + GLOBALPAD
    /\ total <= BufferLen
    /\ changed = {}
    /\ changedLen = FALSE
    /\ start = 0
    /\ mode = "none"
    /\ patched = 0

\* A block rendered new text; the length may or may not have changed.
SetRow(r, l) ==
    /\ r \in 1..N
    /\ l \in 0..MAXLEN
    /\ Prefix(NewCur(r, l), N + 1) + GLOBALPAD <= BufferLen
    /\ cur' = NewCur(r, l)
    /\ changed' = changed \cup {r}
    /\ changedLen' = (changedLen \/ (l /= comp[r]))
    /\ start' = r
    /\ mode' = "none"
    /\ patched' = 0
    /\ UNCHANGED <<comp, padL, padR, idx, total>>

\* Full rebuild of the composed status.
Slow ==
    /\ comp' = cur
    /\ idx' = [i \in 1..N |-> Prefix(cur, i)]
    /\ total' = Prefix(cur, N + 1) + GLOBALPAD
    /\ changed' = {}
    /\ changedLen' = FALSE
    /\ start' = 0
    /\ mode' = "slow"
    /\ patched' = 0
    /\ UNCHANGED <<cur, padL, padR>>

\* Single-row same-length patch: reuses idx and total.
Fast ==
    /\ Cardinality(changed) = 1
    /\ ~changedLen
    /\ start \in changed
    /\ idx[start] + padL[start] + comp[start] <= BufferLen
    /\ changed' = {}
    /\ changedLen' = FALSE
    /\ mode' = "fast"
    /\ patched' = start
    /\ UNCHANGED <<cur, comp, padL, padR, idx, total, start>>

Next == (\E r \in 1..N, l \in 0..MAXLEN : SetRow(r, l)) \/ Slow \/ Fast

Spec == Init /\ [][Next]_vars

TypeOK ==
    /\ cur \in [1..N -> 0..MAXLEN]
    /\ comp \in [1..N -> 0..MAXLEN]
    /\ padL \in [1..N -> 0..MAXPAD]
    /\ padR \in [1..N -> 0..MAXPAD]
    /\ idx \in [1..N -> 0..BufferLen]
    /\ total \in 0..BufferLen
    /\ changed \subseteq 1..N
    /\ changedLen \in BOOLEAN
    /\ start \in 0..N
    /\ mode \in {"none", "fast", "slow"}
    /\ patched \in 0..N

Layout ==
    /\ \A i \in 1..N : idx[i] = Prefix(comp, i)
    /\ total = Prefix(comp, N + 1) + GLOBALPAD

\* The cached total is exactly the global pad plus the sum of every row's
\* left pad, composed text and right pad. This is checked independently of
\* the recursive Prefix definition, so it also validates that recursion.
RECURSIVE SumRows(_)
SumRows(i) == IF i = 0 THEN 0 ELSE SumRows(i - 1) + padL[i] + comp[i] + padR[i]

TotalIsSum == total = GLOBALPAD + SumRows(N)

\* No length change means every row still matches the composed layout.
SameLenSameLayout == ~changedLen => cur = comp

\* The fast path writes one row, inside the buffer, without recomputing.
FastPatchesOneRow ==
    mode = "fast" =>
        /\ patched \in 1..N
        /\ changed = {}
        /\ idx[patched] + padL[patched] + comp[patched] <= BufferLen

InBuffer == total <= BufferLen

Inv == TypeOK /\ Layout /\ SameLenSameLayout /\ FastPatchesOneRow /\ InBuffer

=============================================================================
