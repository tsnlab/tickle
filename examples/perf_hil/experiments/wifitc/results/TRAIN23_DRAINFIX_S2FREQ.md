# drainfix A/B (ab/algo-2.3-drainfix 92367ee0 vs ab/algo-2.3 = 7fb539cc) and S2 1 MiB frequency check (7fb539cc vs bdec801c), 2026-12-04

## Setup
- **Rig:** emulation with `tc netem` on two Raspberry Pi 5s, not real Wi-Fi or 5G. The real `eth0`/`wlan0` were not touched.
- **Runs:** both TickLE arms, builds interleaved round by round, pcaps on.
- **Scope:** report-only. No branch moved, no default changed.
- **DDS columns:** the fresh CycloneDDS / Fast DDS runs of `wtc_train10_20261202`.
- **Raw data:** `~/rig_results_safe/wtc_s2freq_20261204` (15:24-16:01, 24 runs) and `wtc_ab_drain_20261204` (16:01-21:06, 108 runs).

## 1. S2 1 MiB frequency check: 7fb539cc vs bdec801c, 6 runs per build per arm
| build | arm | collapses | undelivered | p50 / p99 / max ms | runs with the rate < 1 Mbit/s for 1-3 s |
|---|---|---|---|---|---|
| 7fb539cc | AUTO | 0 / 6 | 0 | 2,371 / **10,954** / **10,954** | 3 / 6 (1.3, 1.9, 2.9 s) |
| 7fb539cc | fmtu | 0 / 6 | 0 | 2,317 / 4,697 / 4,697 | 0 |
| bdec801c | AUTO | 0 / 6 | 0 | 2,328 / 6,892 / 6,892 | 0 |
| bdec801c | fmtu | 0 / 6 | 0 | 2,328 / 4,364 / 4,364 | 0 |

- CycloneDDS on S2 1 MiB: p50 3,802, max 4,611 ms.
- 7fb539cc AUTO is tail-flagged against bdec801c, and its sub-threshold low-rate stretches are absent on bdec801c.

## 2. drainfix A/B: 92367ee0 vs 7fb539cc
**p50 on the rise-following cells (ms; AUTO / fmtu):**

| cell | 92367ee0 | 7fb539cc | CycloneDDS |
|---|---|---|---|
| P5a 1 MiB | **883** / 870 | 846 / 882 | 842 |
| P4 1 MiB | 449 / 454 | 448 / 453 | 819 |
| P7 1 MiB | 522 / 523 | 522 / 522 | 819 |

- **P5a AUTO is 37 ms slower** with the fix. In this A/B, 7fb539cc's 846 ms came close to CycloneDDS's 842. P5a fmtu is 12 ms faster with the fix.
- **P4 and P7 do not change.** The slower rise-following seen in the model does not show on these cells.

**Start-up on S2 1 MiB AUTO (6 runs each):**
- Each build had 1 collapse with 1 sample abandoned from the send ring (1 undelivered each):
  - 92367ee0 r1: p50 3,919;
  - 7fb539cc r3: p50 2,967.
- S1: 0 collapses on both builds.

**Tail flags of 92367ee0 vs 7fb539cc (report only):**
- P6 AUTO / fmtu p99: 5,384 / 5,444 vs 4,117 / 3,478 ms.
- P4 AUTO p99 / max: 2,823 / 3,482 vs 2,226 / 2,231 ms.
- P7 AUTO p99: 2,635 vs 1,583 ms.
- P5b fmtu max: 1,518 vs 1,141 ms.

**Where 92367ee0 is better:**
- S2 fmtu max: 3,925 vs 4,727 ms.
- N4 AUTO max: 1,966 vs 2,196 ms.
- P5a / P5b AUTO p99: 1,539 / 1,034 vs 1,690 / 1,350 ms.

## 3. The S2 1 MiB AUTO start-up record of 7fb539cc (ab/algo-2.3)
**2 collapses in about 33 runs, each with lost samples** (3 and 1). Sub-threshold low-rate stretches appear in about half the runs. bdec801c has none of either in its 6 interleaved runs.

## Tables

### drainfix A/B (p50 / p99 / max, ms)
| cell | arm | cand runs: p50 / p99 / max ms | 7fb539cc runs: p50 / p99 / max | tail flag |
|---|---|---|---|---|
| S2 1 MiB | AUTO | 6: 2,373 / 11,327 / 11,327 | 6: 2,361 / 9,870 / 9,870 | - |
| S2 1 MiB | fmtu | 6: 2,315 / 3,925 / 3,925 | 6: 2,280 / 4,727 / 4,727 | - |
| S1 1 MiB | AUTO | 3: 2,252 / 2,708 / 2,708 | 3: 2,249 / 2,588 / 2,588 | - |
| S1 1 MiB | fmtu | 3: 2,256 / 2,444 / 2,444 | 3: 2,242 / 2,387 / 2,387 | - |
| P6 1 MiB | AUTO | 3: 299 / 5,384 / 5,483 | 3: 299 / 4,117 / 6,116 | **p99 5,384 vs 4,117; ** |
| P6 1 MiB | fmtu | 3: 299 / 5,444 / 5,515 | 3: 299 / 3,478 / 5,377 | **p99 5,444 vs 3,478; ** |
| N4 1 MiB | AUTO | 3: 683 / 1,382 / 1,966 | 3: 708 / 1,497 / 2,196 | - |
| N4 1 MiB | fmtu | 3: 677 / 1,501 / 1,587 | 3: 687 / 1,422 / 1,673 | - |
| P5a 1 MiB | AUTO | 3: 883 / 1,539 / 1,633 | 3: 846 / 1,690 / 1,841 | - |
| P5a 1 MiB | fmtu | 3: 870 / 1,397 / 1,585 | 3: 882 / 1,508 / 1,550 | - |
| P5b 1 MiB | AUTO | 3: 879 / 1,034 / 1,520 | 3: 854 / 1,350 / 1,731 | - |
| P5b 1 MiB | fmtu | 3: 812 / 1,031 / 1,518 | 3: 813 / 1,081 / 1,141 | **max 1,518 vs 1,141** |
| P4 1 MiB | AUTO | 3: 449 / 2,823 / 3,482 | 3: 448 / 2,226 / 2,231 | **p99 2,823 vs 2,226; max 3,482 vs 2,231** |
| P4 1 MiB | fmtu | 3: 454 / 2,257 / 2,264 | 3: 453 / 2,271 / 2,318 | - |
| P7 1 MiB | AUTO | 3: 522 / 2,635 / 3,157 | 3: 522 / 1,583 / 3,950 | **p99 2,635 vs 1,583; ** |
| P7 1 MiB | fmtu | 3: 523 / 1,491 / 1,536 | 3: 522 / 1,771 / 2,491 | - |

| cell | cand AUTO | cand fmtu | CycloneDDS | Fast DDS | p99 / max vs both DDS |
|---|---|---|---|---|---|
| S2 1 MiB | 2,373 / 11,327 / 11,327 | 2,315 / 3,925 / 3,925 | 3,802 / 4,611 / 4,611 | 27,152 / 31,196 / 31,196 | TickLE p99 or max above a DDS stack: AUTO |
| S1 1 MiB | 2,252 / 2,708 / 2,708 | 2,256 / 2,444 / 2,444 | 2,513 / 2,732 / 2,732 | 31,579 / 34,383 / 34,383 | TickLE p99 and max below both |
| P6 1 MiB | 299 / 5,384 / 5,483 | 299 / 5,444 / 5,515 | 818 / 2,207 / 2,236 | 1,083 / 6,042 / 6,054 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| N4 1 MiB | 683 / 1,382 / 1,966 | 677 / 1,501 / 1,587 | 864 / 1,629 / 1,733 | 3,569 / 8,283 / 8,378 | TickLE p99 or max above a DDS stack: AUTO |
| P5a 1 MiB | 883 / 1,539 / 1,633 | 870 / 1,397 / 1,585 | 842 / 1,151 / 1,196 | 1,325 / 8,326 / 8,550 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| P5b 1 MiB | 879 / 1,034 / 1,520 | 812 / 1,031 / 1,518 | 918 / 1,108 / 1,158 | 3,927 / 9,025 / 9,176 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| P4 1 MiB | 449 / 2,823 / 3,482 | 454 / 2,257 / 2,264 | 819 / 2,383 / 2,507 | 3,044 / 17,923 / 18,927 | TickLE p99 or max above a DDS stack: AUTO |
| P7 1 MiB | 522 / 2,635 / 3,157 | 523 / 1,491 / 1,536 | 819 / 1,861 / 2,591 | 2,163 / 5,562 / 5,706 | TickLE p99 or max above a DDS stack: AUTO |

TAIL FLAGS: P6 rl1m AUTO: p99 5,384 vs 4,117; ; P6 rl1m fmtu: p99 5,444 vs 3,478; ; P5b rl1m fmtu: max 1,518 vs 1,141; P4 rl1m AUTO: p99 2,823 vs 2,226; max 3,482 vs 2,231; P7 rl1m AUTO: p99 2,635 vs 1,583; 

### S2 frequency check, per run
```
7fb539cc   AUTO r1  low-rate run  0.0 s  tail_abandoned 0  first sample 6,183 ms  p50 2,384  -> ok (slow first sample)
7fb539cc   AUTO r2  low-rate run  1.9 s  tail_abandoned 0  first sample 4,384 ms  p50 2,371  -> ok
7fb539cc   AUTO r3  low-rate run  0.0 s  tail_abandoned 0  first sample 2,760 ms  p50 2,288  -> ok
7fb539cc   AUTO r4  low-rate run  2.9 s  tail_abandoned 0  first sample 2,238 ms  p50 2,324  -> ok
7fb539cc   AUTO r5  low-rate run  1.3 s  tail_abandoned 0  first sample 8,514 ms  p50 3,752  -> ok (slow first sample)
7fb539cc   AUTO r6  low-rate run  0.0 s  tail_abandoned 0  first sample 2,801 ms  p50 2,344  -> ok
7fb539cc   fmtu r1  low-rate run  0.0 s  tail_abandoned 0  first sample 2,653 ms  p50 2,320  -> ok
7fb539cc   fmtu r2  low-rate run  0.0 s  tail_abandoned 0  first sample 2,373 ms  p50 2,364  -> ok
7fb539cc   fmtu r3  low-rate run  0.0 s  tail_abandoned 0  first sample 2,428 ms  p50 2,276  -> ok
7fb539cc   fmtu r4  low-rate run  0.0 s  tail_abandoned 0  first sample 2,385 ms  p50 2,269  -> ok
7fb539cc   fmtu r5  low-rate run  0.0 s  tail_abandoned 0  first sample 2,347 ms  p50 2,362  -> ok
7fb539cc   fmtu r6  low-rate run  0.0 s  tail_abandoned 0  first sample 2,541 ms  p50 2,283  -> ok
bdec801c   AUTO r1  low-rate run  0.0 s  tail_abandoned 0  first sample 6,502 ms  p50 2,296  -> ok (slow first sample)
bdec801c   AUTO r2  low-rate run  0.0 s  tail_abandoned 0  first sample 2,892 ms  p50 2,572  -> ok
bdec801c   AUTO r3  low-rate run  0.0 s  tail_abandoned 0  first sample 6,892 ms  p50 2,359  -> ok (slow first sample)
bdec801c   AUTO r4  low-rate run  0.0 s  tail_abandoned 0  first sample 3,189 ms  p50 2,293  -> ok
bdec801c   AUTO r5  low-rate run  0.0 s  tail_abandoned 0  first sample 3,422 ms  p50 2,392  -> ok
bdec801c   AUTO r6  low-rate run  0.0 s  tail_abandoned 0  first sample 2,708 ms  p50 2,274  -> ok
bdec801c   fmtu r1  low-rate run  0.0 s  tail_abandoned 0  first sample 2,379 ms  p50 2,274  -> ok
bdec801c   fmtu r2  low-rate run  0.0 s  tail_abandoned 0  first sample 2,349 ms  p50 2,269  -> ok
bdec801c   fmtu r3  low-rate run  0.0 s  tail_abandoned 0  first sample 2,969 ms  p50 2,301  -> ok
bdec801c   fmtu r4  low-rate run  0.0 s  tail_abandoned 0  first sample 2,430 ms  p50 2,408  -> ok
bdec801c   fmtu r5  low-rate run  0.0 s  tail_abandoned 0  first sample 2,739 ms  p50 2,306  -> ok
bdec801c   fmtu r6  low-rate run  0.0 s  tail_abandoned 0  first sample 2,401 ms  p50 2,447  -> ok
TOTAL 7fb539cc: 0 collapse(s) in 12 runs
TOTAL bdec801c: 0 collapse(s) in 12 runs
undelivered a7:
TOTAL undelivered: 0
undelivered bdec:
TOTAL undelivered: 0


TAIL FLAGS: S2 rl1m AUTO: p99 10,954 vs 6,892; max 10,954 vs 6,892
```
### drainfix collapses / undelivered
```
TOTAL drain: 0 collapse(s) in 6 runs
TOTAL 7fb539cc: 0 collapse(s) in 6 runs
drain      AUTO r1  low-rate run  2.7 s  tail_abandoned 1  first sample 2,269 ms  p50 3,919  -> COLLAPSE
7fb539cc   AUTO r3  low-rate run  0.0 s  tail_abandoned 1  first sample 2,502 ms  p50 2,967  -> COLLAPSE
TOTAL drain: 1 collapse(s) in 12 runs
TOTAL 7fb539cc: 1 collapse(s) in 12 runs
undelivered drain:
S2 rl1m AUTO r1: 1 undelivered (published 15, delivered 14, pre-match 0)
TOTAL undelivered: 1
undelivered a7:
S2 rl1m AUTO r3: 1 undelivered (published 15, delivered 14, pre-match 0)
TOTAL undelivered: 1
```
