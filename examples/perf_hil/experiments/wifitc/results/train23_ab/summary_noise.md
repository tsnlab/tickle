**Correction (2026-12-03):** the column earlier labelled "start-up train in force at" is the time of the first RATETRACE round with st != 0, i.e. when the rate controller left its START state. It is not when a train estimate came into force (st is the controller state, not a train flag). The p50, retransmission and counter figures are unaffected.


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
