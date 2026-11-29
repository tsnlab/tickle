# Packet-train smoke rerun on the fix cfca6eeb: gate failed again, 3 of 20 (2026-11-30)

`tc netem` on two Raspberry Pi 5s, with the same 20-run smoke, the same gate and the same harness as on 2026-11-28 (TickLE arms with `TT_UDP_OFFLOAD=0`). The library is `ab/algo-impl` cfca6eeb, merged into `ab/wifi-adaptive-s1` as 3bb49d10. Raw data is in `~/rig_results_safe/wtc_train2_20261129/` (`smoke/`, `base448/`, `ctrl448/`, `gate.txt`). The full run was **not** started.

## 1. Gate
**17 of 20 runs pass, against 14 of 20 on 19535591.**
- Every AUTO run delivers 15/15 with no collapse.
- Forced MTU at 128 KiB delivers 15/15.
- Forced MTU at 1 MiB still fails on S1 (6/15), the rate step (10/15) and P7 (9/15).

| cell (1 run each) | AUTO: delivered / queue trips / drop trips / final rate (Mbit/s) | forced MTU: same |
|---|---|---|
| M1 1 MiB | 15/15 / 0 / 4 / 28.9 | 15/15 / 2 / 2 / 29.0 |
| N2 1 MiB | 15/15 / 0 / 21 / 77.7 (block 14) | 15/15 / 1 / 39 / 198.7 |
| P7 1 MiB | 15/15 / 20 / 45 / 25.6 | **9/15 / 103 / 17 / 0.6** (block 13) |
| rate step 1 MiB | 15/15 / 0 / 16 / 29.0 | **10/15 / 97 / 15 / 0.9** (block 16) |
| S1 1 MiB | 15/15 / 0 / 10 / 3.7 | **6/15 / 96 / 0 / 0.6** (block 12) |
| rate step 128 KiB | 15/15 / 2 / 2 / 28.9 | 15/15 / 15 / 3 / 35.5 (block 11) |
| S1 128 KiB | 15/15 / 5 / 0 / 3.9 | 15/15 / 33 / 2 / 8.1 (block 7) |
| M1 / N2 / P7 128 KiB | 15/15 / 0-2 / 1-4 / 24-193 | 15/15 / 0-1 / 0-6 / 24-193 |

`train_rejected` is 0 in every run, and `train_bad` is 0 in every forced-MTU run, even where `train_block` is 7-16.

**What the fix solved:** there is no overshoot above the link any more on M1 or N2. The 1.45x overshoot of 19535591 is gone, and AUTO no longer collapses on any cell.

## 2. The N2 floor risk (1 MiB, 1 run each)
| build | delivered | final rate (Mbit/s) | drop trips | retransmitted |
|---|---|---|---|---|
| ADAPTIVE 448b685f | 15/15 | 138.9 | 17 | 1,153 |
| new, forced MTU | 15/15 | 198.7 | 39 | 1,133 |
| new, AUTO | 15/15 | 77.7 | 21 | 1,093 |

**The floor did not cost extra repairs on N2.**

## 3. Control: forced MTU on 448b685f, which has no trains (same three cells, 1 MiB)
| cell | 448b685f forced MTU (no trains) | new forced MTU |
|---|---|---|
| S1 | **15/15**, 13 queue trips, 12 drop trips, 4.0 Mbit/s, rate 4.0 throughout | 6/15, 96 / 0, 0.6 |
| rate step | **15/15**, 15 / 69, 11.2; falls to 1.5 at 36 s, **back at 44 Mbit/s at 48 s** | 10/15, 97 / 15, 0.9; 0.4-0.9 from 30 s to the end |
| P7 | **15/15**, 4 / 65, 25.2; dips to 0.6 at 12 s, back at 26.1 by 20 s | 9/15, 103 / 17, 0.6; 0.4-0.9 from 30 s to the end |

**This is a library cause:** forced MTU without trains holds S1 and recovers after every dip. The collapse that never recovers is the new train code.

## 4. The trace (publisher RATETRACE, S1 1 MiB, forced MTU, new build)
1. **The first round puts 42 datagrams in flight into a 40-packet queue.** In 61 ms, `units_sent` is 62 and `held` is 20. That is the train (K ≥ 16) plus a full paced round at 3.86 Mbit/s.
2. **The queue fills.** The first round-trip sample is 123 ms, and the next ones are 135 and 172 ms, against an `rtprop` of 11.5 ms.
3. **The rate collapses within 0.7 s.** It goes 3.86, 2.90, 2.52, 1.94, 1.43, 1.12 and then 1.02 Mbit/s by 0.68 s.
4. **The guard holds on a stale reading.** From 0.68 s to at least 1.19 s, `rtt_last_us` stays at exactly 172,402 while `qover` = 1. The queue should drain at 1 Mbit/s on a 4 Mbit/s link.
5. **It never recovers.** The rate stays at 0.5-1.4 Mbit/s for the whole run, `qover` is set in 44 % of 510 rounds, and units sent minus units held has a median of 14 (448b685f forced MTU: 4).

On AUTO for the same cell, the first round-trip sample is 25 ms and `qover` stays 0.

**Rate step:** the new build sits at 29 Mbit/s and follows the step down to 4 Mbit/s (3.9). At 30 s it falls to 0.8 and never climbs back, although the link returns to 30 Mbit/s at 40 s. Trains are blocked at the end (`train_block` 16) with `train_bad` 0. The floor needs a round that delivers at least half of the train's estimate, which a collapsed rate can never produce.

## 5. Proposal sent to the implementer
- **(a)** Count the train's K datagrams against the first round's allowance, instead of sending K plus a full round (42 in flight on S1).
- **(b)** Keep the queue guard off for every unit sent while the train's backlog drains, not only the train's own units. That is until the train end plus K x size / estimate, or the first ACKNACK after the train.
- **(c)** Expire the guard's `qover` when its round-trip sample has not been refreshed (`rtt_last` was fixed at 172 ms for at least 0.5 s while `qover` stayed 1).
- **(d)** Find why `train_block` is 7-16 while `train_bad` is 0, and let a blocked link get a recovery train after a guard collapse.
- **(e)** Arm the floor on the train's own reading, or re-probe with a train, because a collapsed rate can never meet the "half delivered" condition.

The smoke has to be rerun on the next build before any full run.
