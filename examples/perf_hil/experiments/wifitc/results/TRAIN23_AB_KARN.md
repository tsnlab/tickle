# Karn A/B: ab/algo-2.3-karn 9b8e807e vs ab/algo-2.3 = 7fb539cc (2026-12-04/05, report only)

## Setup
- **Rig:** emulation with `tc netem` on two Raspberry Pi 5s, not real Wi-Fi or 5G. The real `eth0`/`wlan0` were not touched. No branch moved, no default changed.
- **Change:** 9b8e807e = 7fb539cc + the queue guard takes no round-trip sample from a unit sent before the writer's last repair while the link delivers what is sent. It falls back after 32 round trips without a valid sample.
- **Runs:** 108 runs, 21:47-02:28. Both TickLE arms, the builds interleaved per round, pcaps on.
  - S2 1 MiB: 6 rounds.
  - S1, P6, P4, P7, P5a, P5b 1 MiB and M1 128 KiB: 3 rounds each.
- **DDS columns:** the fresh CycloneDDS / Fast DDS runs of `wtc_train10_20261202`.
- **Raw data:** `~/rig_results_safe/wtc_ab_karn_20261204`.

## Summary
1. **No collapse and no lost sample** on either build (S2 12 runs, S1 6 runs per build). p50 is unchanged in every cell (within 0-2 ms), except P5b fmtu 847 vs 776 ms.
2. **Queue-guard trips fall on the varying-rate cells** (median per run, 9b8e807e vs 7fb539cc):

   | cell | arm | 9b8e807e | 7fb539cc |
   |---|---|---|---|
   | P4 | AUTO / fmtu | 10 / 8 | 19 / 13 |
   | P5a | AUTO / fmtu | 6 / 5 | 10 / 8 |
   | P5b | AUTO / fmtu | 6 / 7 | 13 / 10 |
   | P6 | AUTO | 2 | 5 |
   | P7 | fmtu | 7 | 11 |
   | S2 | AUTO / fmtu | 3.5 / 4 | 5 / 5 |

   Unchanged on S1 (about 50 per run on both) and M1 128 KiB (0).
3. **Tails are mixed** (p99 / max, ms):
   - **Better:**
     - S1 1 MiB AUTO p99: 2,491 vs 6,177.
     - P5b 1 MiB AUTO p99 / max: 1,043 / 1,142 vs 1,290 / 1,485.
     - S2 fmtu max: 4,648 vs 5,158.
   - **Flagged worse:**
     - S2 1 MiB AUTO p99 / max: 10,264 vs 5,465 (one slow run, no collapse).
     - P6 1 MiB max: AUTO 7,861 vs 5,416; fmtu 5,428 vs 4,154.
     - P7 1 MiB fmtu max: 1,980 vs 1,528.
4. **Against the DDS stacks, unchanged in kind:**
   - P5a 1 MiB p50: 884 vs CycloneDDS 842.
   - TickLE p99 / max sit above CycloneDDS's on S2, P6 and P5a.
   - At or below both stacks on S1, P4 and P7.

## Tables

### p50 / p99 / max (ms)
| cell | arm | cand runs: p50 / p99 / max ms | 7fb539cc runs: p50 / p99 / max | tail flag |
|---|---|---|---|---|
| S2 1 MiB | AUTO | 6: 2,309 / 10,264 / 10,264 | 6: 2,309 / 5,465 / 5,465 | **p99 10,264 vs 5,465; max 10,264 vs 5,465** |
| S2 1 MiB | fmtu | 6: 2,308 / 4,648 / 4,648 | 6: 2,324 / 5,158 / 5,158 | - |
| S1 1 MiB | AUTO | 3: 2,248 / 2,491 / 2,491 | 3: 2,250 / 6,177 / 6,177 | - |
| S1 1 MiB | fmtu | 3: 2,253 / 2,447 / 2,447 | 3: 2,251 / 2,617 / 2,617 | - |
| P6 1 MiB | AUTO | 3: 299 / 3,863 / 7,861 | 3: 299 / 4,590 / 5,416 | **max 7,861 vs 5,416** |
| P6 1 MiB | fmtu | 3: 299 / 3,547 / 5,428 | 3: 299 / 3,521 / 4,154 | **max 5,428 vs 4,154** |
| P4 1 MiB | AUTO | 3: 451 / 2,242 / 2,330 | 3: 453 / 2,233 / 2,382 | - |
| P4 1 MiB | fmtu | 3: 454 / 2,253 / 2,253 | 3: 449 / 2,250 / 2,274 | - |
| P7 1 MiB | AUTO | 3: 522 / 1,651 / 2,104 | 3: 522 / 1,957 / 2,176 | - |
| P7 1 MiB | fmtu | 3: 522 / 1,738 / 1,980 | 3: 522 / 1,488 / 1,528 | **max 1,980 vs 1,528** |
| P5a 1 MiB | AUTO | 3: 884 / 1,603 / 1,692 | 3: 884 / 1,471 / 1,765 | - |
| P5a 1 MiB | fmtu | 3: 884 / 1,584 / 1,592 | 3: 884 / 1,374 / 1,769 | - |
| P5b 1 MiB | AUTO | 3: 883 / 1,043 / 1,142 | 3: 883 / 1,290 / 1,485 | - |
| P5b 1 MiB | fmtu | 3: 847 / 1,074 / 1,708 | 3: 776 / 1,283 / 1,506 | - |
| M1 128 KiB | AUTO | 3: 42 / 113 / 113 | 3: 42 / 105 / 105 | - |
| M1 128 KiB | fmtu | 3: 42 / 65 / 65 | 3: 42 / 61 / 61 | - |

| cell | cand AUTO | cand fmtu | CycloneDDS | Fast DDS | p99 / max vs both DDS |
|---|---|---|---|---|---|
| S2 1 MiB | 2,309 / 10,264 / 10,264 | 2,308 / 4,648 / 4,648 | 3,802 / 4,611 / 4,611 | 27,152 / 31,196 / 31,196 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| S1 1 MiB | 2,248 / 2,491 / 2,491 | 2,253 / 2,447 / 2,447 | 2,513 / 2,732 / 2,732 | 31,579 / 34,383 / 34,383 | TickLE p99 and max below both |
| P6 1 MiB | 299 / 3,863 / 7,861 | 299 / 3,547 / 5,428 | 818 / 2,207 / 2,236 | 1,083 / 6,042 / 6,054 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| P4 1 MiB | 451 / 2,242 / 2,330 | 454 / 2,253 / 2,253 | 819 / 2,383 / 2,507 | 3,044 / 17,923 / 18,927 | TickLE p99 and max below both |
| P7 1 MiB | 522 / 1,651 / 2,104 | 522 / 1,738 / 1,980 | 819 / 1,861 / 2,591 | 2,163 / 5,562 / 5,706 | TickLE p99 and max below both |
| P5a 1 MiB | 884 / 1,603 / 1,692 | 884 / 1,584 / 1,592 | 842 / 1,151 / 1,196 | 1,325 / 8,326 / 8,550 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| P5b 1 MiB | 883 / 1,043 / 1,142 | 847 / 1,074 / 1,708 | 918 / 1,108 / 1,158 | 3,927 / 9,025 / 9,176 | TickLE p99 or max above a DDS stack: fmtu |
| M1 128 KiB | 42 / 113 / 113 | 42 / 65 / 65 | 55 / 216 / 216 | 91 / 93 / 93 | TickLE p99 or max above a DDS stack: AUTO |

TAIL FLAGS: S2 rl1m AUTO: p99 10,264 vs 5,465; max 10,264 vs 5,465; P6 rl1m AUTO: max 7,861 vs 5,416; P6 rl1m fmtu: max 5,428 vs 4,154; P7 rl1m fmtu: max 1,980 vs 1,528

### Queue-guard trips per run (rate_queue_trips)
| cell | arm | 9b8e807e rate_queue_trips per run (median) | 7fb539cc per run (median) |
|---|---|---|---|
| S2 rl1m | AUTO | 1, 4, 3, 2, 6, 6 (3.5) | 2, 4, 5, 5, 6, 6 (5) |
| S2 rl1m | fmtu | 4, 2, 5, 5, 4, 4 (4) | 3, 4, 5, 5, 6, 5 (5) |
| S1 rl1m | AUTO | 50, 40, 65 (50) | 58, 44, 34 (44) |
| S1 rl1m | fmtu | 58, 57, 39 (57) | 40, 63, 57 (57) |
| P6 rl1m | AUTO | 3, 2, 1 (2) | 3, 5, 6 (5) |
| P6 rl1m | fmtu | 2, 2, 2 (2) | 2, 0, 3 (2) |
| P4 rl1m | AUTO | 10, 10, 38 (10) | 13, 24, 19 (19) |
| P4 rl1m | fmtu | 6, 10, 8 (8) | 15, 13, 8 (13) |
| P7 rl1m | AUTO | 6, 12, 8 (8) | 8, 4, 16 (8) |
| P7 rl1m | fmtu | 7, 7, 13 (7) | 3, 11, 18 (11) |
| P5a rl1m | AUTO | 8, 6, 4 (6) | 12, 10, 8 (10) |
| P5a rl1m | fmtu | 3, 10, 5 (5) | 9, 8, 6 (8) |
| P5b rl1m | AUTO | 4, 9, 6 (6) | 13, 14, 6 (13) |
| P5b rl1m | fmtu | 7, 4, 9 (7) | 12, 7, 10 (10) |
| M1 rl128k | AUTO | 0, 0, 0 (0) | 0, 0, 0 (0) |
| M1 rl128k | fmtu | 0, 0, 0 (0) | 0, 0, 0 (0) |

### Collapses / undelivered
```
TOTAL karn: 0 collapse(s) in 6 runs
TOTAL 7fb539cc: 0 collapse(s) in 6 runs
TOTAL karn: 0 collapse(s) in 12 runs
TOTAL 7fb539cc: 0 collapse(s) in 12 runs
undelivered karn:
TOTAL undelivered: 0
undelivered a7:
TOTAL undelivered: 0
```
