# 2.3.0 burst-cap smoke (ab/algo-2.3 8d4a5d71, burst capped at 64 datagrams): gate failed (2026-12-02)

## Setup
- **Rig:** emulation with `tc netem` on two Raspberry Pi 5s, not real Wi-Fi or 5G. The real `eth0`/`wlan0` were not touched, and the session ended clean.
- **Library:** 8d4a5d71, merged into `ab/wifi-adaptive-s1` as 4718f2df.
- **Smoke:** 13 cells, TickLE arms only, 17:13 to 18:58.
  - P3 1 MiB and P4 128 KiB: 3 runs per arm.
  - 1 MiB S1, S2, P5a, P5b, N4, RS, P6 and 128 KiB P5a, P6, N2, M1: 1 run per arm.
  - DDS arms: the bdec801c full run's fresh CycloneDDS and Fast DDS runs (`wtc_train10_20261202`, 3 runs each).
- **Gate:** everything from before, plus:
  - p50 no worse than **bdec801c**'s full-run p50 (per-run median) by more than max(2 %, 1 ms);
  - P3 1 MiB AUTO retransmissions <= 600 per run (median).
- **Raw data:** `~/rig_results_safe/wtc_train11_20261202`.
- The full benchmark was not started. Nothing was tuned on the rig. Per the coordinator, the P5a A/B runs next.

## 1. Gate
| cell | AUTO p50 | fmtu p50 | 519fd93f AUTO / fmtu | bdec801c (full, per-run median) AUTO / fmtu | verdict |
|---|---|---|---|---|---|
| **P3 1 MiB (3 runs)** | 626 | 626 | 628 / 629 | 630 / 626 | pass; **AUTO retransmissions 354 per run (limit 600; bdec801c 1,018): fixed** |
| P4 128 KiB (3 runs) | 66 | **66** | 66 / 64 | 66 / 63 | **FAIL fmtu by 2-3 ms** |
| S1 1 MiB | 2,246 | 2,254 | 2,281 / 2,280 | 2,251 / 2,261 | pass |
| **S2 1 MiB** | **2,492** | **3,507** | 2,389 / 2,565 | 2,320 / 2,304 | **FAIL both arms** |
| P5a 1 MiB | 883 | 884 | 889 / 883 | 883 / 883 | pass |
| P5b 1 MiB | 866 | 884 | 884 / 884 | 768 / 883 | pass |
| **N4 1 MiB** | **704** | **763** | 741 / 775 | 687 / 732 | **FAIL against bdec801c** (pass against 519fd93f) |
| RS 1 MiB | 304 | 306 | 312 / 315 | 308 / 306 | pass |
| P6 1 MiB | 299 | 301 | 304 / 303 | 299 / 300 | pass |
| **P5a 128 KiB** | **56** | **60** | 84 / 84 | 52 / 50 | **FAIL against bdec801c** (better than 519fd93f) |
| P6 128 KiB | 42 | 42 | 42 / 42 | 42 / 42 | pass |
| N2 128 KiB | 14 | 14 | 15 / 14 | 14 / 14 | pass |
| M1 128 KiB | 42 | 42 | 42 / 42 | 42 / 42 | pass |

- **Delivery:** 0 undelivered, and no pre-match exclusions.
- **Tap bytes:** below both DDS arms in every cell.
- **Re-trains:** present.

## 2. S2 1 MiB: a long repair stall at the start (fmtu), outliers (AUTO)
The rate is not the problem: on both arms it holds 4.1-4.3 Mbit/s on the 4 Mbit/s link. The latency is.

| run | per-sample latency minus the run's median (ms), samples 0-14 | retransmissions | drop trips | re-trains sent / answered |
|---|---|---|---|---|
| **8d4a5d71 fmtu** | **+12,294, +9,228, +6,544, +2,550, +723**, +91, 0, -1,302, -1,300, -1,287, -1,299, -1,298, -1,263, -1,260, +162 | 1,383 | 3 | 13 / 6 |
| 8d4a5d71 AUTO | +1,493, -72, -195, +760, **+3,360**, +1,024, -267, -48, -164, -180, 0, +322, -240, +843, **+2,865** | 902 | 13 | 9 / **1** |
| bdec801c fmtu r1 / r2 / r3 | worst sample +575 / +1,244 / +1,567 | 664 / 673 / 860 | 8 / 6 / 9 | 17 / 6, 12 / 4, 15 / 11 |
| bdec801c AUTO r1 / r2 / r3 | worst sample +1,154 / +2,786 / +984 | 998 / 1,469 / 1,050 | 8 / 30 / 17 | 21 / 15, 16 / 9, 13 / 7 |

- **fmtu:** sample 0 took about 15.8 s. Each following sample waited behind it, so samples 1-5 were late by 9.2, 6.5, 2.6, 0.7 and 0.1 s. From sample 7 on, samples ran at about 2.2 s, roughly 1.3 s *below* the inflated median.
  - This is a repair stall at the start, with the rate unaffected (4.3 Mbit/s throughout).
  - Its retransmissions (1,383) are twice bdec801c's (664-860).
  - S2 is bursty (Gilbert-Elliott loss), and one run per arm is noisy: bdec801c's own runs have outliers up to +2.8 s.
  - But a 12 s head-of-line stall is beyond anything in the earlier S2 runs. It needs the implementer's look at the reader and writer trace (paths below).
- **AUTO:** only 1 of 9 re-trains was answered. The two outliers are +3.4 s at sample 4 and +2.9 s at sample 14.
- **The burst cap (64 datagrams) is above the S links' 40-packet queue.** The implementer's note said the budget settles below the queue on S links as before. Whether it did here is not visible in these counters.

## 3. The other failures
- **N4 1 MiB:** 704 / 763 against bdec801c's 3-run medians 687 / 732, and against 519fd93f's 741 / 775. This is one run against a 3-run median, and N4's per-run spread on earlier builds was 674-842 ms.
- **P5a 128 KiB:** 56 / 60 against bdec801c's 52 / 50. That is still far better than 519fd93f's 84 ms, and P5a 128 KiB has been bimodal throughout (519fd93f per run: 84, 113, 84).
- **P4 128 KiB fmtu:** 66 ms on the 3-run median against 64 (519fd93f) and 63 (bdec801c). AUTO is 66 against 66 / 66.

## 4. Files for the implementer
`~/rig_results_safe/wtc_train11_20261202/smoke/S2/rl1m/rel_large/S2/r1_tickle-ad-fmtu_A.*` and `r1_tickle-ad_A.*`. Each has the reader's `.far`, the writer's `.near`, the pcaps, the tap counters and `.meta`.
