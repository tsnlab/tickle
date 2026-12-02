**Correction (2026-12-03):** the column earlier labelled "start-up train in force at" is the time of the first RATETRACE round with st != 0, i.e. when the rate controller left its START state. It is not when a train estimate came into force (st is the controller state, not a train flag). The p50, retransmission and counter figures are unaffected.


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
