# Karn start-up fix A/B: ff0e0c53 (karn2) vs 9b8e807e (karn) vs 7fb539cc (ab/algo-2.3), 2026-12-05, report only

## Setup
- **Rig:** emulation with `tc netem` on two Raspberry Pi 5s, not real Wi-Fi or 5G. The real `eth0`/`wlan0` were not touched. No branch moved, no default changed.
- **ff0e0c53:** 7fb539cc + Karn on the queue guard only after the guard has 3 samples.
- **Runs:** 90 runs, 02:42-05:55, all 1 MiB, the three builds interleaved per round, pcaps on.
  - S2 AUTO: 12 rounds.
  - S1 AUTO: 6 rounds.
  - S2 fmtu, P6 AUTO, P6 fmtu, P7 fmtu: 3 rounds each.
- **DDS columns:** the fresh CycloneDDS / Fast DDS runs of `wtc_train10_20261202`.
- **Raw data:** `~/rig_results_safe/wtc_ab_karn2_20261205`. Per-run first-sample latency, first queue-guard trip time and trip count are in `per_run.md`; per-build medians in `per_build_summary.txt`.

## Summary
1. **Collapses / undelivered:**

   | build | collapses (S1 + S2) | undelivered |
   |---|---|---|
   | ff0e0c53 | 0 / 15 | 0 |
   | 9b8e807e | **1 / 15** (S2 AUTO r7: 4.8 s below 1 Mbit/s, first sample 7.8 s) | **1** (P7 fmtu r3) |
   | 7fb539cc | 0 / 15 | 0 |

2. **Start-up (S2 / S1 1 MiB AUTO).** 7fb539cc is the best of the three. Both Karn variants trip the guard later and have longer first samples.

   | cell | build | first-sample max ms | first guard trip, median s | pooled p99 / max ms |
   |---|---|---|---|---|
   | S2 AUTO | ff0e0c53 | 7,021 | 1.49 | 7,021 / 7,305 |
   | S2 AUTO | 9b8e807e | 7,793 | 5.13 | 6,117 / 7,793 |
   | S2 AUTO | 7fb539cc | **4,242** | **0.54** | **4,296 / 4,526** |
   | S1 AUTO | ff0e0c53 | 5,622 | **10.19** | 5,622 / 5,622 (flag vs 9b8e807e) |
   | S1 AUTO | 9b8e807e | 4,401 | 0.72 | 4,401 / 4,401 |
   | S1 AUTO | 7fb539cc | **3,322** | 1.22 | **3,322 / 3,322** |

   - **First-sample median:** S2 2,568 / 2,740 / 2,540 ms; S1 2,872 / 2,484 / 2,357 ms (ff0e0c53 / 9b8e807e / 7fb539cc).
   - **ff0e0c53 restores early guard trips on S2** (1.49 s vs Karn's 5.13 s). On S1 its first trip comes at 10.2 s, and its S1 tail is the worst of the three.
3. **The cells with 9b8e807e tail regressions:**
   - **S2 fmtu:** max ff0e0c53 3,347 / 9b8e807e 3,422 / 7fb539cc 4,305 ms.
   - **P6 AUTO:** p99 ff0e0c53 3,946 / 9b8e807e 5,866 / 7fb539cc 3,821 ms.
   - **P6 fmtu:** max 5,505 / 5,317 / 6,790 ms.
   - **P7 fmtu:** max 2,533 / 1,757 / 3,359 ms.
   - p50 is equal across builds (S2 2,292-2,329, S1 2,247-2,250, P6 299, P7 516-525 ms).
4. **No bimodal cell appeared.** P6 and P7 p50 are tight (299 ms; 516-525 ms).
5. **Against the DDS stacks:**
   - S2 1 MiB AUTO max is above CycloneDDS's 4,611 ms on both Karn variants. 7fb539cc's 4,526 is just below.
   - P6 1 MiB tails are above CycloneDDS's 2,236 ms on all builds.
   - S1, S2 fmtu and P7 are at or below both stacks.
6. **Reading:** neither Karn variant improves on 7fb539cc's start-up. The earlier first guard trip on 7fb539cc goes with its lower first-sample tail on S2 and S1.

## Tables

### p50 / p99 / max (ms) vs 9b8e807e, 7fb539cc and both DDS stacks
| cell | arm | cand runs: p50 / p99 / max ms | 9b8e807e runs: p50 / p99 / max | 7fb539cc runs: p50 / p99 / max | tail flag |
|---|---|---|---|---|---|
| S2 1 MiB | AUTO | 12: 2,321 / 7,021 / 7,305 | 12: 2,305 / 6,117 / 7,793 | 12: 2,323 / 4,296 / 4,526 | - |
| S2 1 MiB | fmtu | 3: 2,292 / 3,347 / 3,347 | 3: 2,314 / 3,422 / 3,422 | 3: 2,329 / 4,305 / 4,305 | - |
| S1 1 MiB | AUTO | 6: 2,247 / 5,622 / 5,622 | 6: 2,250 / 4,401 / 4,401 | 6: 2,248 / 3,322 / 3,322 | **p99 5,622 vs 4,401; max 5,622 vs 4,401** |
| P6 1 MiB | AUTO | 3: 299 / 3,946 / 5,944 | 3: 299 / 5,866 / 5,938 | 3: 299 / 3,821 / 5,670 | - |
| P6 1 MiB | fmtu | 3: 299 / 5,065 / 5,505 | 3: 299 / 3,166 / 5,317 | 3: 299 / 4,304 / 6,790 | - |
| P7 1 MiB | fmtu | 3: 522 / 1,830 / 2,533 | 3: 525 / 1,746 / 1,757 | 3: 516 / 2,344 / 3,359 | - |

| cell | cand AUTO | cand fmtu | CycloneDDS | Fast DDS | p99 / max vs both DDS |
|---|---|---|---|---|---|
| S2 1 MiB | 2,321 / 7,021 / 7,305 | 2,292 / 3,347 / 3,347 | 3,802 / 4,611 / 4,611 | 27,152 / 31,196 / 31,196 | TickLE p99 or max above a DDS stack: AUTO |
| S1 1 MiB | 2,247 / 5,622 / 5,622 | - | 2,513 / 2,732 / 2,732 | 31,579 / 34,383 / 34,383 | - |
| P6 1 MiB | 299 / 3,946 / 5,944 | 299 / 5,065 / 5,505 | 818 / 2,207 / 2,236 | 1,083 / 6,042 / 6,054 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| P7 1 MiB | - | 522 / 1,830 / 2,533 | 819 / 1,861 / 2,591 | 2,163 / 5,562 / 5,706 | - |

TAIL FLAGS: S1 rl1m AUTO: p99 5,622 vs 4,401; max 5,622 vs 4,401

### Per build: first sample, first queue-guard trip, queue trips
```
S2 1 MiB   AUTO ff0e0c53  runs 12 | first sample median   2568 max   7021 | first trip median  1.49 s (12 runs tripped) | queue trips median    4
S2 1 MiB   AUTO 9b8e807e  runs 12 | first sample median   2740 max   7793 | first trip median  5.13 s (12 runs tripped) | queue trips median    3
S2 1 MiB   AUTO 7fb539cc  runs 12 | first sample median   2540 max   4242 | first trip median  0.54 s (12 runs tripped) | queue trips median    6
S2 1 MiB   fmtu ff0e0c53  runs  3 | first sample median   2392 max   2427 | first trip median  5.16 s (3 runs tripped) | queue trips median    4
S2 1 MiB   fmtu 9b8e807e  runs  3 | first sample median   2326 max   2419 | first trip median  4.79 s (3 runs tripped) | queue trips median    3
S2 1 MiB   fmtu 7fb539cc  runs  3 | first sample median   2739 max   2938 | first trip median  4.60 s (3 runs tripped) | queue trips median    6
S1 1 MiB   AUTO ff0e0c53  runs  6 | first sample median   2872 max   5622 | first trip median 10.19 s (6 runs tripped) | queue trips median   54
S1 1 MiB   AUTO 9b8e807e  runs  6 | first sample median   2484 max   4401 | first trip median  0.72 s (6 runs tripped) | queue trips median   56
S1 1 MiB   AUTO 7fb539cc  runs  6 | first sample median   2357 max   3322 | first trip median  1.22 s (6 runs tripped) | queue trips median   50
P6 1 MiB   AUTO ff0e0c53  runs  3 | first sample median    371 max    371 | first trip median  4.04 s (3 runs tripped) | queue trips median    3
P6 1 MiB   AUTO 9b8e807e  runs  3 | first sample median    374 max    387 | first trip median 16.28 s (3 runs tripped) | queue trips median    3
P6 1 MiB   AUTO 7fb539cc  runs  3 | first sample median    361 max    374 | first trip median 12.28 s (3 runs tripped) | queue trips median    3
P6 1 MiB   fmtu ff0e0c53  runs  3 | first sample median    321 max    328 | first trip median 16.17 s (3 runs tripped) | queue trips median    2
P6 1 MiB   fmtu 9b8e807e  runs  3 | first sample median    321 max    329 | first trip median 11.98 s (3 runs tripped) | queue trips median    2
P6 1 MiB   fmtu 7fb539cc  runs  3 | first sample median    322 max    331 | first trip median 11.99 s (3 runs tripped) | queue trips median    3
P7 1 MiB   fmtu ff0e0c53  runs  3 | first sample median    468 max    475 | first trip median 12.18 s (3 runs tripped) | queue trips median    4
P7 1 MiB   fmtu 9b8e807e  runs  3 | first sample median    466 max    466 | first trip median  8.96 s (3 runs tripped) | queue trips median   12
P7 1 MiB   fmtu 7fb539cc  runs  3 | first sample median    464 max    465 | first trip median  4.42 s (3 runs tripped) | queue trips median    4
```

### Per run
| cell | arm | build | run | p50 ms | first sample ms | first queue-guard trip (s from first round) | queue trips | max ms |
|---|---|---|---|---|---|---|---|---|
| S2 1 MiB | AUTO | ff0e0c53 | r10 | 2,286 | 2,888 | 0.95 | 4 | 4,987 |
| S2 1 MiB | AUTO | ff0e0c53 | r11 | 2,342 | 7,021 | 0.32 | 3 | 7,021 |
| S2 1 MiB | AUTO | ff0e0c53 | r12 | 2,245 | 2,215 | 0.49 | 4 | 2,739 |
| S2 1 MiB | AUTO | ff0e0c53 | r1 | 2,510 | 2,510 | 2.41 | 6 | 5,354 |
| S2 1 MiB | AUTO | ff0e0c53 | r2 | 2,367 | 3,075 | 2.39 | 4 | 7,305 |
| S2 1 MiB | AUTO | ff0e0c53 | r3 | 2,312 | 2,543 | 2.53 | 2 | 2,640 |
| S2 1 MiB | AUTO | ff0e0c53 | r4 | 2,355 | 2,592 | 0.36 | 5 | 2,592 |
| S2 1 MiB | AUTO | ff0e0c53 | r5 | 2,361 | 2,213 | 5.00 | 3 | 3,149 |
| S2 1 MiB | AUTO | ff0e0c53 | r6 | 2,356 | 5,566 | 0.50 | 4 | 5,566 |
| S2 1 MiB | AUTO | ff0e0c53 | r7 | 2,316 | 2,217 | 21.91 | 4 | 3,633 |
| S2 1 MiB | AUTO | ff0e0c53 | r8 | 2,253 | 2,593 | 2.03 | 2 | 3,430 |
| S2 1 MiB | AUTO | ff0e0c53 | r9 | 2,318 | 2,251 | 0.12 | 5 | 3,323 |
| S2 1 MiB | AUTO | 9b8e807e | r10 | 2,296 | 3,011 | 1.27 | 3 | 3,011 |
| S2 1 MiB | AUTO | 9b8e807e | r11 | 2,288 | 2,274 | 8.46 | 2 | 5,400 |
| S2 1 MiB | AUTO | 9b8e807e | r12 | 2,292 | 3,331 | 0.60 | 3 | 3,331 |
| S2 1 MiB | AUTO | 9b8e807e | r1 | 2,392 | 3,674 | 6.63 | 3 | 5,979 |
| S2 1 MiB | AUTO | 9b8e807e | r2 | 2,272 | 4,655 | 9.25 | 1 | 4,655 |
| S2 1 MiB | AUTO | 9b8e807e | r3 | 2,330 | 2,238 | 0.44 | 5 | 3,276 |
| S2 1 MiB | AUTO | 9b8e807e | r4 | 2,301 | 2,237 | 0.62 | 3 | 2,627 |
| S2 1 MiB | AUTO | 9b8e807e | r5 | 2,273 | 2,274 | 4.73 | 3 | 4,341 |
| S2 1 MiB | AUTO | 9b8e807e | r6 | 2,469 | 2,469 | 5.53 | 4 | 5,162 |
| S2 1 MiB | AUTO | 9b8e807e | r7 | 2,316 | 7,793 | 16.97 | 1 | 7,793 |
| S2 1 MiB | AUTO | 9b8e807e | r8 | 2,287 | 2,247 | 2.04 | 6 | 3,375 |
| S2 1 MiB | AUTO | 9b8e807e | r9 | 2,369 | 3,035 | 12.98 | 4 | 3,035 |
| S2 1 MiB | AUTO | 7fb539cc | r10 | 2,587 | 2,842 | 0.23 | 10 | 3,352 |
| S2 1 MiB | AUTO | 7fb539cc | r11 | 2,336 | 2,676 | 1.09 | 7 | 3,594 |
| S2 1 MiB | AUTO | 7fb539cc | r12 | 2,267 | 2,316 | 0.52 | 6 | 3,226 |
| S2 1 MiB | AUTO | 7fb539cc | r1 | 2,315 | 4,242 | 2.81 | 3 | 4,242 |
| S2 1 MiB | AUTO | 7fb539cc | r2 | 2,262 | 2,233 | 0.27 | 4 | 2,934 |
| S2 1 MiB | AUTO | 7fb539cc | r3 | 2,320 | 2,760 | 0.56 | 6 | 2,760 |
| S2 1 MiB | AUTO | 7fb539cc | r4 | 2,337 | 2,223 | 0.26 | 7 | 4,277 |
| S2 1 MiB | AUTO | 7fb539cc | r5 | 2,284 | 2,284 | 1.31 | 5 | 2,820 |
| S2 1 MiB | AUTO | 7fb539cc | r6 | 2,424 | 2,215 | 0.77 | 5 | 3,046 |
| S2 1 MiB | AUTO | 7fb539cc | r7 | 2,351 | 2,559 | 0.43 | 9 | 3,670 |
| S2 1 MiB | AUTO | 7fb539cc | r8 | 2,352 | 2,522 | 0.66 | 3 | 4,526 |
| S2 1 MiB | AUTO | 7fb539cc | r9 | 2,327 | 2,646 | 0.15 | 6 | 4,296 |
| S2 1 MiB | fmtu | ff0e0c53 | r1 | 2,292 | 2,427 | 0.99 | 3 | 2,435 |
| S2 1 MiB | fmtu | ff0e0c53 | r2 | 2,306 | 2,353 | 5.39 | 4 | 2,478 |
| S2 1 MiB | fmtu | ff0e0c53 | r3 | 2,289 | 2,392 | 5.16 | 5 | 3,347 |
| S2 1 MiB | fmtu | 9b8e807e | r1 | 2,340 | 2,314 | 5.62 | 2 | 2,821 |
| S2 1 MiB | fmtu | 9b8e807e | r2 | 2,277 | 2,326 | 4.79 | 3 | 3,255 |
| S2 1 MiB | fmtu | 9b8e807e | r3 | 2,323 | 2,419 | 2.20 | 5 | 3,422 |
| S2 1 MiB | fmtu | 7fb539cc | r1 | 2,322 | 2,938 | 0.82 | 5 | 2,938 |
| S2 1 MiB | fmtu | 7fb539cc | r2 | 2,298 | 2,739 | 8.61 | 7 | 2,739 |
| S2 1 MiB | fmtu | 7fb539cc | r3 | 2,459 | 2,459 | 4.60 | 6 | 4,305 |
| S1 1 MiB | AUTO | ff0e0c53 | r1 | 2,253 | 2,272 | 16.33 | 55 | 2,272 |
| S1 1 MiB | AUTO | ff0e0c53 | r2 | 2,251 | 5,622 | 12.34 | 45 | 5,622 |
| S1 1 MiB | AUTO | ff0e0c53 | r3 | 2,247 | 2,779 | 12.18 | 60 | 2,779 |
| S1 1 MiB | AUTO | ff0e0c53 | r4 | 2,245 | 2,966 | 0.49 | 52 | 2,966 |
| S1 1 MiB | AUTO | ff0e0c53 | r5 | 2,249 | 2,253 | 8.20 | 50 | 2,349 |
| S1 1 MiB | AUTO | ff0e0c53 | r6 | 2,245 | 3,289 | 1.69 | 55 | 3,289 |
| S1 1 MiB | AUTO | 9b8e807e | r1 | 2,259 | 2,713 | 0.69 | 59 | 2,713 |
| S1 1 MiB | AUTO | 9b8e807e | r2 | 2,255 | 3,109 | 12.23 | 57 | 3,109 |
| S1 1 MiB | AUTO | 9b8e807e | r3 | 2,239 | 2,254 | 0.49 | 49 | 2,269 |
| S1 1 MiB | AUTO | 9b8e807e | r4 | 2,248 | 2,225 | 12.23 | 55 | 2,265 |
| S1 1 MiB | AUTO | 9b8e807e | r5 | 2,251 | 2,253 | 0.75 | 64 | 2,284 |
| S1 1 MiB | AUTO | 9b8e807e | r6 | 2,246 | 4,401 | 0.53 | 40 | 4,401 |
| S1 1 MiB | AUTO | 7fb539cc | r1 | 2,251 | 2,247 | 0.78 | 67 | 2,381 |
| S1 1 MiB | AUTO | 7fb539cc | r2 | 2,244 | 2,257 | 44.22 | 21 | 2,297 |
| S1 1 MiB | AUTO | 7fb539cc | r3 | 2,251 | 3,212 | 0.67 | 55 | 3,212 |
| S1 1 MiB | AUTO | 7fb539cc | r4 | 2,246 | 2,457 | 12.36 | 43 | 2,595 |
| S1 1 MiB | AUTO | 7fb539cc | r5 | 2,243 | 2,221 | 1.66 | 54 | 2,266 |
| S1 1 MiB | AUTO | 7fb539cc | r6 | 2,246 | 3,322 | 0.54 | 46 | 3,322 |
| P6 1 MiB | AUTO | ff0e0c53 | r1 | 299 | 362 | 0.42 | 3 | 3,946 |
| P6 1 MiB | AUTO | ff0e0c53 | r2 | 299 | 371 | 4.04 | 8 | 2,243 |
| P6 1 MiB | AUTO | ff0e0c53 | r3 | 299 | 371 | 16.08 | 1 | 5,944 |
| P6 1 MiB | AUTO | 9b8e807e | r1 | 299 | 373 | 11.99 | 3 | 5,938 |
| P6 1 MiB | AUTO | 9b8e807e | r2 | 299 | 387 | 16.28 | 2 | 5,866 |
| P6 1 MiB | AUTO | 9b8e807e | r3 | 299 | 374 | 28.24 | 4 | 2,407 |
| P6 1 MiB | AUTO | 7fb539cc | r1 | 299 | 361 | 0.30 | 4 | 5,670 |
| P6 1 MiB | AUTO | 7fb539cc | r2 | 299 | 360 | 12.28 | 3 | 3,184 |
| P6 1 MiB | AUTO | 7fb539cc | r3 | 299 | 374 | 28.23 | 3 | 3,821 |
| P6 1 MiB | fmtu | ff0e0c53 | r1 | 299 | 328 | 23.99 | 2 | 3,980 |
| P6 1 MiB | fmtu | ff0e0c53 | r2 | 299 | 320 | 16.17 | 5 | 5,505 |
| P6 1 MiB | fmtu | ff0e0c53 | r3 | 299 | 321 | 12.15 | 1 | 5,065 |
| P6 1 MiB | fmtu | 9b8e807e | r1 | 299 | 321 | 11.98 | 2 | 3,166 |
| P6 1 MiB | fmtu | 9b8e807e | r2 | 299 | 321 | 8.29 | 2 | 5,317 |
| P6 1 MiB | fmtu | 9b8e807e | r3 | 299 | 329 | 20.06 | 7 | 3,028 |
| P6 1 MiB | fmtu | 7fb539cc | r1 | 299 | 322 | 11.99 | 4 | 4,304 |
| P6 1 MiB | fmtu | 7fb539cc | r2 | 299 | 322 | 12.04 | 2 | 4,290 |
| P6 1 MiB | fmtu | 7fb539cc | r3 | 299 | 331 | 8.27 | 3 | 6,790 |
| P7 1 MiB | fmtu | ff0e0c53 | r1 | 522 | 464 | 4.05 | 4 | 2,533 |
| P7 1 MiB | fmtu | ff0e0c53 | r2 | 522 | 468 | 12.62 | 1 | 1,580 |
| P7 1 MiB | fmtu | ff0e0c53 | r3 | 523 | 475 | 12.18 | 7 | 1,830 |
| P7 1 MiB | fmtu | 9b8e807e | r1 | 525 | 465 | 8.97 | 25 | 1,757 |
| P7 1 MiB | fmtu | 9b8e807e | r2 | 522 | 466 | 8.96 | 12 | 1,464 |
| P7 1 MiB | fmtu | 9b8e807e | r3 | 537 | - | 4.28 | 4 | 1,746 |
| P7 1 MiB | fmtu | 7fb539cc | r1 | 513 | 464 | 4.43 | 4 | 3,359 |
| P7 1 MiB | fmtu | 7fb539cc | r2 | 522 | 464 | 4.42 | 1 | 1,456 |
| P7 1 MiB | fmtu | 7fb539cc | r3 | 522 | 465 | 4.25 | 8 | 1,829 |

### Collapses / undelivered
```
TOTAL karn2: 0 collapse(s) in 6 runs
TOTAL karn: 0 collapse(s) in 6 runs
TOTAL 7fb539cc: 0 collapse(s) in 6 runs
karn       AUTO r7  low-rate run  4.8 s  tail_abandoned 0  first sample 7,793 ms  p50 2,316  -> COLLAPSE
TOTAL karn2: 0 collapse(s) in 15 runs
TOTAL karn: 1 collapse(s) in 15 runs
TOTAL 7fb539cc: 0 collapse(s) in 15 runs
undelivered karn2:
TOTAL undelivered: 0
undelivered karn:
P7 rl1m fmtu r3: 1 undelivered (published 45, delivered 44, pre-match 0)
TOTAL undelivered: 1
undelivered a7:
TOTAL undelivered: 0
```
