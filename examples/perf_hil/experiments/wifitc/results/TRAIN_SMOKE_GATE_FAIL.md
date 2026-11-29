# Packet-train smoke gate failure (2026-11-28), diagnosis (2026-11-29)

**Emulation with `tc netem` on two Raspberry Pi 5** (netns + GRE tap; real `eth0`/`wlan0` untouched; Pis clean). Library `ab/algo-impl` 19535591 merged into `ab/wifi-adaptive-s1` (tree `2198d17c`; harness: the bench's RESULT line prints `train_samples / train_applied / train_rejected / train_block / train_bad / train_est_bps`). Smoke: 20 runs (rate step 30 -> 4 -> 30 Mbit/s, N2, P7, S1, M1; 1 MiB and 128 KiB; arms `tickle-ad` = AUTO fragmentation, `tickle-ad-fmtu` = forced MTU), 60 s each, TickLE arms with `TT_UDP_OFFLOAD=0` (sendmmsg, no GSO), raw data `~/rig_results_safe/wtc_train_smoke_20261128`; a diagnostic run with packet captures `~/rig_results_safe/wtc_train_diag_20261129`. The full run was **not** started.

## 1. The gate result
6 of 20 runs failed: delivery 13, 8, 8, 9, 7 of 15 for `tickle-ad-fmtu` at 1 MiB (M1, N2, P7, rate step, S1) and 14 of 15 for `tickle-ad` at 1 MiB S1. The train counters moved in every run (`train_samples` 3-14, `train_applied` 2-13), so trains were sent, answered and read.
| cell | ADAPTIVE 448b685f (no trains; earlier runs, median) queue trips / drop trips / final rate Mbit/s | new AUTO (1 run) | new forced MTU (1 run) |
|---|---|---|---|
| S1 1 MiB | 10 / 12 / 4.0 (3 runs, 15/15) | 17 / 55 / 4.0 (14/15) | **83 / 3 / 1.0 (7/15)** |
| M1 1 MiB | 6 / 32 / 22.9 (3 runs, 15/15) | 2 / 26 / 6.7 (15/15) | **33 / 21 / 0.8 (13/15)** |
| rate step 1 MiB | 19 / 92 / 29.1 (12 runs) | 16 / 52 / 19.9 | **47 / 21 / 0.8 (9/15)** |
| rate step 128 KiB | 2 / 3 / 30.5 (5 runs) | 2 / 4 / 21.7 | **20 / 3 / 0.9** (15/15) |
| P7 1 MiB | 25 / 148 / 26.1 (3 runs) | 0 / 60 / 29.3 | **82 / 28 / 0.8 (8/15)** |
| N2 1 MiB | 1 / 64 / 29.0 (3 runs) | 1 / 53 / 95.0 | **51 / 8 / 0.5 (8/15)** |
| M1 / P7 / N2 128 KiB | 1-5 / 1-6 / 21-25 | 0-2 / 2-4 / 15-26 | 0-6 / 2-4 / 22-36 (15/15) |
**The undelivered samples are a consequence, not loss:** at 0.5-1 Mbit/s a 1 MiB sample takes 8-16 s, and the subscriber stops 8 s after the last publish.

## 2. What the traces show (RATETRACE of the publisher, rate every ~4 s; Q = queue guard on in that round, D = drain)
- **M1 1 MiB forced MTU:** 0 s 29.0, 4 s 38.3, 8 s 34.3, 12 s 15.3 Q, 16 s 15.5 Q, 20 s 11.1 D, 24 s 39.7 Q, 28 s 15.3 Q ... 40 s 43.5, **44 s 7.3 D, 48 s 0.7 Q, 52 s 0.8, 56 s 0.6, 60 s 0.6 D** on a static 30 Mbit/s link; queue guard on in 45 % of 419 rounds.
- **Rate step 128 KiB forced MTU:** 29.0, 43.5, 29.0 Q, 28.9, 43.4, **then the step down to 4 Mbit/s at 20 s: 3.9, 3.9, 3.9 Q, 1.4 QD, 0.9 Q, 0.9, 0.7 D, 0.8, 0.5 D**: it falls below the 4 Mbit/s link and does not come back when the link returns to 30 Mbit/s at 40 s.
- **N2 1 MiB forced MTU:** 203.6, 228.5, 228.7, 228.9, then the first blockage: **8.9, 4.9 Q, 0.6 QD, 0.5 QD, 0.4 D ... 0.5 D** to the end (the link is at 200 Mbit/s most of the time).
- **P7 1 MiB forced MTU:** 8.0, 18.3, 18.4, 4.9, **1.0 QD, 0.7 D, 1.3 Q ... 0.7-0.9** to the end.
- **S1 1 MiB forced MTU:** 3.86 Mbit/s at the first round, queue guard and drain from round 2, **1.3 Mbit/s from 0.5 s on and 0.5-1.5 Mbit/s for the whole run**; the queue guard on in 38 % of 496 rounds, units sent minus units held 13-20 for most of the run (448b685f on the same cell: about 4).
- **The train measurement itself is right on the rig:** in the diagnostic run (M1, forced MTU, 1 MiB, 5 samples, captures at both taps) each sample's head of 19-23 datagrams reaches the receiver at 392-410 us spacing (ideal 402 us at 30 Mbit/s, the shaper's), and the train estimate applied was 30.5 Mbit/s (3 trains, 3 applied, none rejected); that short run did not collapse (rate 23.5, BtlBw 31.3 Mbit/s, 5 queue trips).
- **Over the cap:** the forced-MTU arm's rate sits above the link before the collapse: 38-43.5 Mbit/s on the 30 Mbit/s M1 and rate-step links, 228.5-228.9 Mbit/s on N2's 200 Mbit/s.

## 3. Library cause or rig cause
**Library (the packet train interacting with the existing controller), on the evidence:**
1. **Overshoot after a train:** the rate goes to about 1.45x the train's estimate (43.5 against a 30.5 Mbit/s train estimate; 228.9 against 200 Mbit/s), which builds a queue and trips the queue guard (queue trips 3-10x the no-train build's on the same cells, while drop trips are normal or lower). The 1.5x step allowed by the filter (28.2: "above it, up to 1.5 x the last estimate at once") or the BtlBw/probe gain stacked on the train estimate are the candidates; which one is not visible in these counters.
2. **Collapse below the link after a capacity drop or a guard cascade:** once the guard and drain cut the rate, BtlBw follows the lowered paced rate (the earlier ratchet), and the rate sinks to 0.4-0.9 Mbit/s, below every link's capacity (4-200 Mbit/s).
3. **No way back:** after the collapse a train that reads the real capacity is 16-60x the collapsed estimate and is refused by the plausibility bound (above 16 x the last estimate; `train_rejected` 2-8 in the N2 and rate-step runs), the queue trips that a train's burst itself causes in the next sample count trains as "bad" and block them for 16 samples (`train_block` 13-16 at the end of the rate-step, P7, S1 and N2 runs), and the 12 s probe hold after an applied train (`train_fresh_until`) delays the probes.
4. The AUTO arm (no train until the hybrid transport has measured the reader) shows the same mechanism milder: lower final rates than 448b685f on M1 (6.7 against 22.9 Mbit/s) and the rate step (19.9 against 29.1), trains blocked (`train_block` 7-16) and one sample short on S1.
**Rig:** (a) the S profiles' netem queue is 40 packets, smaller than the 100 packets the design's burst bound assumes (28.2), so a 20-datagram train is half the queue on S1/S2 (more queue and drop trips there); (b) everything else is as for the earlier baselines (netem, `TT_UDP_OFFLOAD=0`, spacing verified: the train head arrives at the shaper's spacing; the GSO artefact of the probe study does not apply). The failure appears on M1 (queue 100) and N2 (queue 500) as well, so the rig's small S queue is not the cause. **Model:** DESIGN 28.4 lists the estimator over a real rate step and a real loss pattern as not tested; no model prediction for these cells was available to compare.

## 4. Fix proposal sent to the implementer (summary)
(1) Cap the rate after a train at the train's estimate (no 1.5x stacking with the probe/BtlBw gain; never above the cap or the latest train estimate); (2) do not count the queue / drop guard trips in the sample right after a train as "bad train" evidence (the train's own burst causes them) or require them to persist beyond the train's drain time; (3) make the plausibility bound relative to the cap or the highest recent BtlBw, not only the last (collapsed) estimate, so a train can lift a collapsed estimate; (4) give the guard-driven decrease a floor at a fraction of the latest accepted train estimate (e.g. 25 %, as the prior floor) so BtlBw cannot ratchet down below the link while trains read the link; (5) on the S profiles bound K by the queue (40 packets: K <= 20, ideally 10-16) or measure on M only until that bound exists. Re-run the 20-run smoke on the fixed build before the full run.
Not changed: no library change by me, no merge, no tag. The full benchmark waits for a fixed build and for your instruction.
