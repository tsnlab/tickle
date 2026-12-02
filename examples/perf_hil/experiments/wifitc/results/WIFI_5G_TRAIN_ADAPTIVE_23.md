# ADAPTIVE 2.3.0 candidate (ab/algo-2.3 bdec801c): full benchmark with tap counts (2026-12-02)

## What was run
- **Rig:** emulation with `tc netem` on two Raspberry Pi 5s, not real Wi-Fi or 5G. The real `eth0`/`wlan0` were not touched, and the session ended clean.
- **Library:** `ab/algo-2.3` bdec801c. This is 519fd93f (2.2.0) plus four changes:
  - the 2.3.0 burst budget, loss-aware share and re-train (DESIGN 29);
  - the train-stop fix (813a6058);
  - the carry-over of a train's estimate after a missed train (52d75e0f);
  - the share cap (edd5feec) and lost trains no longer counted toward the stop (bdec801c).

  ADAPTIVE is opt-in and default OFF. The Pis ran the bdec801c build from smoke 3.
- **Gate before the run:**
  - The 10-cell smoke passed every rule except P4 128 KiB.
  - P4 128 KiB was then run 3 times per arm. On the 3-run median it passed: AUTO 67 ms against a limit of 67.3, fmtu 65 against 65.3.
- **Full run:** 360 runs from 00:42 to 16:59, all finished. That is 15 workloads x 2 payloads x 3 runs x 4 arms: AUTO (`tickle-ad`), fmtu (`tickle-ad-fmtu`), CycloneDDS and Fast DDS. Both DDS arms were re-measured in the same session.
- **Baselines reused as in the 11-30 scoring:** fixed 95 % and ADAPTIVE 448b685f. For 448b685f on S1/S2 128 KiB the data is 7c6e4fe3, marked ‡.
- **Comparison columns:** 519fd93f (2.2.0, round 2) and 86e92d39 (round 1).
- **Scoring:**
  - Same scorer: strict per-run p50 (WIN = every run of the arm below every run of the rival, LOSE = the reverse, TIE otherwise).
  - "Undelivered" leaves out samples published before the reader matched. Those are excluded only with evidence and shown in their own column (`wtc_prematch.py`, coordinator rule of 2026-12-01). **None was excluded in this run.**
- **Tap counts:** `tc -s qdisc` on both taps before and after every run. Forward = publisher to subscriber. Offered = sent + dropped. Bytes include the tap's 14-byte Ethernet header for every arm.
- **Raw data:** `~/rig_results_safe/wtc_train10_20261202`. Full tables: `score.md` (per arm and cell), `tap_runs.md` (per run) and `tap_cells.md`. The same files are in `results/train23_full/` here.

## Summary
1. **Delivery:** no TickLE sample was lost in any of the 180 TickLE runs. CycloneDDS lost none either. Fast DDS lost 21/45 on S1 1 MiB, 20/45 on S2 1 MiB, 17/135 on P3 1 MiB and 3/135 each on P5a and P5b 1 MiB.

2. **TickLE puts fewer bytes on the wire than both DDS stacks in all 30 cells.**
   - TickLE forward bytes per delivered payload byte: 1.039-1.222.
   - CycloneDDS: 1.057-7.974. Fast DDS: 1.73-483.
   - At 1 MiB, TickLE sends 1.8-4.6x fewer bytes than CycloneDDS on the shaped and varying links, e.g. S1 1.07-1.09 against 4.88, P3 1.07-1.08 against 2.22.
   - The closest cells are N2 128 KiB (1.050 against 1.057) and N3 128 KiB (1.050 against 1.063).

3. **Against 2.2.0 (519fd93f): no regression at 1 MiB, one strict loss at 128 KiB.**

   | | 1 MiB | 128 KiB |
   |---|---|---|
   | AUTO | 6/9/0 | 6/9/0 |
   | fmtu | 3/12/0 | 5/9/1 |

   - The one loss is M1 128 KiB fmtu: pooled 42 against 42 ms, a strict per-run loss of under 1 ms.
   - Gains:
     - N2 1 MiB: 58-62 against 66-73 ms.
     - N4 1 MiB AUTO: 687 against 741 ms.
     - P5a 128 KiB: 52 against 83-94 ms.
     - P5b 1 MiB AUTO: 768 against 884 ms.
     - S2 1 MiB: 2,324-2,351 against 2,390 ms.

4. **Against 448b685f: no loss anywhere.**

   | | 1 MiB | 128 KiB |
   |---|---|---|
   | AUTO | 12/3/0 | 8/7/0 |
   | fmtu | 10/5/0 | 7/8/0 |

   - **S1 1 MiB is now a WIN for AUTO** (2,251 against 2,258 ms) and a TIE for fmtu (2,261).

5. **Against the DDS stacks:**

   | | vs CycloneDDS, 1 MiB | vs CycloneDDS, 128 KiB | vs Fast DDS, 1 MiB | vs Fast DDS, 128 KiB |
   |---|---|---|---|---|
   | AUTO | 13/1/1 | 11/4/0 | 15/0/0 | 13/2/0 |
   | fmtu | 12/2/1 | 9/6/0 | 15/0/0 | 14/1/0 |

   - **The 128 KiB losses to CycloneDDS on N2 and P7 are gone:** N2 is now a TIE at 14 against 14 ms; P7 is a WIN at 74 against 84 ms.
   - **The one remaining loss is P5a 1 MiB against CycloneDDS on both arms:** 883 against 842 ms (+5 %). CycloneDDS was re-measured fresh here; the older baseline had 873 ms.

6. **Against fixed 95 %** (an arm that knows the schedule's mean in advance):

   | | 1 MiB | 128 KiB |
   |---|---|---|
   | AUTO | 7/5/3 | 8/6/1 |
   | fmtu | 7/5/3 | 7/8/0 |

   - **1 MiB losses:** N4, P7 and P5a on AUTO. On fmtu: N4, P5a and P5b.

7. **Retransmissions to watch (1 MiB, per run, against 519fd93f):**

   | cell | arm | bdec801c | 519fd93f |
   |---|---|---|---|
   | P3 | AUTO | **1,018** | 353 (2.9x) |
   | P5a | fmtu | 5,662 | 4,195 |
   | RS | AUTO | 1,012 | 726 |
   | P6 | AUTO | 957 | 614 |
   | P4 | AUTO | 499 | 958 |
   | S2 | fmtu | 673 | 2,176 |
   | N2 | AUTO / fmtu | 1,826 / 1,708 | 1,906 / 1,897 |

   - P4 AUTO and S2 fmtu fell. N2 is now at or below 448b685f (1,773).
   - Even where repairs rose, TickLE's forward bytes stay below both DDS stacks (item 2).

8. **Landing rule (no drop anywhere, and a win against DDS on all metrics): not met outright.**
   - There is no delivery drop.
   - What remains:
     - P5a 1 MiB against CycloneDDS (+5 %, both arms);
     - the strict loss on M1 128 KiB fmtu against 519fd93f (under 1 ms);
     - the repair increases in item 7.
   - These are trade-offs for the user to decide.

## Tables

Verdict columns: C = CycloneDDS (fresh), F = Fast DDS (fresh), X = fixed 95 %, 448 = ADAPTIVE 448b685f, then the same arm at 519fd93f and at 86e92d39; W/T/L. ‡ = the 7c6e4fe3 baseline.

#### 128 KiB: p50 ms (pooled) and verdicts

| workload | AUTO | fmtu | 448b685f | fixed 95 % | CycloneDDS | Fast DDS | AUTO / fmtu at 519fd93f | AUTO / fmtu at 86e92d39 | AUTO vs C/F/X/448/519fd93f/86e92d39 | fmtu vs C/F/X/448/519fd93f/86e92d39 |
|---|---|---|---|---|---|---|---|---|---|---|
| RS | 51 | 48 | 84 | 60 | 62 | 92 | 53 / 52 | 53 / 54 | W/W/W/T/T/T | W/W/W/W/W/W |
| N1 | 36 | 35 | 37 | 35 | 32 | 39 | 42 / 41 | 39 / 40 | T/T/T/T/T/T | T/T/T/T/T/W |
| N2 | 14 | 14 | 55 | 15 | 14 | 15 | 15 / 14 | 16 / 19 | T/W/W/W/W/W | T/W/W/W/T/W |
| N3 | 25 | 25 | 73 | 24 | 26 | 28 | 26 / 27 | 29 / 26 | T/W/T/W/T/W | T/W/T/W/W/T |
| N4 | 100 | 97 | 147 | 109 | 127 | 122 | 125 / 121 | 118 / 122 | W/W/T/W/W/T | W/W/W/W/W/W |
| P7 | 74 | 74 | 85 | 71 | 84 | 131 | 78 / 84 | 83 / 77 | W/W/T/W/W/W | W/W/T/W/W/W |
| S1 | 281 | 281 | 281 ‡ | 292 | 307 | 3,603 | 281 / 281 | 291 / 287 | W/W/W/T/W/W | W/W/W/T/T/T |
| M2 | 90 | 81 | 92 | 76 | 99 | 105 | 82 / 82 | 84 / 98 | T/W/L/T/T/T | T/W/T/T/T/W |
| P3 | 84 | 84 | 95 | 89 | 101 | 161 | 89 / 84 | 85 / 81 | W/W/W/W/T/W | T/W/T/T/T/T |
| P4 | 66 | 63 | 76 | 70 | 83 | 131 | 66 / 64 | 69 / 68 | W/W/W/T/T/T | W/W/W/T/T/W |
| P5a | 52 | 52 | 105 | 71 | 113 | 92 | 94 / 83 | 88 / 87 | W/W/W/W/W/W | T/W/T/W/T/W |
| P5b | 53 | 59 | 104 | 72 | 113 | 92 | 93 / 84 | 87 / 87 | W/T/T/W/T/T | W/W/T/W/W/W |
| P6 | 42 | 42 | 44 | 45 | 55 | 90 | 42 / 42 | 44 / 43 | W/W/W/T/T/T | W/W/W/T/T/W |
| M1 | 42 | 42 | 46 | 44 | 55 | 91 | 42 / 42 | 43 / 43 | W/W/W/T/T/W | W/W/W/T/L/W |
| S2 | 300 | 341 | 350 ‡ | 321 | 412 | 2,287 | 321 / 310 | 328 / 338 | W/W/T/W/W/W | W/W/T/T/T/T |

#### 128 KiB: undelivered, retransmissions per run, rate tracking (within +-30 % / >1.3x / <0.7x), start-up settle

| workload | undeliv. AUTO / fmtu / 448 | retx AUTO / fmtu / 448 / fixed / AUTO@519fd93f / fmtu@519fd93f / AUTO@86e92d39 / fmtu@86e92d39 | AUTO tracking | fmtu tracking | 448 tracking | settle AUTO / fmtu / 448 |
|---|---|---|---|---|---|---|
| RS | 0/102 / 0/102 / 0/170 | 37 / 41 / 46 / 43 / 43 / 37 / 41 / 38 | 57 % / 5 % / 38 % | 82 % / 5 % / 14 % | 55 % / 23 % / 21 % | 4.0 s / 0.0 s / 4.0 s |
| N1 | 0/135 / 0/135 / 0/135 | 21 / 22 / 40 / 37 / 27 / 21 / 30 / 19 | 37 % / 13 % / 50 % | 53 % / 21 % / 26 % | 27 % / 14 % / 59 % | 8.0 s / 8.0 s / 32.0 s |
| N2 | 0/135 / 0/135 / 0/135 | 4 / 2 / 47 / 55 / 45 / 6 / 95 / 98 | 48 % / 1 % / 51 % | 84 % / 15 % / 1 % | 0 % / 16 % / 84 % | 8.0 s / 4.0 s / never |
| N3 | 0/135 / 0/135 / 0/135 | 3 / 4 / 50 / 55 / 10 / 4 / 55 / 3 | 75 % / 0 % / 25 % | 99 % / 0 % / 1 % | 0 % / 0 % / 100 % | 12.0 s / 16.0 s / never |
| N4 | 0/135 / 0/135 / 0/135 | 189 / 161 / 180 / 151 / 200 / 126 / 177 / 165 | 50 % / 16 % / 34 % | 55 % / 22 % / 24 % | 33 % / 10 % / 57 % | 4.0 s / 8.0 s / 16.0 s |
| P7 | 0/135 / 0/135 / 0/135 | 44 / 47 / 52 / 48 / 58 / 46 / 51 / 50 | 45 % / 13 % / 42 % | 63 % / 8 % / 29 % | 50 % / 27 % / 23 % | 4.0 s / 0.0 s / 8.0 s |
| S1 | 0/45 / 0/45 / 0/75 | 40 / 35 / 42 / 15 / 23 / 17 / 30 / 15 | 65 % / 16 % / 20 % | 94 % / 6 % / 0 % | 80 % / 13 % / 7 % | 4.1 s / 0.1 s / 16.1 s |
| M2 | 0/45 / 0/45 / 0/45 | 53 / 41 / 42 / 44 / 43 / 50 / 35 / 58 | 19 % / 0 % / 81 % | 48 % / 0 % / 52 % | 2 % / 0 % / 98 % | 8.1 s / 4.0 s / never |
| P3 | 0/135 / 0/135 / 0/135 | 40 / 49 / 49 / 47 / 48 / 36 / 47 / 38 | 81 % / 0 % / 19 % | 88 % / 0 % / 12 % | 76 % / 9 % / 15 % | 4.0 s / 0.0 s / 4.0 s |
| P4 | 0/135 / 0/135 / 0/135 | 45 / 50 / 58 / 51 / 42 / 48 / 50 / 41 | 71 % / 5 % / 25 % | 63 % / 2 % / 36 % | 72 % / 9 % / 19 % | 4.1 s / 0.1 s / 8.2 s |
| P5a | 0/135 / 0/135 / 0/135 | 47 / 47 / 59 / 50 / 56 / 43 / 49 / 46 | 48 % / 13 % / 40 % | 52 % / 24 % / 24 % | 31 % / 44 % / 25 % | 4.0 s / 0.0 s / 4.0 s |
| P5b | 0/135 / 0/135 / 0/135 | 42 / 52 / 53 / 50 / 54 / 46 / 55 / 43 | 74 % / 17 % / 9 % | 69 % / 13 % / 18 % | 58 % / 24 % / 18 % | 4.2 s / 0.0 s / 4.0 s |
| P6 | 0/114 / 0/114 / 0/114 | 44 / 33 / 46 / 46 / 49 / 28 / 41 / 40 | 69 % / 1 % / 31 % | 87 % / 0 % / 12 % | 65 % / 13 % / 22 % | 4.0 s / 0.0 s / 4.0 s |
| M1 | 0/45 / 0/45 / 0/45 | 17 / 15 / 17 / 18 / 17 / 13 / 18 / 13 | 77 % / 0 % / 23 % | 79 % / 0 % / 21 % | 64 % / 21 % / 15 % | 4.0 s / 4.0 s / 4.0 s |
| S2 | 0/45 / 0/45 / 0/75 | 107 / 135 / 107 / 80 / 91 / 75 / 105 / 76 | 70 % / 22 % / 9 % | 62 % / 8 % / 30 % | 49 % / 13 % / 38 % | 4.3 s / 4.0 s / 8.4 s |

#### 1 MiB: p50 ms (pooled) and verdicts

| workload | AUTO | fmtu | 448b685f | fixed 95 % | CycloneDDS | Fast DDS | AUTO / fmtu at 519fd93f | AUTO / fmtu at 86e92d39 | AUTO vs C/F/X/448/519fd93f/86e92d39 | fmtu vs C/F/X/448/519fd93f/86e92d39 |
|---|---|---|---|---|---|---|---|---|---|---|
| RS | 308 | 306 | 388 | 450 | 821 | 1,934 | 314 / 323 | 341 / 323 | W/W/W/W/T/W | W/W/W/W/W/W |
| N1 | 147 | 146 | 243 | 149 | 239 | 426 | 161 / 160 | 186 / 177 | W/W/T/W/T/W | W/W/T/W/T/T |
| N2 | 58 | 62 | 221 | 67 | 160 | 141 | 73 / 66 | 66 / 64 | W/W/W/W/W/W | W/W/T/W/T/T |
| N3 | 107 | 105 | 193 | 114 | 214 | 347 | 112 / 104 | 117 / 112 | W/W/W/W/T/W | W/W/W/W/T/W |
| N4 | 687 | 766 | 891 | 656 | 864 | 3,569 | 741 / 822 | 764 / 749 | W/W/L/W/W/T | T/W/L/T/T/T |
| P7 | 565 | 523 | 557 | 522 | 819 | 2,163 | 562 / 568 | 579 / 590 | W/W/L/T/T/T | W/W/T/W/W/W |
| S1 | 2,251 | 2,261 | 2,258 | 2,374 | 2,513 | 31,091 | 2,281 / 2,284 | 2,401 / 2,404 | W/W/W/W/W/W | W/W/W/T/W/W |
| M2 | 361 | 360 | 506 | 371 | 867 | 1,224 | 371 / 353 | 373 / 381 | W/W/T/W/T/T | W/W/T/W/T/T |
| P3 | 630 | 626 | 634 | 633 | 876 | 2,218 | 628 / 629 | 631 / 632 | W/W/T/T/T/T | W/W/T/T/T/T |
| P4 | 468 | 468 | 521 | 513 | 819 | 3,044 | 476 / 468 | 494 / 495 | W/W/T/T/T/T | W/W/W/T/T/W |
| P5a | 883 | 883 | 890 | 833 | 842 | 1,325 | 886 / 884 | 904 / 932 | L/W/L/W/T/W | L/W/L/W/T/T |
| P5b | 768 | 883 | 884 | 830 | 918 | 3,439 | 884 / 884 | 880 / 888 | T/W/T/W/T/T | T/W/L/T/T/T |
| P6 | 299 | 300 | 328 | 330 | 818 | 1,083 | 305 / 303 | 316 / 317 | W/W/W/W/W/W | W/W/W/W/T/W |
| M1 | 299 | 301 | 348 | 323 | 818 | 1,074 | 305 / 301 | 320 / 316 | W/W/W/W/W/W | W/W/W/W/T/W |
| S2 | 2,324 | 2,351 | 2,641 | 2,499 | 3,802 | 27,152 | 2,390 / 2,391 | 2,504 / 2,504 | W/W/W/W/W/W | W/W/W/W/T/W |

#### 1 MiB: undelivered, retransmissions per run, rate tracking (within +-30 % / >1.3x / <0.7x), start-up settle

| workload | undeliv. AUTO / fmtu / 448 | retx AUTO / fmtu / 448 / fixed / AUTO@519fd93f / fmtu@519fd93f / AUTO@86e92d39 / fmtu@86e92d39 | AUTO tracking | fmtu tracking | 448 tracking | settle AUTO / fmtu / 448 |
|---|---|---|---|---|---|---|
| RS | 0/102 / 0/102 / 5/408 | 1,012 / 782 / 3,314 / 13,507 / 726 / 885 / 539 / 469 | 83 % / 1 % / 16 % | 89 % / 1 % / 9 % | 62 % / 12 % / 26 % | 0.2 s / 0.0 s / 0.2 s |
| N1 | 0/135 / 0/135 / 0/135 | 335 / 444 / 433 / 453 / 321 / 173 / 331 / 176 | 65 % / 2 % / 34 % | 46 % / 30 % / 25 % | 27 % / 15 % / 59 % | 0.2 s / 0.1 s / 4.1 s |
| N2 | 0/135 / 0/135 / 0/135 | 1,826 / 1,708 / 1,773 / 2,033 / 1,906 / 1,897 / 2,408 / 2,216 | 53 % / 9 % / 38 % | 61 % / 17 % / 22 % | 9 % / 24 % / 68 % | 4.0 s / 0.1 s / 4.1 s |
| N3 | 0/135 / 0/135 / 1/135 | 159 / 39 / 357 / 138 / 115 / 29 / 185 / 36 | 67 % / 0 % / 33 % | 99 % / 0 % / 1 % | 29 % / 2 % / 68 % | 4.0 s / 0.1 s / 8.0 s |
| N4 | 0/135 / 0/135 / 0/135 | 1,541 / 1,562 / 2,578 / 2,783 / 1,483 / 2,160 / 1,624 / 1,640 | 60 % / 8 % / 32 % | 51 % / 6 % / 42 % | 42 % / 15 % / 43 % | 0.4 s / 0.1 s / 0.5 s |
| P7 | 0/135 / 0/135 / 2/135 | 2,071 / 1,783 / 4,465 / 6,135 / 1,873 / 2,077 / 1,636 / 1,469 | 60 % / 4 % / 36 % | 70 % / 7 % / 22 % | 52 % / 16 % / 32 % | 0.2 s / 0.0 s / 0.2 s |
| S1 | 0/45 / 0/45 / 0/45 | 359 / 136 / 432 / 124 / 339 / 311 / 430 / 114 | 89 % / 9 % / 2 % | 99 % / 0 % / 1 % | 90 % / 7 % / 2 % | 4.1 s / 0.1 s / 1.9 s |
| M2 | 0/45 / 0/45 / 0/45 | 444 / 365 / 988 / 282 / 344 / 282 / 333 / 339 | 46 % / 0 % / 54 % | 55 % / 0 % / 44 % | 32 % / 5 % / 63 % | 4.1 s / 0.2 s / 12.1 s |
| P3 | 0/135 / 0/135 / 0/135 | 1,018 / 625 / 940 / 16,819 / 353 / 320 / 348 / 445 | 88 % / 1 % / 12 % | 94 % / 0 % / 6 % | 77 % / 5 % / 18 % | 0.2 s / 0.0 s / 0.2 s |
| P4 | 0/135 / 0/135 / 2/135 | 499 / 424 / 1,280 / 9,447 / 958 / 340 / 363 / 529 | 90 % / 4 % / 6 % | 87 % / 0 % / 13 % | 72 % / 7 % / 21 % | 0.4 s / 0.1 s / 0.4 s |
| P5a | 0/135 / 0/135 / 0/135 | 4,742 / 5,662 / 4,446 / 11,518 / 3,725 / 4,195 / 4,411 / 3,869 | 64 % / 7 % / 30 % | 72 % / 6 % / 22 % | 49 % / 8 % / 43 % | 0.2 s / 0.0 s / 0.3 s |
| P5b | 0/135 / 0/135 / 0/135 | 1,668 / 1,696 / 1,916 / 11,137 / 1,762 / 1,678 / 1,608 / 1,679 | 87 % / 2 % / 11 % | 77 % / 3 % / 21 % | 67 % / 6 % / 27 % | 0.2 s / 0.0 s / 0.2 s |
| P6 | 0/114 / 0/114 / 0/114 | 957 / 764 / 2,597 / 2,236 / 614 / 1,173 / 781 / 1,105 | 70 % / 5 % / 25 % | 83 % / 1 % / 16 % | 57 % / 15 % / 28 % | 4.0 s / 0.0 s / 0.2 s |
| M1 | 0/45 / 0/45 / 0/45 | 158 / 124 / 1,016 / 124 / 158 / 116 / 161 / 253 | 84 % / 0 % / 16 % | 70 % / 0 % / 30 % | 47 % / 12 % / 41 % | 0.2 s / 0.0 s / 0.2 s |
| S2 | 0/45 / 0/45 / 0/45 | 1,050 / 673 / 2,160 / 567 / 1,150 / 2,176 / 1,289 / 781 | 81 % / 12 % / 8 % | 86 % / 1 % / 13 % | 52 % / 24 % / 25 % | 3.2 s / 0.1 s / 1.6 s |

## Totals (WIN / TIE / LOSE over the 15 workloads, strict per-run p50)

| payload | arm | vs CycloneDDS | vs Fast DDS | vs fixed 95 % | vs ADAPTIVE 448b685f | vs the same arm at 519fd93f | vs the same arm at 86e92d39 |
|---|---|---|---|---|---|---|---|
| 128 KiB | AUTO | 11/4/0 | 13/2/0 | 8/6/1 | 8/7/0 | 6/9/0 | 8/7/0 |
| 128 KiB | fmtu | 9/6/0 | 14/1/0 | 7/8/0 | 7/8/0 | 5/9/1 | 11/4/0 |
| 1 MiB | AUTO | 13/1/1 | 15/0/0 | 7/5/3 | 12/3/0 | 6/9/0 | 9/6/0 |
| 1 MiB | fmtu | 12/2/1 | 15/0/0 | 7/5/3 | 10/5/0 | 3/12/0 | 8/7/0 |

## Tap counts

#### 128 KiB: forward bytes per delivered payload byte (median of 3 runs), forward frames per delivered sample

| workload | AUTO | fmtu | CycloneDDS | Fast DDS | TickLE <= both DDS | fwd frames / sample AUTO / fmtu / Cyclone / Fast DDS |
|---|---|---|---|---|---|---|
| RS | 1.062 | 1.065 | 1.176 | 8.689 | yes | 112 / 113 / 115 / 810 |
| N1 | 1.054 | 1.054 | 1.093 | 2.282 | yes | 108 / 108 / 107 / 204 |
| N2 | 1.050 | 1.050 | 1.057 | 3.023 | yes | 107 / 107 / 104 / 269 |
| N3 | 1.050 | 1.050 | 1.063 | 1.726 | yes | 108 / 108 / 104 / 154 |
| N4 | 1.096 | 1.090 | 1.252 | 6.575 | yes | 114 / 113 / 122 / 580 |
| P7 | 1.062 | 1.063 | 1.158 | 6.249 | yes | 111 / 111 / 113 / 570 |
| S1 | 1.091 | 1.085 | 1.433 | 204.495 | yes | 131 / 130 / 142 / 17,960 |
| M2 | 1.088 | 1.083 | 1.141 | 3.604 | yes | 116 / 114 / 112 / 324 |
| P3 | 1.061 | 1.062 | 1.149 | 8.649 | yes | 111 / 110 / 113 / 801 |
| P4 | 1.063 | 1.063 | 1.181 | 6.910 | yes | 112 / 111 / 115 / 634 |
| P5a | 1.061 | 1.062 | 1.157 | 5.576 | yes | 110 / 110 / 113 / 508 |
| P5b | 1.060 | 1.063 | 1.136 | 6.056 | yes | 110 / 111 / 111 / 554 |
| P6 | 1.062 | 1.060 | 1.134 | 4.484 | yes | 109 / 109 / 111 / 406 |
| M1 | 1.063 | 1.063 | 1.132 | 3.637 | yes | 112 / 112 / 111 / 330 |
| S2 | 1.141 | 1.150 | 1.612 | 132.216 | yes | 124 / 126 / 160 / 11,611 |

#### 1 MiB: forward bytes per delivered payload byte (median of 3 runs), forward frames per delivered sample

| workload | AUTO | fmtu | CycloneDDS | Fast DDS | TickLE <= both DDS | fwd frames / sample AUTO / fmtu / Cyclone / Fast DDS |
|---|---|---|---|---|---|---|
| RS | 1.088 | 1.079 | 2.156 | 108.630 | yes | 849 / 839 / 1,592 / 75,845 |
| N1 | 1.049 | 1.056 | 1.148 | 13.072 | yes | 754 / 757 / 859 / 9,081 |
| N2 | 1.094 | 1.096 | 1.152 | 14.837 | yes | 783 / 783 / 861 / 10,298 |
| N3 | 1.039 | 1.043 | 1.101 | 10.123 | yes | 747 / 745 / 824 / 7,031 |
| N4 | 1.092 | 1.092 | 1.478 | 86.858 | yes | 796 / 798 / 1,090 / 60,567 |
| P7 | 1.111 | 1.102 | 1.978 | 60.873 | yes | 846 / 837 / 1,454 / 42,347 |
| S1 | 1.085 | 1.066 | 4.879 | 483.226 | yes | 946 / 933 / 3,641 / 337,616 |
| M2 | 1.086 | 1.077 | 1.988 | 33.937 | yes | 784 / 776 / 1,462 / 23,559 |
| P3 | 1.079 | 1.067 | 2.223 | 106.600 | yes | 837 / 830 / 1,640 / 74,131 |
| P4 | 1.061 | 1.058 | 1.983 | 85.085 | yes | 806 / 805 / 1,460 / 59,642 |
| P5a | 1.193 | 1.222 | 1.983 | 68.092 | yes | 900 / 917 / 1,458 / 47,376 |
| P5b | 1.098 | 1.098 | 1.971 | 78.552 | yes | 828 / 830 / 1,449 / 54,708 |
| P6 | 1.080 | 1.073 | 1.977 | 35.761 | yes | 796 / 794 / 1,453 / 24,816 |
| M1 | 1.059 | 1.055 | 1.985 | 31.141 | yes | 778 / 777 / 1,460 / 21,618 |
| S2 | 1.143 | 1.109 | 7.974 | 463.560 | yes | 870 / 845 / 5,938 / 323,611 |

P4 128 KiB pre-run re-gate (3 runs per arm): AUTO 67, 70, 66 -> 67 ms (limit 67.3); fmtu 66, 65, 63 -> 65 ms (limit 65.3).
