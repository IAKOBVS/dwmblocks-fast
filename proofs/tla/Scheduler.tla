---------------- MODULE Scheduler ----------------
\* Model of the absolute-deadline tick scheduler:
\*   g_ticks_advance  (dwmblocks-fast.c:1364)
\*   g_next_deadline  (dwmblocks-fast.c:1401)
\* SECOND is scaled down from 1e9 to keep the state space small.
EXTENDS Naturals, TLC

CONSTANTS Blocks, SECOND, MAX_NOW

VARIABLES now, last, rem, sleeps, wakeMin, gtime

vars == <<now, last, rem, sleeps, wakeMin, gtime>>

MinSleep(s) ==
    IF Blocks = {}
    THEN 0
    ELSE CHOOSE m \in 0..SECOND :
             (\A b \in Blocks : m <= s[b]) /\ (\E b \in Blocks : m = s[b])

Init ==
    /\ now = 0
    /\ last = 0
    /\ rem = 0
    /\ sleeps \in [Blocks -> 0..SECOND]
    /\ wakeMin = MinSleep(sleeps)
    /\ gtime = 0

Tick(delta) ==
    /\ delta \in 0..MAX_NOW
    /\ now + delta <= MAX_NOW
    /\ LET total == rem + delta
           secs == total \div SECOND
       IN /\ now' = now + delta
          /\ last' = now + delta
          /\ rem' = total % SECOND
          /\ gtime' = gtime + secs
          /\ sleeps' = [b \in Blocks |->
                           IF sleeps[b] > secs THEN sleeps[b] - secs ELSE 0]
          /\ wakeMin' = MinSleep(sleeps')

\* A signal pass recomputes g_wake_min but must not shift the deadline.
SignalPass ==
    /\ wakeMin' = MinSleep(sleeps)
    /\ UNCHANGED <<now, last, rem, sleeps, gtime>>

Next == (\E delta \in 0..MAX_NOW : Tick(delta)) \/ SignalPass

Spec == Init /\ [][Next]_vars

TypeOK ==
    /\ now \in 0..MAX_NOW
    /\ last \in 0..MAX_NOW
    /\ rem \in 0..SECOND - 1
    /\ sleeps \in [Blocks -> 0..SECOND]
    /\ wakeMin \in 0..SECOND
    /\ gtime \in 0..MAX_NOW

RemBound == rem < SECOND
RemNoUnderflow == rem <= last
\* g_last_ns - g_rem_ns is the start of the current tick bucket.
TickBoundary == (last - rem) % SECOND = 0
\* g_next_deadline is always in the future, so the main loop never spins.
DeadlineInFuture == (last - rem) + (wakeMin + 1) * SECOND > now
WakeMinIsMin == wakeMin = MinSleep(sleeps)

Inv == TypeOK /\ RemBound /\ RemNoUnderflow /\ TickBoundary
       /\ DeadlineInFuture /\ WakeMinIsMin

=============================================================================
