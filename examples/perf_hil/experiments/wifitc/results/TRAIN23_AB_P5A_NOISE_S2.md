**Correction (2026-12-03):** the column earlier labelled "start-up train in force at" is the time of the first RATETRACE round with st != 0, i.e. when the rate controller left its START state. It is not when a train estimate came into force (st is the controller state, not a train flag). The p50, retransmission and counter figures are unaffected.

# ADAPTIVE 2.3.0: P5a A/B, noise check on 8d4a5d71, S2 start-up A/B (2026-12-02/03)

## Setup
- **Rig:** emulation with `tc netem` on two Raspberry Pi 5s, not real Wi-Fi or 5G. The real `eth0`/`wlan0` were not touched, and every session ended clean.
- **Arms:** both TickLE arms, AUTO (`tickle-ad`) and fmtu (`tickle-ad-fmtu`).
- **DDS:** the fresh CycloneDDS / Fast DDS runs of the bdec801c full benchmark (`wtc_train10_20261202`, 3 runs each).
- **Runs:** every run has tap counts. The noise check and the S2 A/B also have pcaps.
- **No full benchmark** was started. No library change from me; the candidate builds were made from throwaway merges that are on no branch.
- **Columns in the tables:**
  - p50 = median of the per-sample latency in a run; "median p50" = the median over the 3 runs.
  - "left START at" = the first writer round with RATETRACE st != 0 (the rate controller left START; not a train), in seconds from the first round.
  - "deferred repairs" = the bench's `pacing_repairs_deferred`.
  - `repair_holds` (only (b)+(c)) = times new data waited for repairs. It was added to that build's bench in its throwaway tree only.
- **Scripts:** `wtc_ab_summary.py` reads the run files directly. The scorer's tables are also in each directory.
- **Raw data:** `~/rig_results_safe/wtc_ab_p5a_20261202` (18:59-20:37), `wtc_noise_8d4a_20261202` (20:37-21:49) and `wtc_ab_s2_20261202` (21:50-02:18).

## Summary
1. **P5a A/B (dee6b8d1, delivery readings capped after a drop-guard cut, against 8d4a5d71):**
   - **The cap does what it was meant to.** In the 0.1-1.0 s after a 30 -> 10 Mbit/s step, 8d4a5d71's rate climbs back to 3.0-3.2x the new capacity in most steps. dee6b8d1 stays at 1.0-1.6x in most.
   - **Fewer repairs on P5a 1 MiB:** retransmissions fall from 4,314 / 3,666 to 2,506 / 2,538 per run (AUTO / fmtu), and tap bytes from 1.18 / 1.16 to 1.12 / 1.13.
   - **But P5a's p50 does not move:** 884 / 876 against 883 / 873 ms. The median sits on the 10 Mbit/s floor samples (883-885 ms). The straddling samples over 900 ms per run go from 5, 5, 6 (AUTO) and 2, 6, 4 (fmtu) to 4, 6, 2 and 2, 2, 4.
   - **CycloneDDS (842 ms) still wins P5a 1 MiB.**
   - **Costs:**
     - N4 1 MiB AUTO 798 against 691 ms (per run 798, 807, 677);
     - S2 1 MiB fmtu 2,421 against 2,277 ms.

     S2 AUTO and N4 fmtu are unchanged or better.
2. **Noise check (8d4a5d71, 3 runs per arm):** most of the burst-cap smoke failures were single-run noise.

   | cell | AUTO median | fmtu median | bdec801c median | verdict |
   |---|---|---|---|---|
   | N4 1 MiB | 680 | 664 | 687 / 732 | pass |
   | P4 128 KiB | 65 | 63 | 66 / 63 | pass |
   | P5a 128 KiB | 52 | **56** | 52 / 50 | **fmtu fails** (limit 51) |
   | S2 1 MiB | 2,320 | **2,368** | 2,320 / 2,304 | **fmtu fails** (limit 2,350) |

   - **P5a 128 KiB fmtu:** 56 ms, but bdec801c's own fmtu runs were 72, 50, 50.
   - **S2 1 MiB fmtu:** 2,368 ms, over the limit by 18 ms. 519fd93f is 2,565.
   - **The smoke's 12 s S2 stall did not recur** in these 3 runs or in the P5a A/B's 3 base runs. Across the 13 S2 runs of 8d4a5d71 that exist now (both arms), one stalled (start-up train in force only at 4.3 s, 9,349 deferred repairs). The S2 A/B's base had one more AUTO run whose first trains were lost (below).
3. **S2 start-up A/B (base 8d4a5d71, (b) 2e200dcf, (b)+(c) 969ce65b; 3 runs per arm; S2, S1, N2, P3, N4, M2 1 MiB):**
   - **(b), answer a train that lost one datagram:**
     - **S2 AUTO:** median 2,299 ms, all three runs 2,274-2,300. Base was 2,327, with one run at 3,245 where the first trains were lost (4 sent, 0 applied).
     - **S2 fmtu:** 2,450 against 2,451.
     - **S1, N2, P3:** unchanged or slightly better.
     - **N4:** AUTO 702 against 701; fmtu 673 against 711.
     - **M2:** AUTO **384 against 360 ms (+6.7 %)**; fmtu 349 against 368.
     - **Retransmissions** are within about ±20 % of base. The exceptions: S2 fmtu is up (1,140 against 712), and N4 fmtu is down (1,321 against 1,882).
   - **(b)+(c), with repairs before new data:**
     - **S2 fmtu:** 2,359 ms, better than base and (b).
     - **S2 AUTO:** **3,097 ms** (per run 3,309, 3,097, 2,427), worse than base and than (b) alone.
     - **N4:** 680 / 661 ms. The model's predicted N4 cost (+31 ms) did not show; it is better than base on both arms.
     - **M2 AUTO:** **395 ms (+35 ms on base, as the model predicted)**; fmtu 351.
     - **P3, S1, N2:** unchanged.
     - **New data waited for repairs:** `repair_holds` 9-314 per run.
   - **Tap bytes** stay below both DDS arms in every cell for every build: TickLE 1.056-1.160, CycloneDDS 1.152-7.974.
4. **Pre-match rule applied:** in the noise check, S2 1 MiB fmtu run 3 has no sample 0. The reader's first index is 1, and the pcap shows 14 of 15 samples started on the wire, so it is excluded as pre-match and not counted as undelivered.

## 1. P5a A/B (dee6b8d1 vs 8d4a5d71)

**P5a 1 MiB**

| build | arm | per-run p50 (ms) | median p50 | first sample (ms, per run) | left START at (s, per run; RATETRACE st != 0) | trains sent / applied | retx / run (median) | deferred repairs (median) | repair_holds | fwd bytes / payload byte |
|---|---|---|---|---|---|---|---|---|---|---|
| 8d4a5d71 | AUTO | 884, 880, 884 | **884** | 382, 368, 370 | 0.2, 0.2, 0.2 | 44/44/44 ; 84/81/68 | 4,314 | 52,483 | - | 1.179 |
| 8d4a5d71 | fmtu | 827, 884, 876 | **876** | 320, 321, 326 | 0.0, 0.0, 0.0 | 45/45/45 ; 80/89/70 | 3,666 | 63,182 | - | 1.159 |
| dee6b8d1 (P5a cap) | AUTO | 883, 884, 816 | **883** | 368, 377, 412 | 0.2, 0.2, 0.3 | 44/44/44 ; 88/80/85 | 2,506 | 55,849 | - | 1.124 |
| dee6b8d1 (P5a cap) | fmtu | 862, 873, 883 | **873** | 319, 557, 594 | 0.0, 0.4, 0.4 | 45/45/45 ; 88/82/71 | 2,538 | 26,759 | - | 1.125 |
| cyclonedds (fresh, wtc_train10) | - | 841, 842, 849 | 842 | | | | | | | 1.983 |
| fastdds (fresh, wtc_train10) | - | 1,286, 1,328, 1,325 | 1,325 | | | | | | | 68.092 |

**S2 1 MiB**

| build | arm | per-run p50 (ms) | median p50 | first sample (ms, per run) | left START at (s, per run; RATETRACE st != 0) | trains sent / applied | retx / run (median) | deferred repairs (median) | repair_holds | fwd bytes / payload byte |
|---|---|---|---|---|---|---|---|---|---|---|
| 8d4a5d71 | AUTO | 2,314, 2,324, 2,404 | **2,324** | 2,390, 2,227, 4,741 | 0.4, 0.4, 0.3 | 14/14/14 ; 21/25/16 | 1,010 | 2,429 | - | 1.140 |
| 8d4a5d71 | fmtu | 2,251, 2,762, 2,277 | **2,277** | 2,372, 4,252, 2,365 | 0.6, 0.3, 0.6 | 15/15/15 ; 25/17/18 | 1,013 | 1,984 | - | 1.147 |
| dee6b8d1 (P5a cap) | AUTO | 2,299, 2,313, 2,572 | **2,313** | 2,262, 3,547, 6,389 | 0.3, 0.3, 1.6 | 14/14/14 ; 20/13/19 | 892 | 1,212 | - | 1.131 |
| dee6b8d1 (P5a cap) | fmtu | 2,421, 2,481, 2,300 | **2,421** | 2,911, 2,591, 2,300 | 0.6, 0.0, 0.0 | 15/15/15 ; 14/11/18 | 885 | 931 | - | 1.131 |
| cyclonedds (fresh, wtc_train10) | - | 3,857, 3,917, 3,748 | 3,857 | | | | | | | 7.974 |
| fastdds (fresh, wtc_train10) | - | 29,631, 26,727, 27,353 | 27,353 | | | | | | | 463.560 |

**N4 1 MiB**

| build | arm | per-run p50 (ms) | median p50 | first sample (ms, per run) | left START at (s, per run; RATETRACE st != 0) | trains sent / applied | retx / run (median) | deferred repairs (median) | repair_holds | fwd bytes / payload byte |
|---|---|---|---|---|---|---|---|---|---|---|
| 8d4a5d71 | AUTO | 696, 630, 691 | **691** | 564, 532, 582 | 0.3, 4.3, 0.4 | 44/44/44 ; 74/65/82 | 1,518 | 621 | - | 1.091 |
| 8d4a5d71 | fmtu | 640, 691, 692 | **691** | 640, 685, 490 | 0.0, 0.4, 0.0 | 45/45/45 ; 76/68/83 | 1,598 | 452 | - | 1.094 |
| dee6b8d1 (P5a cap) | AUTO | 798, 807, 677 | **798** | 1,187, 565, 704 | 4.0, 0.3, 0.8 | 44/44/44 ; 81/78/75 | 1,559 | 840 | - | 1.092 |
| dee6b8d1 (P5a cap) | fmtu | 680, 634, 709 | **680** | 458, 487, 684 | 0.0, 0.0, 3.9 | 45/45/45 ; 83/88/72 | 1,558 | 944 | - | 1.093 |
| cyclonedds (fresh, wtc_train10) | - | 955, 790, 879 | 879 | | | | | | | 1.478 |
| fastdds (fresh, wtc_train10) | - | 3,672, 2,782, 3,603 | 3,603 | | | | | | | 86.858 |

**P5a 1 MiB: samples sent up to 0.5 s before a rate step down (latency ms, per run)**

| build | arm | run | straddling samples (latency ms) | slow (> 900 ms) | rate 0.1-1.0 s after the step: max / capacity |
|---|---|---|---|---|---|
| 8d4a5d71 | AUTO | r1 | 1,260, 1,247, 777, 867, 1,016, 1,272, 789, 1,215, 798 | 5 of 9 | 3.1x, 3.1x, 3.0x, 1.1x, 3.2x, 3.2x, 1.0x, 3.1x, 3.0x |
| 8d4a5d71 | AUTO | r2 | 2,351, 1,625, 954, 834, 908, 678, 472, 660, 1,110 | 5 of 9 | 3.2x, 3.2x, 1.1x, 3.2x, 2.4x, 3.2x, 1.1x, 3.2x, 2.7x |
| 8d4a5d71 | AUTO | r3 | 681, 774, 1,033, 1,160, 1,005, 1,231, 1,286, 760, 1,097 | 6 of 9 | 2.9x, 1.9x, 3.0x, 3.1x, 3.0x, 3.2x, 3.2x, 3.1x, 3.1x |
| 8d4a5d71 | fmtu | r1 | 1,089, 824, 769, 800, 880, 924, 827, 840, 452 | 2 of 9 | 3.1x, 1.1x, 3.0x, 1.0x, 3.0x, 3.2x, 3.2x, 1.1x, 3.2x |
| 8d4a5d71 | fmtu | r2 | 308, 299, 299, 1,162, 1,264, 1,179, 1,239, 1,044, 1,217 | 6 of 9 | 3.0x, 3.2x, 3.2x, 3.0x, 3.1x, 3.2x |
| 8d4a5d71 | fmtu | r3 | 767, 939, 704, 739, 1,087, 1,478, 1,101, 876, 799 | 4 of 9 | 3.0x, 1.1x, 3.2x, 1.0x, 3.0x, 3.0x, 3.0x, 1.6x, 3.0x |
| dee6b8d1 | AUTO | r1 | 683, 731, 854, 1,159, 1,241, 738, 1,012, 835, 1,014 | 4 of 9 | 1.5x, 1.0x, 1.5x, 3.2x, 3.2x, 1.1x, 1.1x, 1.0x, 3.2x |
| dee6b8d1 | AUTO | r2 | 790, 784, 960, 1,225, 990, 903, 1,126, 1,271, 792 | 6 of 9 | 3.1x, 3.2x, 1.6x, 1.1x, 3.2x, 1.5x, 1.1x, 3.1x, 1.1x |
| dee6b8d1 | AUTO | r3 | 790, 835, 679, 854, 752, 1,049, 816, 691, 1,174 | 2 of 9 | 1.5x, 2.0x, 1.4x, 1.6x, 1.5x, 1.1x, 2.0x, 1.0x, 3.1x |
| dee6b8d1 | fmtu | r1 | 783, 765, 891, 773, 862, 969, 863, 1,391, 627 | 2 of 9 | 3.1x, 1.1x, 1.5x, 3.2x, 3.2x, 1.6x, 1.4x, 1.0x, 3.2x |
| dee6b8d1 | fmtu | r2 | 873, 884, 751, 885, 850, 772, 952, 750, 1,393 | 2 of 9 | 1.0x, 3.1x, 3.1x, 1.6x, 1.6x, 1.1x, 1.0x, 3.1x, 1.1x |
| dee6b8d1 | fmtu | r3 | 705, 863, 949, 955, 840, 740, 1,379, 840, 928 | 4 of 9 | 1.6x, 1.5x, 1.5x, 1.6x, 3.1x, 1.1x, 1.1x, 1.5x, 1.6x |

## 2. Noise check on 8d4a5d71

**S2 1 MiB**

| build | arm | per-run p50 (ms) | median p50 | first sample (ms, per run) | left START at (s, per run; RATETRACE st != 0) | trains sent / applied | retx / run (median) | deferred repairs (median) | repair_holds | fwd bytes / payload byte |
|---|---|---|---|---|---|---|---|---|---|---|
| 8d4a5d71 (noise) | AUTO | 2,320, 2,278, 2,556 | **2,320** | 3,959, 2,382, 2,556 | 0.4, 0.3, 0.3 | 14/14/14 ; 14/17/12 | 1,016 | 1,455 | - | 1.143 |
| 8d4a5d71 (noise) | fmtu | 2,362, 2,368, 2,388 | **2,368** | 2,384, 2,404, - | 0.0, 0.0, 0.6 | 15/15/15 ; 26/10/13 | 674 | 143 | - | 1.110 |
| 8d4a5d71 (P5a A/B base) | AUTO | 2,314, 2,324, 2,404 | **2,324** | 2,390, 2,227, 4,741 | 0.4, 0.4, 0.3 | 14/14/14 ; 21/25/16 | 1,010 | 2,429 | - | 1.140 |
| 8d4a5d71 (P5a A/B base) | fmtu | 2,251, 2,762, 2,277 | **2,277** | 2,372, 4,252, 2,365 | 0.6, 0.3, 0.6 | 15/15/15 ; 25/17/18 | 1,013 | 1,984 | - | 1.147 |
| 8d4a5d71 (smoke) | AUTO | 2,492 | **2,492** | 3,985 | 0.4 | 14 ; 9 | 902 | 1,704 | - | 1.132 |
| 8d4a5d71 (smoke) | fmtu | 3,507 | **3,507** | 15,800 | 4.3 | 15 ; 16 | 1,383 | 9,349 | - | 1.174 |
| bdec801c full (ref) | AUTO | 2,293, 2,342, 2,320 | 2,320 | | | | 1,050 | | | 1.143 |
| bdec801c full (ref) | fmtu | 2,304, 2,295, 2,367 | 2,304 | | | | 673 | | | 1.109 |
| 519fd93f (ref) | AUTO | 2,365, 2,515, 2,389 | 2,389 | | | | 1,150 | | | - |
| 519fd93f (ref) | fmtu | 2,367, 2,565, 2,602 | 2,565 | | | | 2,176 | | | - |
| cyclonedds (fresh, wtc_train10) | - | 3,857, 3,917, 3,748 | 3,857 | | | | | | | 7.974 |
| fastdds (fresh, wtc_train10) | - | 29,631, 26,727, 27,353 | 27,353 | | | | | | | 463.560 |

**N4 1 MiB**

| build | arm | per-run p50 (ms) | median p50 | first sample (ms, per run) | left START at (s, per run; RATETRACE st != 0) | trains sent / applied | retx / run (median) | deferred repairs (median) | repair_holds | fwd bytes / payload byte |
|---|---|---|---|---|---|---|---|---|---|---|
| 8d4a5d71 (noise) | AUTO | 680, 652, 689 | **680** | 567, 543, 513 | 0.4, 0.4, 4.1 | 44/44/44 ; 70/72/79 | 1,572 | 1,495 | - | 1.093 |
| 8d4a5d71 (noise) | fmtu | 664, 700, 631 | **664** | 538, 475, 458 | 0.0, 0.0, 0.0 | 45/45/45 ; 80/72/67 | 1,514 | 231 | - | 1.091 |
| 8d4a5d71 (P5a A/B base) | AUTO | 696, 630, 691 | **691** | 564, 532, 582 | 0.3, 4.3, 0.4 | 44/44/44 ; 74/65/82 | 1,518 | 621 | - | 1.091 |
| 8d4a5d71 (P5a A/B base) | fmtu | 640, 691, 692 | **691** | 640, 685, 490 | 0.0, 0.4, 0.0 | 45/45/45 ; 76/68/83 | 1,598 | 452 | - | 1.094 |
| 8d4a5d71 (smoke) | AUTO | 704 | **704** | 534 | 0.4 | 44 ; 54 | 1,385 | 147 | - | 1.086 |
| 8d4a5d71 (smoke) | fmtu | 763 | **763** | 510 | 0.0 | 45 ; 78 | 1,548 | 269 | - | 1.092 |
| bdec801c full (ref) | AUTO | 686, 687, 708 | 687 | | | | 1,541 | | | 1.092 |
| bdec801c full (ref) | fmtu | 839, 732, 732 | 732 | | | | 1,562 | | | 1.092 |
| 519fd93f (ref) | AUTO | 743, 741, 740 | 741 | | | | 1,483 | | | - |
| 519fd93f (ref) | fmtu | 882, 758, 775 | 775 | | | | 2,160 | | | - |
| cyclonedds (fresh, wtc_train10) | - | 955, 790, 879 | 879 | | | | | | | 1.478 |
| fastdds (fresh, wtc_train10) | - | 3,672, 2,782, 3,603 | 3,603 | | | | | | | 86.858 |

**P5a 128 KiB**

| build | arm | per-run p50 (ms) | median p50 | first sample (ms, per run) | left START at (s, per run; RATETRACE st != 0) | trains sent / applied | retx / run (median) | deferred repairs (median) | repair_holds | fwd bytes / payload byte |
|---|---|---|---|---|---|---|---|---|---|---|
| 8d4a5d71 (noise) | AUTO | 52, 55, 52 | **52** | 97, 98, 113 | 4.0, 4.0, 4.0 | 44/44/44 ; 37/35/34 | 44 | 0 | - | 1.062 |
| 8d4a5d71 (noise) | fmtu | 55, 58, 56 | **56** | 294, 65, 60 | 4.0, 0.0, 0.0 | 45/45/45 ; 37/37/39 | 41 | 0 | - | 1.062 |
| 8d4a5d71 (smoke) | AUTO | 56 | **56** | 98 | 4.0 | 44 ; 39 | 45 | 0 | - | 1.061 |
| 8d4a5d71 (smoke) | fmtu | 60 | **60** | 60 | 0.0 | 45 ; 31 | 56 | 2 | - | 1.064 |
| bdec801c full (ref) | AUTO | 52, 53, 52 | 52 | | | | 47 | | | 1.061 |
| bdec801c full (ref) | fmtu | 72, 50, 50 | 50 | | | | 47 | | | 1.062 |
| 519fd93f (ref) | AUTO | 84, 113, 84 | 84 | | | | 56 | | | - |
| 519fd93f (ref) | fmtu | 84, 92, 61 | 84 | | | | 43 | | | - |
| cyclonedds (fresh, wtc_train10) | - | 113, 114, 62 | 113 | | | | | | | 1.157 |
| fastdds (fresh, wtc_train10) | - | 92, 92, 92 | 92 | | | | | | | 5.576 |

**P4 128 KiB**

| build | arm | per-run p50 (ms) | median p50 | first sample (ms, per run) | left START at (s, per run; RATETRACE st != 0) | trains sent / applied | retx / run (median) | deferred repairs (median) | repair_holds | fwd bytes / payload byte |
|---|---|---|---|---|---|---|---|---|---|---|
| 8d4a5d71 (noise) | AUTO | 65, 66, 63 | **65** | 281, 284, 280 | 4.0, 4.0, 4.0 | 44/44/44 ; 37/38/34 | 43 | 0 | - | 1.061 |
| 8d4a5d71 (noise) | fmtu | 63, 63, 63 | **63** | 294, 432, 293 | 0.0, 4.0, 0.0 | 45/45/45 ; 37/36/39 | 42 | 0 | - | 1.062 |
| 8d4a5d71 (smoke) | AUTO | 66, 69, 63 | **66** | 280, 279, 279 | 4.0, 8.0, 4.0 | 44/44/44 ; 36/37/36 | 49 | 0 | - | 1.062 |
| 8d4a5d71 (smoke) | fmtu | 66, 65, 66 | **66** | 293, 292, 292 | 0.0, 0.0, 0.0 | 45/45/45 ; 36/36/39 | 43 | 3 | - | 1.062 |
| bdec801c full (ref) | AUTO | 69, 66, 63 | 66 | | | | 45 | | | 1.063 |
| bdec801c full (ref) | fmtu | 63, 63, 66 | 63 | | | | 50 | | | 1.063 |
| 519fd93f (ref) | AUTO | 72, 66, 65 | 66 | | | | 42 | | | - |
| 519fd93f (ref) | fmtu | 63, 65, 64 | 64 | | | | 48 | | | - |
| cyclonedds (fresh, wtc_train10) | - | 81, 85, 95 | 85 | | | | | | | 1.181 |
| fastdds (fresh, wtc_train10) | - | 131, 131, 113 | 131 | | | | | | | 6.910 |

**S2 1 MiB, 8d4a5d71 noise runs: per-sample latency (ms) and the start-up train**

| arm | run | samples 0-14 (ms) | left START at (s) | trains sent / applied |
|---|---|---|---|---|
| AUTO | r1 | 3,959, 2,999, 2,609, 2,450, 2,211, 3,144, 2,364, 2,257, 2,273, 2,256, 2,240, 2,237, 2,229, 2,320, 2,527 | 0.4 | 14 / 14 |
| AUTO | r2 | 2,382, 2,367, 2,252, 2,256, 2,229, 2,211, 2,284, 2,459, 2,255, 2,213, 2,329, 2,285, 2,278, 2,211, 2,332 | 0.3 | 14 / 17 |
| AUTO | r3 | 2,556, 3,012, 2,664, 2,215, 2,338, 2,647, 2,568, 2,339, 2,210, 2,285, 2,594, 2,227, 2,602, 3,083, 2,439 | 0.3 | 14 / 12 |
| fmtu | r1 | 2,384, 2,362, 2,438, 2,523, 2,801, 2,357, 2,248, 2,293, 2,266, 2,927, 2,373, 2,245, 2,278, 2,360, 3,100 | 0.0 | 15 / 26 |
| fmtu | r2 | 2,404, 2,323, 2,279, 2,210, 2,222, 2,710, 2,293, 2,211, 2,257, 2,521, 2,368, 2,524, 3,293, 2,527, 3,165 | 0.0 | 15 / 10 |
| fmtu | r3 | 3,041, 2,303, 3,218, 2,317, 2,211, 2,870, 2,212, 2,245, 3,382, 2,850, 2,221, 2,459, 2,211, 2,673 | 0.6 | 15 / 13 |

## 3. S2 start-up A/B

**S2 1 MiB**

| build | arm | per-run p50 (ms) | median p50 | first sample (ms, per run) | left START at (s, per run; RATETRACE st != 0) | trains sent / applied | retx / run (median) | deferred repairs (median) | repair_holds | fwd bytes / payload byte |
|---|---|---|---|---|---|---|---|---|---|---|
| 8d4a5d71 base | AUTO | 2,302, 3,245, 2,327 | **2,327** | 3,644, 3,863, 3,219 | 0.5, 0.4, 0.6 | 14/4/14 ; 17/0/15 | 1,227 | 6,002 | - | 1.160 |
| 8d4a5d71 base | fmtu | 2,463, 2,451, 2,319 | **2,451** | 2,652, 6,794, 2,399 | 0.0, 0.5, 0.0 | 15/15/15 ; 17/19/23 | 712 | 151 | - | 1.114 |
| (b) 2e200dcf | AUTO | 2,299, 2,300, 2,274 | **2,299** | 3,021, 2,230, 4,351 | 0.4, 0.4, 0.3 | 14/14/14 ; 16/21/16 | 964 | 1,897 | - | 1.138 |
| (b) 2e200dcf | fmtu | 2,818, 2,450, 2,238 | **2,450** | 2,818, 2,376, 2,363 | 0.3, 0.0, 0.6 | 15/15/15 ; 13/21/12 | 1,140 | 1,591 | - | 1.153 |
| (b)+(c) 969ce65b | AUTO | 3,309, 3,097, 2,427 | **3,097** | 3,656, 3,258, 4,015 | 0.6, 0.3, 0.6 | 14/14/14 ; 15/16/14 | 1,149 | 2,972 | 119 | 1.156 |
| (b)+(c) 969ce65b | fmtu | 2,359, 2,434, 2,330 | **2,359** | 3,237, 4,420, - | 1.0, 0.5, 0.6 | 15/15/15 ; 12/11/13 | 1,054 | 3,684 | 110 | 1.153 |
| cyclonedds (fresh, wtc_train10) | - | 3,857, 3,917, 3,748 | 3,857 | | | | | | | 7.974 |
| fastdds (fresh, wtc_train10) | - | 29,631, 26,727, 27,353 | 27,353 | | | | | | | 463.560 |

**S1 1 MiB**

| build | arm | per-run p50 (ms) | median p50 | first sample (ms, per run) | left START at (s, per run; RATETRACE st != 0) | trains sent / applied | retx / run (median) | deferred repairs (median) | repair_holds | fwd bytes / payload byte |
|---|---|---|---|---|---|---|---|---|---|---|
| 8d4a5d71 base | AUTO | 2,263, 2,261, 2,248 | **2,261** | 2,272, 2,330, 2,683 | 0.4, 0.3, 0.4 | 15/14/14 ; 29/15/32 | 299 | 71 | - | 1.079 |
| 8d4a5d71 base | fmtu | 2,254, 2,257, 2,271 | **2,257** | 2,254, 2,274, 2,247 | 0.0, 0.0, 0.0 | 15/15/15 ; 36/30/28 | 125 | 16 | - | 1.064 |
| (b) 2e200dcf | AUTO | 2,252, 2,251, 2,255 | **2,252** | 2,482, 2,772, 2,852 | 0.4, 0.3, 0.5 | 14/14/14 ; 34/36/36 | 388 | 130 | - | 1.088 |
| (b) 2e200dcf | fmtu | 2,239, 2,246, 2,258 | **2,246** | 2,266, 2,246, 2,264 | 0.0, 0.0, 0.0 | 15/15/15 ; 44/44/40 | 125 | 17 | - | 1.065 |
| (b)+(c) 969ce65b | AUTO | 2,247, 2,259, 2,256 | **2,256** | 3,272, 2,762, 2,957 | 0.4, 0.4, 0.3 | 14/14/14 ; 41/41/34 | 414 | 147 | 37 | 1.091 |
| (b)+(c) 969ce65b | fmtu | 2,253, 2,257, 2,252 | **2,253** | 2,253, 2,260, 2,279 | 0.0, 0.0, 0.0 | 15/15/15 ; 44/43/43 | 140 | 13 | 9 | 1.066 |
| cyclonedds (fresh, wtc_train10) | - | 2,525, 2,528, 2,513 | 2,525 | | | | | | | 4.879 |
| fastdds (fresh, wtc_train10) | - | 32,454, 29,323, 30,376 | 30,376 | | | | | | | 483.226 |

**N2 1 MiB**

| build | arm | per-run p50 (ms) | median p50 | first sample (ms, per run) | left START at (s, per run; RATETRACE st != 0) | trains sent / applied | retx / run (median) | deferred repairs (median) | repair_holds | fwd bytes / payload byte |
|---|---|---|---|---|---|---|---|---|---|---|
| 8d4a5d71 base | AUTO | 65, 68, 62 | **65** | 232, 255, 230 | 4.0, 4.0, 4.0 | 44/44/44 ; 70/73/73 | 1,877 | 30,742 | - | 1.096 |
| 8d4a5d71 base | fmtu | 62, 62, 64 | **62** | 80, 78, 78 | 0.0, 0.0, 0.0 | 45/45/45 ; 74/78/74 | 1,892 | 31,456 | - | 1.101 |
| (b) 2e200dcf | AUTO | 62, 63, 69 | **63** | 214, 231, 239 | 4.0, 4.0, 4.0 | 44/44/44 ; 75/73/76 | 1,914 | 33,305 | - | 1.096 |
| (b) 2e200dcf | fmtu | 66, 62, 59 | **62** | 93, 79, 78 | 0.0, 0.0, 0.0 | 45/45/45 ; 82/82/82 | 1,839 | 28,402 | - | 1.099 |
| (b)+(c) 969ce65b | AUTO | 65, 65, 64 | **65** | 235, 276, 276 | 4.0, 0.2, 0.2 | 44/44/44 ; 72/76/76 | 1,951 | 34,118 | 314 | 1.098 |
| (b)+(c) 969ce65b | fmtu | 62, 62, 62 | **62** | 84, 81, 80 | 0.0, 0.0, 0.0 | 45/45/45 ; 82/82/82 | 1,866 | 31,977 | 296 | 1.100 |
| cyclonedds (fresh, wtc_train10) | - | 160, 159, 160 | 160 | | | | | | | 1.152 |
| fastdds (fresh, wtc_train10) | - | 145, 131, 145 | 145 | | | | | | | 14.837 |

**P3 1 MiB**

| build | arm | per-run p50 (ms) | median p50 | first sample (ms, per run) | left START at (s, per run; RATETRACE st != 0) | trains sent / applied | retx / run (median) | deferred repairs (median) | repair_holds | fwd bytes / payload byte |
|---|---|---|---|---|---|---|---|---|---|---|
| 8d4a5d71 base | AUTO | 637, 630, 622 | **630** | 372, 430, 381 | 0.2, 0.3, 0.2 | 44/44/44 ; 92/93/86 | 460 | 18 | - | 1.061 |
| 8d4a5d71 base | fmtu | 625, 632, 626 | **626** | 323, 322, 550 | 0.0, 0.0, 0.2 | 45/45/45 ; 93/91/99 | 423 | 19 | - | 1.060 |
| (b) 2e200dcf | AUTO | 626, 625, 633 | **626** | 368, 368, 376 | 0.2, 0.3, 0.2 | 44/44/44 ; 115/123/115 | 530 | 49 | - | 1.064 |
| (b) 2e200dcf | fmtu | 626, 626, 627 | **626** | 318, 321, 320 | 0.0, 0.0, 0.0 | 45/45/45 ; 131/121/124 | 414 | 42 | - | 1.059 |
| (b)+(c) 969ce65b | AUTO | 628, 622, 628 | **628** | 404, 377, 422 | 0.3, 0.2, 0.2 | 44/44/44 ; 127/107/115 | 557 | 548 | 35 | 1.064 |
| (b)+(c) 969ce65b | fmtu | 630, 625, 625 | **625** | 320, 329, 321 | 0.0, 0.0, 0.0 | 45/45/45 ; 127/120/123 | 327 | 13 | 12 | 1.056 |
| cyclonedds (fresh, wtc_train10) | - | 911, 871, 857 | 871 | | | | | | | 2.223 |
| fastdds (fresh, wtc_train10) | - | 2,108, 2,321, 2,256 | 2,256 | | | | | | | 106.600 |

**N4 1 MiB**

| build | arm | per-run p50 (ms) | median p50 | first sample (ms, per run) | left START at (s, per run; RATETRACE st != 0) | trains sent / applied | retx / run (median) | deferred repairs (median) | repair_holds | fwd bytes / payload byte |
|---|---|---|---|---|---|---|---|---|---|---|
| 8d4a5d71 base | AUTO | 701, 716, 680 | **701** | 622, 605, 515 | 0.2, 0.4, 0.2 | 44/44/44 ; 68/77/80 | 1,602 | 2,359 | - | 1.094 |
| 8d4a5d71 base | fmtu | 723, 701, 711 | **711** | 785, 460, 754 | 0.7, 0.0, 4.1 | 45/45/45 ; 65/73/65 | 1,882 | 6,913 | - | 1.102 |
| (b) 2e200dcf | AUTO | 704, 686, 702 | **702** | 532, 509, 569 | 0.3, 0.4, 4.0 | 44/44/44 ; 82/91/94 | 1,868 | 5,664 | - | 1.102 |
| (b) 2e200dcf | fmtu | 623, 687, 673 | **673** | 459, 459, 684 | 0.0, 0.0, 0.0 | 45/45/45 ; 81/89/102 | 1,321 | 212 | - | 1.084 |
| (b)+(c) 969ce65b | AUTO | 642, 680, 740 | **680** | 688, 650, 595 | 0.3, 0.2, 0.2 | 44/44/44 ; 100/88/94 | 1,426 | 447 | 108 | 1.088 |
| (b)+(c) 969ce65b | fmtu | 654, 661, 691 | **661** | 498, 475, 699 | 0.0, 0.0, 3.8 | 45/45/45 ; 105/101/93 | 1,464 | 1,135 | 101 | 1.090 |
| cyclonedds (fresh, wtc_train10) | - | 955, 790, 879 | 879 | | | | | | | 1.478 |
| fastdds (fresh, wtc_train10) | - | 3,672, 2,782, 3,603 | 3,603 | | | | | | | 86.858 |

**M2 1 MiB**

| build | arm | per-run p50 (ms) | median p50 | first sample (ms, per run) | left START at (s, per run; RATETRACE st != 0) | trains sent / applied | retx / run (median) | deferred repairs (median) | repair_holds | fwd bytes / payload byte |
|---|---|---|---|---|---|---|---|---|---|---|
| 8d4a5d71 base | AUTO | 358, 380, 360 | **360** | 473, 483, 503 | 0.2, 4.0, 0.3 | 14/14/14 ; 24/19/30 | 312 | 61 | - | 1.072 |
| 8d4a5d71 base | fmtu | 409, 367, 368 | **368** | 527, 367, 361 | 0.0, 0.0, 0.0 | 15/15/15 ; 20/21/27 | 347 | 46 | - | 1.075 |
| (b) 2e200dcf | AUTO | 381, 384, 398 | **384** | 488, 570, 549 | 0.3, 4.0, 0.3 | 14/14/14 ; 24/21/21 | 352 | 63 | - | 1.076 |
| (b) 2e200dcf | fmtu | 349, 346, 359 | **349** | 366, 358, 426 | 0.0, 0.1, 0.0 | 15/15/15 ; 23/29/28 | 341 | 82 | - | 1.075 |
| (b)+(c) 969ce65b | AUTO | 346, 395, 465 | **395** | 521, 446, 513 | 4.1, 0.3, 4.0 | 14/14/14 ; 26/21/17 | 340 | 42 | 16 | 1.075 |
| (b)+(c) 969ce65b | fmtu | 351, 351, 386 | **351** | 385, 403, 477 | 0.0, 0.0, 0.0 | 15/15/15 ; 33/23/33 | 300 | 53 | 26 | 1.072 |
| cyclonedds (fresh, wtc_train10) | - | 866, 870, 865 | 866 | | | | | | | 1.988 |
| fastdds (fresh, wtc_train10) | - | 1,222, 1,222, 1,229 | 1,222 | | | | | | | 33.937 |
