**Correction (2026-12-03):** the column earlier labelled "start-up train in force at" is the time of the first RATETRACE round with st != 0, i.e. when the rate controller left its START state. It is not when a train estimate came into force (st is the controller state, not a train flag). The p50, retransmission and counter figures are unaffected.

# 2.3.0 fix (b) (ab/algo-2.3 2e200dcf): smoke, re-gate and S2 settle; the gate failed on a start-up collapse (2026-12-03)

## Setup
- **Rig:** emulation with `tc netem` on two Raspberry Pi 5s, not real Wi-Fi or 5G. The real `eth0`/`wlan0` were not touched.
- **Build:** `ab/algo-2.3` = 2e200dcf. The implementer fast-forwarded it after the coordinator approved it in the implementer's own session.
- **Runs:**
  - Smoke: 44 TickLE runs, 02:24-04:23.
  - Re-gate: N4 1 MiB, P5b 1 MiB and P5a 128 KiB, 3 runs per arm, 04:24-05:27.
  - S2 settle: 05:27-05:47. The Pis were rebuilt with the bench printing `burst_budget` / `cur_burst` (47d1ed51). bdec801c's library was built with the same bench. S2 1 MiB ran 3 rounds per arm on each build, interleaved.
- **Raw data:** `~/rig_results_safe/wtc_train12_20261203`, `wtc_regate_2e20_20261203` and `wtc_s2settle_20261203` (`gate2.txt`).
- The full benchmark was not started.

## 1. What cleared
- **P3 1 MiB AUTO retransmissions:** 361 per run (limit 600). It was 1,018 on bdec801c.

**Pooled per-run p50 medians against bdec801c** (limit max(2 %, 1 ms)):

| cell | arm | 2e200dcf runs | 2e200dcf median | bdec801c runs | bdec801c median | verdict |
|---|---|---|---|---|---|---|
| S2 1 MiB | fmtu | 9 | **2,327** | 7 | 2,322 | **pass** |
| S2 1 MiB | AUTO | 9 | 2,323 | 7 | 2,320 | pass on latency, **3 undelivered** (section 2) |
| M2 1 MiB | fmtu | 6 | 354 | 3 | 355 | pass (519fd93f: 357) |
| N4 1 MiB | AUTO | 4 | 674 | 4 | 687 | pass |
| N4 1 MiB | fmtu | 4 | 673 | 4 | 732 | pass |
| P5b 1 MiB | AUTO | 4 | 847 | 4 | 866 | pass |
| P5b 1 MiB | fmtu | 4 | 869 | 4 | 883 | pass |
| P5a 128 KiB | AUTO | 4 | 52 | 4 | 53 | pass |
| **P5a 128 KiB** | **fmtu** | 4 | **55** | 4 | 51 | **accepted exception** (coordinator, 2026-12-03) |

- **The P5a 128 KiB forced-MTU exception** is a known trade for the P3 retransmission fix and **goes to the user as a trade-off before any landing decision**. The cell still beats CycloneDDS (113 ms) and 519fd93f (84 ms).
- **The 64-datagram cap does not act on S2:** at the end of the 12 new S2 runs, `burst_budget` was 17-48 on 2e200dcf and 24-48 on bdec801c. This is the end-of-run value, not the peak.
- **P5a 1 MiB against CycloneDDS** is not winnable with the current design (see the 2026-12-03 A/B report). There is no "wins everywhere" claim.

## 2. What failed: a start-up collapse on S2 1 MiB AUTO (2e200dcf, settle round 2)
- **Samples lost:** samples 1, 2 and 3 were abandoned from the writer's send ring (`large_tail_abandoned=3`). Sample 0 took 19.9 s; sample 1 took 7.3 s (the latency is recorded although the sample counts as abandoned).
- **The rate collapse:** at t = 0.16 s (the second writer round) the delivery estimate was 150 kbit/s and the rate 100 kbit/s on the 4 Mbit/s link, about 1/40 of capacity.
  - It stays at 0.1-0.2 Mbit/s until about 17 s, then 3.4 Mbit/s at 20 s and 4.1-4.3 from 28 s.
  - Counters: trains 11 sent / 8 applied; re-trains 8 sent / 2 answered; 715 deferred repairs; 919 retransmissions.
- **How rare:** 1 of 9 S2 runs on 2e200dcf. It was never seen in the 13 S2 runs of 8d4a5d71 or the 7 of bdec801c.
- **Cause (corrected 2026-12-03, from the implementer's reading of the pcap and RATETRACE): not fix (b), and no train was involved.**
  - There is no TRAIN heartbeat and no train answer in the first 3 s of the pcap. AUTO sends no train while the hybrid layer is still measuring the reader.
  - The first writer round spans the ~2 s idle before the first publish (2,062 ms, 41 sent, 4 held), so it reads 23 kbit/s. With the bandwidth estimate still at zero, that idle-inflated reading was taken.
  - In the next round, START's overshoot guard (8 Mbit/s against a 150 kbit/s reading) moved the controller to its steady state (st = 1) at 100-150 kbit/s.
  - Probes then climbed 25 % at a time with no trains, taking about 17 s, and samples 1-3 overflowed the send ring.
  - This START path predates 2.3.0; 2e200dcf does not touch it.
  - My first reading (a train answered with too long a span) was wrong: I had taken st = 1 to mean a train in force.
- **Fix candidate (implementer, model only until decided):** a round that mostly spans idle time may not set the bandwidth estimate from zero (or a sample's first round starts at its first send), and START's overshoot drop never goes below a floor tied to the start rate. My two train-side proposals do not apply.
- **Next:** a frequency check is running, S2 1 MiB, 2e200dcf against 8d4a5d71, 4 rounds per arm interleaved, pcaps on.
