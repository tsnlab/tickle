# ADAPTIVE 2.3.0 on ab/algo-2.3 = 7fb539cc: full benchmark (2026-12-04)

## What was run
- **Rig:** emulation with `tc netem` on two Raspberry Pi 5s, not real Wi-Fi or 5G. The real `eth0`/`wlan0` were not touched.
- **Build:** 7fb539cc = aa394c1e + fix A (a START whose readings come from its own queue ends at an estimate). ADAPTIVE is opt-in, default OFF.
- **Branch:** `ab/algo-2.3` was fast-forwarded 2e200dcf -> 7fb539cc after the smoke met the coordinator's condition (no tail flag, 0 collapses, 0 undelivered). Main, release, tags and defaults are untouched.
- **Full run:** 180 TickLE runs, 03:49-12:09, 15 workloads x 2 payloads x 2 arms x 3 runs.
- **DDS arms:** the fresh CycloneDDS / Fast DDS runs of `wtc_train10_20261202`.
- **Pcaps:** S1/S2 runs carry pcaps.
- **Raw data:** `~/rig_results_safe/wtc_win2_20261204`. Files: `score.md` (per arm and cell), `score_compact.md`, `full_tails.md` (p50 / p99 / max vs bdec801c and both DDS stacks), `tap_runs.md`.
- **Smoke:** `gate_regate.txt`, `smoke_tails.md`, `p5b_tail.txt`.

## Summary
1. **Delivery:** 0 undelivered in all 180 runs. No start-up collapse in the 12 S1/S2 runs.

2. **Totals** (WIN / TIE / LOSE over 15 workloads, strict per-run p50):

   | payload | arm | vs CycloneDDS | vs Fast DDS | vs 448b685f | vs 519fd93f (2.2.0) | vs bdec801c |
   |---|---|---|---|---|---|---|
   | 1 MiB | AUTO | 13/1/1 | 15/0/0 | 15/0/0 | 8/7/0 | 1/12/2 |
   | 1 MiB | fmtu | 13/2/0 | 15/0/0 | 14/1/0 | 8/7/0 | 5/10/0 |
   | 128 KiB | AUTO | 11/4/0 | 14/1/0 | 9/6/0 | 5/10/0 | 1/13/1 |
   | 128 KiB | fmtu | 11/4/0 | 12/3/0 | 9/6/0 | 4/11/0 | 1/14/0 |

   - **Against 2.2.0 (519fd93f):** no p50 loss on any cell.
   - **Against bdec801c**, strict per-run losses on AUTO:
     - N2 1 MiB: 67 vs 58 ms.
     - M2 1 MiB: 370 vs 361 ms.
     - S1 128 KiB: 281 vs 281 ms (strict).

3. **Known issues and trade-offs for the user:**
   - **P5a 1 MiB vs CycloneDDS (AUTO LOSE, 884 vs 842 ms):** not winnable with this design. The median sits on the 10 Mbit/s floor samples.
   - **P5a 128 KiB, both arms:** accepted exceptions. They are slower than bdec801c (52-55 vs 50-52 ms) but beat CycloneDDS (113 ms) and 519fd93f (84 ms).
   - **Tails above a DDS stack's** (p99 / max, ms):

     | cell | arm | TickLE | CycloneDDS |
     |---|---|---|---|
     | S1 1 MiB | AUTO | p99 7,120 | max 2,732 |
     | S2 1 MiB | AUTO | 5,704 | 4,611 |
     | S2 128 KiB | AUTO | 1,077 | 642 |
     | S2 128 KiB | fmtu | 735 | 642 |
     | RS 1 MiB | AUTO | max 6,467 | 3,491 |
     | RS 1 MiB | fmtu | max 5,590 | 3,491 |
     | P6 1 MiB | AUTO | max 6,543 | 2,236 |
     | P6 1 MiB | fmtu | max 5,460 | 2,236 |
     | P5a 1 MiB | both | p99 1,458-1,702 | p99 1,151 |
     | P4 1 MiB | AUTO | max 3,878 | 2,507 |
     | M2 1 MiB | AUTO | 1,543 | 1,463 |
     | N2 1 MiB | both | p99 1,732 | p99 1,487 |

     Also N1 / N3 / N4 128 KiB and P7 / P6 / P5b 128 KiB in single cells, all listed in `full_tails.md`.
   - **Tails at or below both DDS stacks:** P3 (both sizes), P4 128 KiB, M1 1 MiB, S1 128 KiB, RS 128 KiB, N2 128 KiB, P5a 128 KiB.
   - **Tail flags vs bdec801c (report only):** N1 1 MiB AUTO, N3 1 MiB AUTO, N4 128 KiB fmtu, P7 1 MiB fmtu, S1 1 MiB AUTO, M2 1 MiB AUTO, M2 128 KiB (both), P5b 128 KiB fmtu, P6 1 MiB (both), M1 1 MiB AUTO, S2 128 KiB AUTO.

4. **Research A/B of `ab/algo-2.3-oc` dcfdff98 vs 7fb539cc did not run.** dcfdff98 is built on aa394c1e and does not merge into the 7fb539cc tree (conflicts in `pacing_adaptive.h`, `test_train.c`). The implementer is asked for a rebased research build.

## Tables

Verdict columns: C = CycloneDDS, F = Fast DDS, X = fixed 95 %, 448 = 448b685f, then the same arm at 519fd93f, bdec801c, 86e92d39; W/T/L. ‡ = 7c6e4fe3 baseline.

#### 128 KiB: p50 ms (pooled) and verdicts

| workload | AUTO | fmtu | 448b685f | fixed 95 % | CycloneDDS | Fast DDS | AUTO / fmtu at 519fd93f | AUTO / fmtu at bdec801c | AUTO / fmtu at 86e92d39 | AUTO vs C/F/X/448/519fd93f/bdec801c/86e92d39 | fmtu vs C/F/X/448/519fd93f/bdec801c/86e92d39 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| RS | 51 | 51 | 84 | 60 | 62 | 92 | 53 / 52 | 51 / 48 | 53 / 54 | W/W/W/W/T/T/T | W/W/W/W/W/T/W |
| N1 | 35 | 37 | 37 | 35 | 32 | 39 | 42 / 41 | 36 / 35 | 39 / 40 | T/T/T/T/W/T/T | T/T/T/T/T/T/T |
| N2 | 14 | 14 | 55 | 15 | 14 | 15 | 15 / 14 | 14 / 14 | 16 / 19 | T/W/W/W/T/T/W | T/T/T/W/T/T/W |
| N3 | 26 | 27 | 73 | 24 | 26 | 28 | 26 / 27 | 25 / 25 | 29 / 26 | T/W/T/W/T/T/W | T/T/T/W/T/T/T |
| N4 | 101 | 107 | 147 | 109 | 127 | 122 | 125 / 121 | 100 / 97 | 118 / 122 | W/W/T/W/W/T/W | W/W/T/W/T/T/W |
| P7 | 73 | 70 | 85 | 71 | 84 | 131 | 78 / 84 | 74 / 74 | 83 / 77 | W/W/T/W/W/T/W | W/W/T/W/W/T/W |
| S1 | 281 | 282 | 281 ‡ | 292 | 307 | 3,603 | 281 / 281 | 281 / 281 | 291 / 287 | W/W/W/T/T/L/W | W/W/W/T/T/T/T |
| M2 | 87 | 88 | 92 | 76 | 99 | 105 | 82 / 82 | 90 / 81 | 84 / 98 | T/W/L/T/T/T/T | T/W/T/T/T/T/T |
| P3 | 84 | 79 | 95 | 89 | 101 | 161 | 89 / 84 | 84 / 84 | 85 / 81 | W/W/W/W/T/T/W | W/W/W/W/T/T/T |
| P4 | 63 | 65 | 76 | 70 | 83 | 131 | 66 / 64 | 66 / 63 | 69 / 68 | W/W/W/T/T/T/T | W/W/W/T/T/T/T |
| P5a | 54 | 52 | 105 | 71 | 113 | 92 | 94 / 83 | 52 / 52 | 88 / 87 | W/W/W/W/W/T/W | W/W/W/W/W/T/W |
| P5b | 71 | 65 | 104 | 72 | 113 | 92 | 93 / 84 | 53 / 59 | 87 / 87 | W/W/T/W/W/T/W | W/W/T/W/W/T/W |
| P6 | 42 | 42 | 44 | 45 | 55 | 90 | 42 / 42 | 42 / 42 | 44 / 43 | W/W/W/T/T/T/W | W/W/W/T/T/T/W |
| M1 | 42 | 42 | 46 | 44 | 55 | 91 | 42 / 42 | 42 / 42 | 43 / 43 | W/W/W/W/T/W/W | W/W/W/W/T/W/W |
| S2 | 320 | 328 | 350 ‡ | 321 | 412 | 2,287 | 321 / 310 | 300 / 341 | 328 / 338 | W/W/T/T/T/T/T | W/W/T/T/T/T/T |

#### 128 KiB: undelivered, retransmissions per run, rate tracking (within +-30 % / >1.3x / <0.7x), start-up settle

| workload | undeliv. AUTO / fmtu / 448 | retx AUTO / fmtu / 448 / fixed / AUTO@519fd93f / fmtu@519fd93f / AUTO@bdec801c / fmtu@bdec801c / AUTO@86e92d39 / fmtu@86e92d39 | AUTO tracking | fmtu tracking | 448 tracking | settle AUTO / fmtu / 448 |
|---|---|---|---|---|---|---|
| RS | 0/102 / 0/102 / 0/170 | 37 / 29 / 46 / 43 / 43 / 37 / 37 / 41 / 41 / 38 | 76 % / 5 % / 19 % | 80 % / 0 % / 20 % | 55 % / 23 % / 21 % | 4.0 s / 4.0 s / 4.0 s |
| N1 | 0/135 / 0/135 / 0/135 | 21 / 19 / 40 / 37 / 27 / 21 / 21 / 22 / 30 / 19 | 41 % / 46 % / 13 % | 52 % / 15 % / 34 % | 27 % / 14 % / 59 % | 8.0 s / 8.0 s / 32.0 s |
| N2 | 0/135 / 0/135 / 0/135 | 30 / 5 / 47 / 55 / 45 / 6 / 4 / 2 / 95 / 98 | 75 % / 10 % / 16 % | 83 % / 9 % / 8 % | 0 % / 16 % / 84 % | 8.0 s / 4.0 s / never |
| N3 | 0/135 / 0/135 / 0/135 | 4 / 5 / 50 / 55 / 10 / 4 / 3 / 4 / 55 / 3 | 77 % / 0 % / 23 % | 89 % / 0 % / 11 % | 0 % / 0 % / 100 % | 12.0 s / 8.0 s / never |
| N4 | 0/135 / 0/135 / 0/135 | 148 / 162 / 180 / 151 / 200 / 126 / 189 / 161 / 177 / 165 | 68 % / 6 % / 25 % | 66 % / 21 % / 13 % | 33 % / 10 % / 57 % | 8.0 s / 4.0 s / 16.0 s |
| P7 | 0/135 / 0/135 / 0/135 | 46 / 45 / 52 / 48 / 58 / 46 / 44 / 47 / 51 / 50 | 63 % / 21 % / 16 % | 65 % / 18 % / 17 % | 50 % / 27 % / 23 % | 4.0 s / 0.0 s / 8.0 s |
| S1 | 0/45 / 0/45 / 0/75 | 60 / 35 / 42 / 15 / 23 / 17 / 40 / 35 / 30 / 15 | 63 % / 29 % / 9 % | 89 % / 0 % / 11 % | 80 % / 13 % / 7 % | 4.1 s / 0.1 s / 16.1 s |
| M2 | 0/45 / 0/45 / 0/45 | 33 / 44 / 42 / 44 / 43 / 50 / 53 / 41 / 35 / 58 | 78 % / 0 % / 22 % | 27 % / 0 % / 73 % | 2 % / 0 % / 98 % | 8.0 s / 4.1 s / never |
| P3 | 0/135 / 0/135 / 0/135 | 43 / 52 / 49 / 47 / 48 / 36 / 40 / 49 / 47 / 38 | 77 % / 5 % / 18 % | 95 % / 0 % / 5 % | 76 % / 9 % / 15 % | 4.0 s / 0.0 s / 4.0 s |
| P4 | 0/135 / 0/135 / 0/135 | 45 / 52 / 58 / 51 / 42 / 48 / 45 / 50 / 50 / 41 | 81 % / 9 % / 10 % | 93 % / 0 % / 7 % | 72 % / 9 % / 19 % | 4.1 s / 0.1 s / 8.2 s |
| P5a | 0/135 / 0/135 / 0/135 | 48 / 46 / 59 / 50 / 56 / 43 / 47 / 47 / 49 / 46 | 67 % / 18 % / 14 % | 58 % / 30 % / 12 % | 31 % / 44 % / 25 % | 4.0 s / 0.0 s / 4.0 s |
| P5b | 0/135 / 0/135 / 0/135 | 46 / 44 / 53 / 50 / 54 / 46 / 42 / 52 / 55 / 43 | 69 % / 17 % / 14 % | 73 % / 3 % / 24 % | 58 % / 24 % / 18 % | 4.0 s / 0.0 s / 4.0 s |
| P6 | 0/114 / 0/114 / 0/114 | 38 / 38 / 46 / 46 / 49 / 28 / 44 / 33 / 41 / 40 | 90 % / 0 % / 10 % | 96 % / 0 % / 4 % | 65 % / 13 % / 22 % | 4.0 s / 0.0 s / 4.0 s |
| M1 | 0/45 / 0/45 / 0/45 | 17 / 17 / 17 / 18 / 17 / 13 / 17 / 15 / 18 / 13 | 76 % / 0 % / 24 % | 88 % / 0 % / 12 % | 64 % / 21 % / 15 % | 4.0 s / 0.0 s / 4.0 s |
| S2 | 0/45 / 0/45 / 0/75 | 116 / 104 / 107 / 80 / 91 / 75 / 107 / 135 / 105 / 76 | 82 % / 12 % / 6 % | 82 % / 4 % / 14 % | 49 % / 13 % / 38 % | 4.3 s / 0.2 s / 8.4 s |

#### 1 MiB: p50 ms (pooled) and verdicts

| workload | AUTO | fmtu | 448b685f | fixed 95 % | CycloneDDS | Fast DDS | AUTO / fmtu at 519fd93f | AUTO / fmtu at bdec801c | AUTO / fmtu at 86e92d39 | AUTO vs C/F/X/448/519fd93f/bdec801c/86e92d39 | fmtu vs C/F/X/448/519fd93f/bdec801c/86e92d39 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| RS | 306 | 300 | 388 | 450 | 821 | 1,934 | 314 / 323 | 308 / 306 | 341 / 323 | W/W/W/W/W/T/W | W/W/W/W/W/T/W |
| N1 | 157 | 151 | 243 | 149 | 239 | 426 | 161 / 160 | 147 / 146 | 186 / 177 | W/W/L/W/T/T/W | W/W/T/W/T/T/W |
| N2 | 67 | 61 | 221 | 67 | 160 | 141 | 73 / 66 | 58 / 62 | 66 / 64 | W/W/T/W/T/L/T | W/W/W/W/T/T/T |
| N3 | 108 | 104 | 193 | 114 | 214 | 347 | 112 / 104 | 107 / 105 | 117 / 112 | W/W/W/W/T/T/W | W/W/W/W/T/T/W |
| N4 | 691 | 695 | 891 | 656 | 864 | 3,569 | 741 / 822 | 687 / 766 | 764 / 749 | W/W/T/W/W/T/T | W/W/T/W/W/W/W |
| P7 | 522 | 520 | 557 | 522 | 819 | 2,163 | 562 / 568 | 565 / 523 | 579 / 590 | W/W/T/W/W/W/W | W/W/T/W/W/W/W |
| S1 | 2,249 | 2,249 | 2,258 | 2,374 | 2,513 | 31,091 | 2,281 / 2,284 | 2,251 / 2,261 | 2,401 / 2,404 | W/W/W/W/W/T/W | W/W/W/W/W/W/W |
| M2 | 370 | 356 | 506 | 371 | 867 | 1,224 | 371 / 353 | 361 / 360 | 373 / 381 | W/W/T/W/T/L/T | W/W/T/W/T/T/T |
| P3 | 626 | 626 | 634 | 633 | 876 | 2,218 | 628 / 629 | 630 / 626 | 631 / 632 | W/W/W/W/W/T/W | W/W/W/W/W/T/W |
| P4 | 454 | 455 | 521 | 513 | 819 | 3,044 | 476 / 468 | 468 / 468 | 494 / 495 | W/W/W/W/W/T/W | W/W/W/W/W/T/W |
| P5a | 884 | 883 | 890 | 833 | 842 | 1,325 | 886 / 884 | 883 / 883 | 904 / 932 | L/W/L/W/T/T/W | T/W/T/W/T/W/T |
| P5b | 808 | 878 | 884 | 830 | 918 | 3,439 | 884 / 884 | 768 / 883 | 880 / 888 | T/W/T/W/T/T/T | T/W/T/T/T/T/T |
| P6 | 299 | 299 | 328 | 330 | 818 | 1,083 | 305 / 303 | 299 / 300 | 316 / 317 | W/W/W/W/W/T/W | W/W/W/W/W/W/W |
| M1 | 300 | 299 | 348 | 323 | 818 | 1,074 | 305 / 301 | 299 / 301 | 320 / 316 | W/W/W/W/W/T/W | W/W/W/W/T/T/W |
| S2 | 2,294 | 2,303 | 2,641 | 2,499 | 3,802 | 27,152 | 2,390 / 2,391 | 2,324 / 2,351 | 2,504 / 2,504 | W/W/W/W/T/T/W | W/W/W/W/W/T/W |

#### 1 MiB: undelivered, retransmissions per run, rate tracking (within +-30 % / >1.3x / <0.7x), start-up settle

| workload | undeliv. AUTO / fmtu / 448 | retx AUTO / fmtu / 448 / fixed / AUTO@519fd93f / fmtu@519fd93f / AUTO@bdec801c / fmtu@bdec801c / AUTO@86e92d39 / fmtu@86e92d39 | AUTO tracking | fmtu tracking | 448 tracking | settle AUTO / fmtu / 448 |
|---|---|---|---|---|---|---|
| RS | 0/102 / 0/102 / 5/408 | 470 / 411 / 3,314 / 13,507 / 726 / 885 / 1,012 / 782 / 539 / 469 | 86 % / 0 % / 14 % | 92 % / 0 % / 8 % | 62 % / 12 % / 26 % | 0.2 s / 0.0 s / 0.2 s |
| N1 | 0/135 / 0/135 / 0/135 | 338 / 159 / 433 / 453 / 321 / 173 / 335 / 444 / 331 / 176 | 56 % / 5 % / 40 % | 42 % / 33 % / 25 % | 27 % / 15 % / 59 % | 0.3 s / 0.1 s / 4.1 s |
| N2 | 0/135 / 0/135 / 0/135 | 1,896 / 1,826 / 1,773 / 2,033 / 1,906 / 1,897 / 1,826 / 1,708 / 2,408 / 2,216 | 62 % / 5 % / 33 % | 62 % / 7 % / 31 % | 9 % / 24 % / 68 % | 4.0 s / 0.1 s / 4.1 s |
| N3 | 0/135 / 0/135 / 1/135 | 129 / 28 / 357 / 138 / 115 / 29 / 159 / 39 / 185 / 36 | 77 % / 0 % / 23 % | 100 % / 0 % / 0 % | 29 % / 2 % / 68 % | 0.3 s / 4.0 s / 8.0 s |
| N4 | 0/135 / 0/135 / 0/135 | 1,504 / 1,549 / 2,578 / 2,783 / 1,483 / 2,160 / 1,541 / 1,562 / 1,624 / 1,640 | 70 % / 7 % / 24 % | 72 % / 2 % / 26 % | 42 % / 15 % / 43 % | 0.2 s / 0.1 s / 0.5 s |
| P7 | 0/135 / 0/135 / 2/135 | 1,427 / 1,461 / 4,465 / 6,135 / 1,873 / 2,077 / 2,071 / 1,783 / 1,636 / 1,469 | 82 % / 5 % / 13 % | 75 % / 11 % / 14 % | 52 % / 16 % / 32 % | 0.2 s / 0.0 s / 0.2 s |
| S1 | 0/45 / 0/45 / 0/45 | 322 / 135 / 432 / 124 / 339 / 311 / 359 / 136 / 430 / 114 | 92 % / 7 % / 1 % | 99 % / 0 % / 1 % | 90 % / 7 % / 2 % | 0.2 s / 0.1 s / 1.9 s |
| M2 | 0/45 / 0/45 / 0/45 | 360 / 337 / 988 / 282 / 344 / 282 / 444 / 365 / 333 / 339 | 38 % / 0 % / 62 % | 64 % / 0 % / 36 % | 32 % / 5 % / 63 % | 4.2 s / 0.1 s / 12.1 s |
| P3 | 0/135 / 0/135 / 0/135 | 546 / 401 / 940 / 16,819 / 353 / 320 / 1,018 / 625 / 348 / 445 | 89 % / 0 % / 11 % | 93 % / 0 % / 7 % | 77 % / 5 % / 18 % | 0.2 s / 0.0 s / 0.2 s |
| P4 | 0/135 / 0/135 / 2/135 | 492 / 358 / 1,280 / 9,447 / 958 / 340 / 499 / 424 / 363 / 529 | 83 % / 5 % / 11 % | 86 % / 0 % / 14 % | 72 % / 7 % / 21 % | 0.3 s / 0.1 s / 0.4 s |
| P5a | 0/135 / 0/135 / 0/135 | 5,035 / 4,761 / 4,446 / 11,518 / 3,725 / 4,195 / 4,742 / 5,662 / 4,411 / 3,869 | 67 % / 6 % / 27 % | 77 % / 8 % / 14 % | 49 % / 8 % / 43 % | 0.2 s / 0.0 s / 0.3 s |
| P5b | 0/135 / 0/135 / 0/135 | 1,825 / 1,710 / 1,916 / 11,137 / 1,762 / 1,678 / 1,668 / 1,696 / 1,608 / 1,679 | 75 % / 2 % / 23 % | 86 % / 6 % / 8 % | 67 % / 6 % / 27 % | 4.0 s / 0.0 s / 0.2 s |
| P6 | 0/114 / 0/114 / 0/114 | 605 / 551 / 2,597 / 2,236 / 614 / 1,173 / 957 / 764 / 781 / 1,105 | 84 % / 4 % / 13 % | 79 % / 5 % / 16 % | 57 % / 15 % / 28 % | 0.2 s / 0.0 s / 0.2 s |
| M1 | 0/45 / 0/45 / 0/45 | 165 / 106 / 1,016 / 124 / 158 / 116 / 158 / 124 / 161 / 253 | 72 % / 0 % / 28 % | 96 % / 0 % / 4 % | 47 % / 12 % / 41 % | 0.2 s / 0.0 s / 0.2 s |
| S2 | 0/45 / 0/45 / 0/45 | 916 / 678 / 2,160 / 567 / 1,150 / 2,176 / 1,050 / 673 / 1,289 / 781 | 75 % / 8 % / 17 % | 95 % / 1 % / 5 % | 52 % / 24 % / 25 % | 4.2 s / 0.1 s / 1.6 s |

## Totals (WIN / TIE / LOSE over the 15 workloads, strict per-run p50)

| payload | arm | vs CycloneDDS | vs Fast DDS | vs fixed 95 % | vs ADAPTIVE 448b685f | vs the same arm at 519fd93f | vs the same arm at bdec801c | vs the same arm at 86e92d39 |
|---|---|---|---|---|---|---|---|---|
| 128 KiB | AUTO | 11/4/0 | 14/1/0 | 8/6/1 | 9/6/0 | 5/10/0 | 1/13/1 | 10/5/0 |
| 128 KiB | fmtu | 11/4/0 | 12/3/0 | 7/8/0 | 9/6/0 | 4/11/0 | 1/14/0 | 8/7/0 |
| 1 MiB | AUTO | 13/1/1 | 15/0/0 | 8/5/2 | 15/0/0 | 8/7/0 | 1/12/2 | 11/4/0 |
| 1 MiB | fmtu | 13/2/0 | 15/0/0 | 9/6/0 | 14/1/0 | 8/7/0 | 5/10/0 | 11/4/0 |

## Tails (p50 / p99 / max, ms) vs bdec801c and both DDS stacks
| cell | arm | cand runs: p50 / p99 / max ms | bdec801c runs: p50 / p99 / max | tail flag |
|---|---|---|---|---|
| RS 1 MiB | AUTO | 3: 306 / 3,701 / 6,467 | 3: 309 / 9,179 / 10,480 | - |
| RS 1 MiB | fmtu | 3: 300 / 3,798 / 5,590 | 3: 307 / 6,743 / 7,162 | - |
| RS 128 KiB | AUTO | 3: 51 / 294 / 338 | 3: 51 / 284 / 351 | - |
| RS 128 KiB | fmtu | 3: 51 / 287 / 331 | 3: 49 / 287 / 306 | - |
| N1 1 MiB | AUTO | 3: 157 / 452 / 639 | 3: 147 / 464 / 468 | **max 639 vs 468** |
| N1 1 MiB | fmtu | 3: 151 / 451 / 579 | 3: 146 / 652 / 838 | - |
| N1 128 KiB | AUTO | 3: 35 / 122 / 138 | 3: 36 / 115 / 115 | - |
| N1 128 KiB | fmtu | 3: 37 / 76 / 76 | 3: 35 / 297 / 316 | - |
| N2 1 MiB | AUTO | 3: 67 / 1,732 / 2,029 | 3: 58 / 1,687 / 1,703 | - |
| N2 1 MiB | fmtu | 3: 61 / 1,732 / 2,041 | 3: 62 / 1,704 / 2,160 | - |
| N2 128 KiB | AUTO | 3: 14 / 221 / 221 | 3: 14 / 220 / 221 | - |
| N2 128 KiB | fmtu | 3: 14 / 221 / 221 | 3: 14 / 221 / 222 | - |
| N3 1 MiB | AUTO | 3: 108 / 434 / 987 | 3: 107 / 294 / 557 | **p99 434 vs 294; max 987 vs 557** |
| N3 1 MiB | fmtu | 3: 104 / 183 / 244 | 3: 105 / 158 / 330 | - |
| N3 128 KiB | AUTO | 3: 26 / 115 / 116 | 3: 25 / 115 / 119 | - |
| N3 128 KiB | fmtu | 3: 27 / 75 / 76 | 3: 25 / 54 / 68 | - |
| N4 1 MiB | AUTO | 3: 691 / 1,245 / 1,254 | 3: 687 / 1,152 / 1,248 | - |
| N4 1 MiB | fmtu | 3: 695 / 1,377 / 1,792 | 3: 766 / 1,369 / 1,932 | - |
| N4 128 KiB | AUTO | 3: 101 / 484 / 769 | 3: 100 / 488 / 617 | - |
| N4 128 KiB | fmtu | 3: 107 / 312 / 715 | 3: 97 / 335 / 374 | **max 715 vs 374** |
| P7 1 MiB | AUTO | 3: 522 / 1,624 / 1,787 | 3: 565 / 1,855 / 2,250 | - |
| P7 1 MiB | fmtu | 3: 520 / 1,779 / 2,722 | 3: 523 / 1,519 / 1,533 | **max 2,722 vs 1,533** |
| P7 128 KiB | AUTO | 3: 73 / 195 / 356 | 3: 74 / 191 / 362 | - |
| P7 128 KiB | fmtu | 3: 70 / 189 / 280 | 3: 74 / 188 / 188 | - |
| S1 1 MiB | AUTO | 3: 2,249 / 7,120 / 7,120 | 3: 2,251 / 5,706 / 5,706 | **p99 7,120 vs 5,706; ** |
| S1 1 MiB | fmtu | 3: 2,249 / 2,567 / 2,567 | 3: 2,261 / 2,648 / 2,648 | - |
| S1 128 KiB | AUTO | 3: 281 / 620 / 620 | 3: 281 / 724 / 724 | - |
| S1 128 KiB | fmtu | 3: 282 / 342 / 342 | 3: 281 / 435 / 435 | - |
| M2 1 MiB | AUTO | 3: 370 / 1,543 / 1,543 | 3: 361 / 1,136 / 1,136 | **p99 1,543 vs 1,136; max 1,543 vs 1,136** |
| M2 1 MiB | fmtu | 3: 356 / 1,064 / 1,064 | 3: 360 / 1,284 / 1,284 | - |
| M2 128 KiB | AUTO | 3: 87 / 675 / 675 | 3: 90 / 344 / 344 | **p99 675 vs 344; max 675 vs 344** |
| M2 128 KiB | fmtu | 3: 88 / 330 / 330 | 3: 81 / 154 / 154 | **p99 330 vs 154; max 330 vs 154** |
| P3 1 MiB | AUTO | 3: 626 / 2,253 / 2,256 | 3: 630 / 2,496 / 2,881 | - |
| P3 1 MiB | fmtu | 3: 626 / 2,266 / 2,272 | 3: 626 / 2,251 / 2,294 | - |
| P3 128 KiB | AUTO | 3: 84 / 329 / 342 | 3: 84 / 281 / 291 | - |
| P3 128 KiB | fmtu | 3: 79 / 293 / 352 | 3: 84 / 290 / 336 | - |
| P4 1 MiB | AUTO | 3: 454 / 2,604 / 3,878 | 3: 468 / 2,254 / 3,207 | - |
| P4 1 MiB | fmtu | 3: 455 / 2,250 / 2,277 | 3: 468 / 2,255 / 2,261 | - |
| P4 128 KiB | AUTO | 3: 63 / 281 / 281 | 3: 66 / 280 / 280 | - |
| P4 128 KiB | fmtu | 3: 65 / 293 / 293 | 3: 63 / 304 / 434 | - |
| P5a 1 MiB | AUTO | 3: 884 / 1,702 / 1,771 | 3: 883 / 1,627 / 2,086 | - |
| P5a 1 MiB | fmtu | 3: 883 / 1,458 / 1,802 | 3: 883 / 1,660 / 2,278 | - |
| P5a 128 KiB | AUTO | 3: 54 / 124 / 159 | 3: 52 / 174 / 237 | - |
| P5a 128 KiB | fmtu | 3: 52 / 124 / 124 | 3: 52 / 163 / 280 | - |
| P5b 1 MiB | AUTO | 3: 808 / 1,019 / 1,025 | 3: 768 / 1,178 / 1,188 | - |
| P5b 1 MiB | fmtu | 3: 878 / 1,478 / 1,807 | 3: 883 / 1,564 / 2,253 | - |
| P5b 128 KiB | AUTO | 3: 71 / 124 / 124 | 3: 53 / 176 / 235 | - |
| P5b 128 KiB | fmtu | 3: 65 / 282 / 286 | 3: 59 / 186 / 282 | **p99 282 vs 186; ** |
| P6 1 MiB | AUTO | 3: 299 / 3,212 / 6,543 | 3: 299 / 3,439 / 4,495 | **max 6,543 vs 4,495** |
| P6 1 MiB | fmtu | 3: 299 / 5,372 / 5,460 | 3: 300 / 3,614 / 4,636 | **p99 5,372 vs 3,614; ** |
| P6 128 KiB | AUTO | 3: 42 / 279 / 279 | 3: 42 / 280 / 283 | - |
| P6 128 KiB | fmtu | 3: 42 / 286 / 289 | 3: 42 / 279 / 279 | - |
| M1 1 MiB | AUTO | 3: 300 / 568 / 568 | 3: 299 / 369 / 369 | **p99 568 vs 369; max 568 vs 369** |
| M1 1 MiB | fmtu | 3: 299 / 339 / 339 | 3: 301 / 743 / 743 | - |
| M1 128 KiB | AUTO | 3: 42 / 105 / 105 | 3: 42 / 110 / 110 | - |
| M1 128 KiB | fmtu | 3: 42 / 84 / 84 | 3: 42 / 289 / 289 | - |
| S2 1 MiB | AUTO | 3: 2,294 / 5,704 / 5,704 | 3: 2,324 / 5,129 / 5,129 | - |
| S2 1 MiB | fmtu | 3: 2,303 / 3,120 / 3,120 | 3: 2,351 / 3,935 / 3,935 | - |
| S2 128 KiB | AUTO | 3: 320 / 1,077 / 1,077 | 3: 300 / 676 / 676 | **p99 1,077 vs 676; max 1,077 vs 676** |
| S2 128 KiB | fmtu | 3: 328 / 735 / 735 | 3: 341 / 1,364 / 1,364 | - |

| cell | cand AUTO | cand fmtu | CycloneDDS | Fast DDS | p99 / max vs both DDS |
|---|---|---|---|---|---|
| RS 1 MiB | 306 / 3,701 / 6,467 | 300 / 3,798 / 5,590 | 821 / 3,491 / 3,491 | 1,934 / 35,420 / 35,420 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| RS 128 KiB | 51 / 294 / 338 | 51 / 287 / 331 | 62 / 419 / 419 | 92 / 621 / 621 | TickLE p99 and max below both |
| N1 1 MiB | 157 / 452 / 639 | 151 / 451 / 579 | 239 / 586 / 632 | 426 / 1,935 / 2,064 | TickLE p99 or max above a DDS stack: AUTO |
| N1 128 KiB | 35 / 122 / 138 | 37 / 76 / 76 | 32 / 136 / 136 | 39 / 93 / 102 | TickLE p99 or max above a DDS stack: AUTO |
| N2 1 MiB | 67 / 1,732 / 2,029 | 61 / 1,732 / 2,041 | 160 / 1,487 / 1,646 | 141 / 2,810 / 2,812 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| N2 128 KiB | 14 / 221 / 221 | 14 / 221 / 221 | 14 / 223 / 224 | 15 / 250 / 323 | TickLE p99 and max below both |
| N3 1 MiB | 108 / 434 / 987 | 104 / 183 / 244 | 214 / 345 / 396 | 347 / 405 / 407 | TickLE p99 or max above a DDS stack: AUTO |
| N3 128 KiB | 26 / 115 / 116 | 27 / 75 / 76 | 26 / 74 / 171 | 28 / 82 / 84 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| N4 1 MiB | 691 / 1,245 / 1,254 | 695 / 1,377 / 1,792 | 864 / 1,629 / 1,733 | 3,569 / 8,283 / 8,378 | TickLE p99 or max above a DDS stack: fmtu |
| N4 128 KiB | 101 / 484 / 769 | 107 / 312 / 715 | 127 / 751 / 849 | 122 / 279 / 346 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| P7 1 MiB | 522 / 1,624 / 1,787 | 520 / 1,779 / 2,722 | 819 / 1,861 / 2,591 | 2,163 / 5,562 / 5,706 | TickLE p99 or max above a DDS stack: fmtu |
| P7 128 KiB | 73 / 195 / 356 | 70 / 189 / 280 | 84 / 223 / 232 | 131 / 413 / 418 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| S1 1 MiB | 2,249 / 7,120 / 7,120 | 2,249 / 2,567 / 2,567 | 2,513 / 2,732 / 2,732 | 31,579 / 34,383 / 34,383 | TickLE p99 or max above a DDS stack: AUTO |
| S1 128 KiB | 281 / 620 / 620 | 282 / 342 / 342 | 307 / 652 / 652 | 3,603 / 3,862 / 3,862 | TickLE p99 and max below both |
| M2 1 MiB | 370 / 1,543 / 1,543 | 356 / 1,064 / 1,064 | 867 / 1,463 / 1,463 | 1,224 / 4,087 / 4,087 | TickLE p99 or max above a DDS stack: AUTO |
| M2 128 KiB | 87 / 675 / 675 | 88 / 330 / 330 | 99 / 362 / 362 | 105 / 335 / 335 | TickLE p99 or max above a DDS stack: AUTO |
| P3 1 MiB | 626 / 2,253 / 2,256 | 626 / 2,266 / 2,272 | 876 / 3,487 / 3,631 | 2,244 / 29,331 / 30,115 | TickLE p99 and max below both |
| P3 128 KiB | 84 / 329 / 342 | 79 / 293 / 352 | 101 / 349 / 357 | 161 / 623 / 1,192 | TickLE p99 and max below both |
| P4 1 MiB | 454 / 2,604 / 3,878 | 455 / 2,250 / 2,277 | 819 / 2,383 / 2,507 | 3,044 / 17,923 / 18,927 | TickLE p99 or max above a DDS stack: AUTO |
| P4 128 KiB | 63 / 281 / 281 | 65 / 293 / 293 | 83 / 393 / 399 | 131 / 618 / 621 | TickLE p99 and max below both |
| P5a 1 MiB | 884 / 1,702 / 1,771 | 883 / 1,458 / 1,802 | 842 / 1,151 / 1,196 | 1,325 / 8,326 / 8,550 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| P5a 128 KiB | 54 / 124 / 159 | 52 / 124 / 124 | 113 / 166 / 224 | 92 / 253 / 253 | TickLE p99 and max below both |
| P5b 1 MiB | 808 / 1,019 / 1,025 | 878 / 1,478 / 1,807 | 918 / 1,108 / 1,158 | 3,927 / 9,025 / 9,176 | TickLE p99 or max above a DDS stack: fmtu |
| P5b 128 KiB | 71 / 124 / 124 | 65 / 282 / 286 | 113 / 235 / 240 | 92 / 253 / 253 | TickLE p99 or max above a DDS stack: fmtu |
| P6 1 MiB | 299 / 3,212 / 6,543 | 299 / 5,372 / 5,460 | 818 / 2,207 / 2,236 | 1,083 / 6,042 / 6,054 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| P6 128 KiB | 42 / 279 / 279 | 42 / 286 / 289 | 55 / 276 / 277 | 90 / 619 / 621 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| M1 1 MiB | 300 / 568 / 568 | 299 / 339 / 339 | 818 / 918 / 918 | 1,074 / 1,102 / 1,102 | TickLE p99 and max below both |
| M1 128 KiB | 42 / 105 / 105 | 42 / 84 / 84 | 55 / 216 / 216 | 91 / 93 / 93 | TickLE p99 or max above a DDS stack: AUTO |
| S2 1 MiB | 2,294 / 5,704 / 5,704 | 2,303 / 3,120 / 3,120 | 3,802 / 4,611 / 4,611 | 27,152 / 31,196 / 31,196 | TickLE p99 or max above a DDS stack: AUTO |
| S2 128 KiB | 320 / 1,077 / 1,077 | 328 / 735 / 735 | 412 / 642 / 642 | 2,287 / 3,093 / 3,093 | TickLE p99 or max above a DDS stack: AUTO, fmtu |

TAIL FLAGS: N1 rl1m AUTO: max 639 vs 468; N3 rl1m AUTO: p99 434 vs 294; max 987 vs 557; N4 rl128k fmtu: max 715 vs 374; P7 rl1m fmtu: max 2,722 vs 1,533; S1 rl1m AUTO: p99 7,120 vs 5,706; ; M2 rl1m AUTO: p99 1,543 vs 1,136; max 1,543 vs 1,136; M2 rl128k AUTO: p99 675 vs 344; max 675 vs 344; M2 rl128k fmtu: p99 330 vs 154; max 330 vs 154; P5b rl128k fmtu: p99 282 vs 186; ; P6 rl1m AUTO: max 6,543 vs 4,495; P6 rl1m fmtu: p99 5,372 vs 3,614; ; M1 rl1m AUTO: p99 568 vs 369; max 568 vs 369; S2 rl128k AUTO: p99 1,077 vs 676; max 1,077 vs 676
