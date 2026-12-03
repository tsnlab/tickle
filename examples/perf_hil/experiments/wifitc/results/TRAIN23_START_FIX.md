# 2.3.0 START fix (ab/algo-2.3-start de3a0c55): frequency checks, smoke and S1 check (2026-12-03)

## Setup
- **Rig:** emulation with `tc netem` on two Raspberry Pi 5s, not real Wi-Fi or 5G. The real `eth0`/`wlan0` were not touched.
- **de3a0c55 is 2e200dcf plus:**
  - an application-limited round can no longer set the delivery estimate from zero;
  - START's overshoot cut stops at start rate / 4.
- **Raw data:** `~/rig_results_safe/wtc_s2collapse_20261203`, `wtc_start_20261203` (frequency check, smoke, `freq.txt`, `gate.txt`) and `wtc_s1collapse_20261203`.
- **Collapse definition** (`wtc_collapse.py`): in the first 20 s, the paced rate stayed below 1 Mbit/s for 3 s or more, or a sample was abandoned from the send ring. A slow first sample alone is not a collapse; on S2's bursty loss it also happens on the earlier builds through repair delay.
- **Correction:** RATETRACE `st` is the rate controller's state. "st = 1" means it left START, not that a train estimate is in force. The earlier reports have been corrected (2cef704a, 1db2a4a1).

## 1. Start-up collapse counts (1 MiB, both TickLE arms, builds interleaved round by round)
| build | S2 (interleaved checks) | S1 | earlier S2 runs |
|---|---|---|---|
| 8d4a5d71 | 0 of 8 | - | 0 of 6 (S2 A/B base) |
| bdec801c | - | - | 0 of 6 (settle), 0 of 6 (full) |
| 2e200dcf | **1 of 8 + 1 of 8** | 0 of 8 | **1 of 6** (settle) |
| de3a0c55 | **0 of 8** (+ 0 of 6 in the smoke) | 0 of 8 | - |

- **The S2 collapse is gone on de3a0c55.** On 2e200dcf it happened in 3 of 22 S2 runs. Its cause: START took a ~2 s idle-inflated first round (23 kbit/s) as the delivery estimate and cut to it.
- **The S1 collapse of the de3a0c55 smoke** (below) did not recur in 8 interleaved S1 runs on either build. It is a rare start-up event on both builds, not specific to de3a0c55.

## 2. Smoke on de3a0c55 (44 TickLE runs, 06:40-08:38): gate failed
| cell | arm | p50 | reference | notes |
|---|---|---|---|---|
| **S1 1 MiB** | AUTO | **2,503 ms, 2 undelivered** | bdec801c 2,251, limit 2,304 | start-up collapse (below) |
| M2 1 MiB | AUTO | 377 (3 runs) | bdec801c 361 | |
| N2 128 KiB | AUTO | 16 | 14 | |
| N4 1 MiB | AUTO | 723 (1 run) | 687 | |
| P5b 1 MiB | AUTO | 883 (1 run) | 850 | |
| P5a 128 KiB | fmtu | 56 | 50 | **accepted exception** (coordinator, 2026-12-03); goes to the user as a trade-off |

- **Passing:** P3 1 MiB AUTO retransmissions 466 per run (limit 600). All other cells passed.

**The S1 AUTO collapse:**
1. From round 2, START's delivery readings came in at 6.9-7.7 Mbit/s on the 4 Mbit/s link. They are inflated: 17 units held in 27 ms.
2. START drove the rate to 8-10 Mbit/s into the 40-packet queue. The rtt rose from 12 to about 175 ms.
3. The queue guard and drain then held the rate at 0.6-0.8 Mbit/s for about 10 s, with the rtt staying near 175 ms.
4. Samples 1 and 4 were abandoned from the send ring.

The implementer showed that 2e200dcf's own S1 smoke run started the same way and just did not collapse. de3a0c55 behaves like 2e200dcf from round 2 on.

## 3. Next
- **The implementer's S1 fix is aa394c1e** on `ab/algo-2.3-start2`, on top of de3a0c55:
  - START ignores a round whose newest rtt is over 2x RTprop;
  - START ignores a reading over 125 % of the previous one while repairs are about;
  - queue trips within one drain cannot cut the bandwidth estimate below half its value when the drain began.
- **Its run started at 09:05** (`launch_start2.sh`):
  1. Frequency check: S1 and S2 1 MiB, both arms, 4 rounds each, interleaved with 2e200dcf, pcaps on. Pass: 0 collapses and 0 undelivered.
  2. The 44-run smoke with the same gate. P5a 128 KiB fmtu stays the exception; single-run AUTO misses on N4, P5b and N2 are re-gated with 3 runs.
  3. On a pass, the 180-run full benchmark.
- **Tail report** (coordinator, 2026-12-03): p50 / p99 / max per cell against 2e200dcf and bdec801c, report only.
- `ab/algo-2.3` stays at 2e200dcf until the smoke on aa394c1e passes.
