# Tail A/B (aa394c1e vs A 7fb539cc vs A+B′ c00b9821) and the 391ecb74 add-on (7fb539cc vs c970a243), 2026-12-03/04

## Setup
- **Rig:** emulation with `tc netem` on two Raspberry Pi 5s, not real Wi-Fi or 5G. The real `eth0`/`wlan0` were not touched.
- **Arms:** both TickLE arms (AUTO = `tickle-ad`, fmtu = `tickle-ad-fmtu`).
- **Runs:** builds interleaved round by round, pcaps on; every run's .near (RATETRACE, RSTATS) and .far are kept.
- **DDS columns:** the fresh CycloneDDS / Fast DDS runs of `wtc_train10_20261202`.
- **Tail flag (report only):** p99 more than 1.2x and +50 ms above the reference, or max more than 1.25x and +100 ms above.
- **Raw data:** `~/rig_results_safe/wtc_ab_tail_20261203` (19:12-00:00, 126 runs) and `wtc_ab_391e_20261203` (00:01-01:15, 48 runs; S2 at 6 runs per arm).
- The aa394c1e full run was stopped at its first run by the coordinator (`TR_STOPPED_BY_MAIN`, session ended clean).

## Verdict
1. **Tail A/B winner: A (7fb539cc).** Picked on tails with no clear p50 regression, by the coordinator's rule.
   - Better tails than aa394c1e on N4, M2, RS and P5b fmtu.
   - Two flags: P5b 1 MiB AUTO max 1,948 vs 1,501 ms; M1 128 KiB AUTO 256 vs 107 ms.
   - A+B′ (c00b9821) fixes S1 AUTO's tail (2,666 vs 7,123 ms), but adds four flags: S2 both arms, RS AUTO, M1 128 KiB fmtu.
   - All three builds: 0 collapses, 0 undelivered.
2. **391ecb74 (as c970a243 on 7fb539cc) is not the smoke candidate.** It fixes M1 128 KiB AUTO (max 101 vs 248 ms) and does not hurt S1. But it hurts S2 1 MiB AUTO: over 6 runs its maxima are 3.1-13.0 s against 2.5-3.7 s.
3. **Smoke candidate: 7fb539cc.**
   - Watch S2 1 MiB fmtu. Over 12 S2 runs, 7fb539cc had 1 collapse and 1 undelivered sample, both in fmtu run 1 (max 8,521 ms). c970a243 had none.
   - P5a 128 KiB stays an accepted exception on both arms, a trade-off for the user.
   - P5a 1 MiB vs CycloneDDS is not winnable with this design.

## Table 1: tail A/B, candidate A (7fb539cc) vs aa394c1e
| cell | arm | cand runs: p50 / p99 / max ms | aa394c1e runs: p50 / p99 / max | tail flag |
|---|---|---|---|---|
| S1 1 MiB | AUTO | 3: 2,251 / 6,505 / 6,505 | 3: 2,256 / 7,123 / 7,123 | - |
| S1 1 MiB | fmtu | 3: 2,248 / 2,346 / 2,346 | 3: 2,250 / 2,552 / 2,552 | - |
| S2 1 MiB | AUTO | 3: 2,323 / 3,171 / 3,171 | 3: 2,320 / 3,726 / 3,726 | - |
| S2 1 MiB | fmtu | 3: 2,352 / 3,997 / 3,997 | 3: 2,299 / 3,467 / 3,467 | - |
| N4 1 MiB | AUTO | 3: 677 / 1,020 / 1,913 | 3: 665 / 1,883 / 2,783 | - |
| N4 1 MiB | fmtu | 3: 637 / 1,044 / 1,087 | 3: 694 / 1,654 / 1,662 | - |
| P5b 1 MiB | AUTO | 3: 853 / 1,145 / 1,948 | 3: 760 / 1,105 / 1,501 | **max 1,948 vs 1,501** |
| P5b 1 MiB | fmtu | 3: 782 / 920 / 926 | 3: 881 / 1,771 / 2,286 | - |
| M2 1 MiB | AUTO | 3: 378 / 820 / 820 | 3: 352 / 1,431 / 1,431 | - |
| M2 1 MiB | fmtu | 3: 348 / 582 / 582 | 3: 368 / 759 / 759 | - |
| RS 1 MiB | AUTO | 3: 304 / 3,486 / 4,292 | 3: 307 / 3,658 / 5,429 | - |
| RS 1 MiB | fmtu | 3: 306 / 3,915 / 6,739 | 3: 306 / 6,967 / 10,965 | - |
| M1 128 KiB | AUTO | 3: 42 / 256 / 256 | 3: 42 / 107 / 107 | **p99 256 vs 107; max 256 vs 107** |
| M1 128 KiB | fmtu | 3: 42 / 72 / 72 | 3: 42 / 78 / 78 | - |

| cell | cand AUTO | cand fmtu | CycloneDDS | Fast DDS | p99 / max vs both DDS |
|---|---|---|---|---|---|
| S1 1 MiB | 2,251 / 6,505 / 6,505 | 2,248 / 2,346 / 2,346 | 2,513 / 2,732 / 2,732 | 31,579 / 34,383 / 34,383 | TickLE p99 or max above a DDS stack: AUTO |
| S2 1 MiB | 2,323 / 3,171 / 3,171 | 2,352 / 3,997 / 3,997 | 3,802 / 4,611 / 4,611 | 27,152 / 31,196 / 31,196 | TickLE p99 and max below both |
| N4 1 MiB | 677 / 1,020 / 1,913 | 637 / 1,044 / 1,087 | 864 / 1,629 / 1,733 | 3,569 / 8,283 / 8,378 | TickLE p99 or max above a DDS stack: AUTO |
| P5b 1 MiB | 853 / 1,145 / 1,948 | 782 / 920 / 926 | 918 / 1,108 / 1,158 | 3,927 / 9,025 / 9,176 | TickLE p99 or max above a DDS stack: AUTO |
| M2 1 MiB | 378 / 820 / 820 | 348 / 582 / 582 | 867 / 1,463 / 1,463 | 1,224 / 4,087 / 4,087 | TickLE p99 and max below both |
| RS 1 MiB | 304 / 3,486 / 4,292 | 306 / 3,915 / 6,739 | 821 / 3,491 / 3,491 | 1,934 / 35,420 / 35,420 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| M1 128 KiB | 42 / 256 / 256 | 42 / 72 / 72 | 55 / 216 / 216 | 91 / 93 / 93 | TickLE p99 or max above a DDS stack: AUTO |

TAIL FLAGS: P5b rl1m AUTO: max 1,948 vs 1,501; M1 rl128k AUTO: p99 256 vs 107; max 256 vs 107

## Table 2: tail A/B, candidate A+B′ (c00b9821) vs aa394c1e
| cell | arm | cand runs: p50 / p99 / max ms | aa394c1e runs: p50 / p99 / max | tail flag |
|---|---|---|---|---|
| S1 1 MiB | AUTO | 3: 2,257 / 2,666 / 2,666 | 3: 2,256 / 7,123 / 7,123 | - |
| S1 1 MiB | fmtu | 3: 2,254 / 2,793 / 2,793 | 3: 2,250 / 2,552 / 2,552 | - |
| S2 1 MiB | AUTO | 3: 2,346 / 5,747 / 5,747 | 3: 2,320 / 3,726 / 3,726 | **p99 5,747 vs 3,726; max 5,747 vs 3,726** |
| S2 1 MiB | fmtu | 3: 2,364 / 4,600 / 4,600 | 3: 2,299 / 3,467 / 3,467 | **p99 4,600 vs 3,467; max 4,600 vs 3,467** |
| N4 1 MiB | AUTO | 3: 690 / 1,585 / 2,420 | 3: 665 / 1,883 / 2,783 | - |
| N4 1 MiB | fmtu | 3: 631 / 1,209 / 1,246 | 3: 694 / 1,654 / 1,662 | - |
| P5b 1 MiB | AUTO | 3: 882 / 1,141 / 1,145 | 3: 760 / 1,105 / 1,501 | - |
| P5b 1 MiB | fmtu | 3: 858 / 989 / 1,306 | 3: 881 / 1,771 / 2,286 | - |
| M2 1 MiB | AUTO | 3: 358 / 1,214 / 1,214 | 3: 352 / 1,431 / 1,431 | - |
| M2 1 MiB | fmtu | 3: 352 / 606 / 606 | 3: 368 / 759 / 759 | - |
| RS 1 MiB | AUTO | 3: 307 / 6,247 / 6,465 | 3: 307 / 3,658 / 5,429 | **p99 6,247 vs 3,658; ** |
| RS 1 MiB | fmtu | 3: 300 / 5,430 / 6,539 | 3: 306 / 6,967 / 10,965 | - |
| M1 128 KiB | AUTO | 3: 42 / 100 / 100 | 3: 42 / 107 / 107 | - |
| M1 128 KiB | fmtu | 3: 42 / 282 / 282 | 3: 42 / 78 / 78 | **p99 282 vs 78; max 282 vs 78** |

| cell | cand AUTO | cand fmtu | CycloneDDS | Fast DDS | p99 / max vs both DDS |
|---|---|---|---|---|---|
| S1 1 MiB | 2,257 / 2,666 / 2,666 | 2,254 / 2,793 / 2,793 | 2,513 / 2,732 / 2,732 | 31,579 / 34,383 / 34,383 | TickLE p99 or max above a DDS stack: fmtu |
| S2 1 MiB | 2,346 / 5,747 / 5,747 | 2,364 / 4,600 / 4,600 | 3,802 / 4,611 / 4,611 | 27,152 / 31,196 / 31,196 | TickLE p99 or max above a DDS stack: AUTO |
| N4 1 MiB | 690 / 1,585 / 2,420 | 631 / 1,209 / 1,246 | 864 / 1,629 / 1,733 | 3,569 / 8,283 / 8,378 | TickLE p99 or max above a DDS stack: AUTO |
| P5b 1 MiB | 882 / 1,141 / 1,145 | 858 / 989 / 1,306 | 918 / 1,108 / 1,158 | 3,927 / 9,025 / 9,176 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| M2 1 MiB | 358 / 1,214 / 1,214 | 352 / 606 / 606 | 867 / 1,463 / 1,463 | 1,224 / 4,087 / 4,087 | TickLE p99 and max below both |
| RS 1 MiB | 307 / 6,247 / 6,465 | 300 / 5,430 / 6,539 | 821 / 3,491 / 3,491 | 1,934 / 35,420 / 35,420 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| M1 128 KiB | 42 / 100 / 100 | 42 / 282 / 282 | 55 / 216 / 216 | 91 / 93 / 93 | TickLE p99 or max above a DDS stack: AUTO, fmtu |

TAIL FLAGS: S2 rl1m AUTO: p99 5,747 vs 3,726; max 5,747 vs 3,726; S2 rl1m fmtu: p99 4,600 vs 3,467; max 4,600 vs 3,467; RS rl1m AUTO: p99 6,247 vs 3,658; ; M1 rl128k fmtu: p99 282 vs 78; max 282 vs 78

Collapses / undelivered (tail A/B):
```
TOTAL base: 0 collapse(s) in 6 runs
TOTAL a: 0 collapse(s) in 6 runs
TOTAL ab: 0 collapse(s) in 6 runs
TOTAL base: 0 collapse(s) in 6 runs
TOTAL a: 0 collapse(s) in 6 runs
TOTAL ab: 0 collapse(s) in 6 runs
base:
TOTAL undelivered: 0
a:
TOTAL undelivered: 0
ab:
TOTAL undelivered: 0
```

## Table 3: 391ecb74 add-on, c970a243 (7fb539cc + 391ecb74) vs 7fb539cc (S2 at 6 runs per arm)
| cell | arm | cand runs: p50 / p99 / max ms | 7fb539cc runs: p50 / p99 / max | tail flag |
|---|---|---|---|---|
| M1 128 KiB | AUTO | 3: 42 / 101 / 101 | 3: 42 / 248 / 248 | - |
| M1 128 KiB | fmtu | 3: 42 / 75 / 75 | 3: 42 / 60 / 60 | - |
| S1 1 MiB | AUTO | 3: 2,247 / 2,601 / 2,601 | 3: 2,251 / 2,694 / 2,694 | - |
| S1 1 MiB | fmtu | 3: 2,242 / 2,297 / 2,297 | 3: 2,249 / 2,592 / 2,592 | - |
| S2 1 MiB | AUTO | 6: 2,373 / 13,040 / 13,040 | 6: 2,363 / 3,689 / 3,689 | **p99 13,040 vs 3,689; max 13,040 vs 3,689** |
| S2 1 MiB | fmtu | 6: 2,323 / 4,027 / 4,027 | 6: 2,314 / 8,521 / 8,521 | - |

| cell | cand AUTO | cand fmtu | CycloneDDS | Fast DDS | p99 / max vs both DDS |
|---|---|---|---|---|---|
| M1 128 KiB | 42 / 101 / 101 | 42 / 75 / 75 | 55 / 216 / 216 | 91 / 93 / 93 | TickLE p99 or max above a DDS stack: AUTO |
| S1 1 MiB | 2,247 / 2,601 / 2,601 | 2,242 / 2,297 / 2,297 | 2,513 / 2,732 / 2,732 | 31,579 / 34,383 / 34,383 | TickLE p99 and max below both |
| S2 1 MiB | 2,373 / 13,040 / 13,040 | 2,323 / 4,027 / 4,027 | 3,802 / 4,611 / 4,611 | 27,152 / 31,196 / 31,196 | TickLE p99 or max above a DDS stack: AUTO |

TAIL FLAGS: S2 rl1m AUTO: p99 13,040 vs 3,689; max 13,040 vs 3,689

Collapses / undelivered (add-on):
```
TOTAL c391: 0 collapse(s) in 6 runs
TOTAL 7fb539cc: 0 collapse(s) in 6 runs
TOTAL c391: 0 collapse(s) in 12 runs
TOTAL 7fb539cc: 1 collapse(s) in 12 runs
c391:
TOTAL undelivered: 0
win:
S2 rl1m fmtu r1: 1 undelivered (published 15, delivered 14, pre-match 0)
TOTAL undelivered: 1
```
