# 2.3.0 smoke on the three fixes (ab/algo-2.3 bdec801c): gate failed on 1 cell, P4 128 KiB, both arms (2026-12-02)

- **Rig:** emulation with `tc netem` on two Raspberry Pi 5s, not real Wi-Fi or 5G. The real `eth0`/`wlan0` were not touched, and the session ended clean.
- **Library:** `ab/algo-2.3` bdec801c = 813a6058 + 52d75e0f (a train's estimate carried over a missed train) + edd5feec (the loss-aware share capped at 105 %; one sample at 100 % after a guard trip) + bdec801c (lost trains do not count toward the stop). Merged into `ab/wifi-adaptive-s1`.
- **Smoke:** the same 10 cells, scorer and tap counts as before. TickLE arms were run 23:17-00:17. The DDS arms are the 2026-12-01 evening's fresh runs (`wtc_train7_20261201`).
- **Gate (2026-12-01 rules):**
  - 0 undelivered, excluding samples published before the reader matched. These are excluded only with evidence and shown in the column "pre-match (excluded)" (`wtc_prematch.py`); a sample sent and then lost or abandoned still counts.
  - S1 1 MiB p50 <= 2,304 ms.
  - p50 no worse than 519fd93f by more than max(2 %, 1 ms).
  - Tap forward bytes per delivered byte <= both DDS arms.
  - Re-trains present.
- **Raw data:** `~/rig_results_safe/wtc_train9_20261201`. The full benchmark was **not** started. Nothing was tuned on the rig.

## 1. Gate
| cell | AUTO p50 | fmtu p50 | 519fd93f AUTO / fmtu | 813a6058 AUTO / fmtu | undelivered / pre-match | verdict |
|---|---|---|---|---|---|---|
| S1 1 MiB | 2,262 | 2,268 | 2,281 / 2,280 | 2,261 / 2,250 | 0 / 0 | pass |
| S2 1 MiB | 2,357 | 2,275 | 2,389 / 2,565 | 3,261 / 2,645 | 0 / 0 | **pass, fixed** |
| P5a 1 MiB | 883 | 834 | 889 / 883 | 883 / 813 | 0 / 0 | pass |
| P5b 1 MiB | 883 | 883 | 884 / 884 | 883 / 883 | 0 / 0 | pass |
| P3 1 MiB | 633 | 625 | 628 / 629 | 625 / 632 | 0 / 0 | pass (+0.8 %) |
| N4 1 MiB | 680 | 665 | 741 / 775 | 651 / 696 | 0 / 0 | pass |
| P5a 128 KiB | 56 | 52 | 84 / 84 | 59 / 47 | 0 / 0 | pass |
| P6 128 KiB | 42 | 42 | 42 / 42 | 43 / 42 | 0 / 0 | pass |
| **P4 128 KiB** | **76** | **70** | 66 / 64 | 63 / 63 | 0 / 0 | **FAIL both arms** (+15 % / +9 %) |
| N2 128 KiB | 14 | 14 | 15 / 14 | 14 / 14 | 0 / 0 | pass |

- **Forward bytes per delivered byte:** TickLE 1.050-1.173 in every cell, below both DDS arms. The closest cell is N2 128 KiB, 1.050 against CycloneDDS 1.054.
- **Re-trains:** present in every TickLE run.
- **Pre-match:** no sample was excluded in this smoke.

## 2. S2 1 MiB (per-sample delivery and counters)
| arm | delivered | first_index / missing_after_first | trains sent / applied | re-trains sent / answered | skips | tail abandoned | retransmissions | drop trips |
|---|---|---|---|---|---|---|---|---|
| AUTO | 15/15 (indexes 0-14) | 0 / 0 | 14 / 17 | 15 / 7 | 0 / 0 | 0 | 999 (813a6058: 2,774) | 15 (58) |
| fmtu | 15/15 (indexes 0-14) | 0 / 0 | 15 / 20 | 17 / 7 | 0 / 0 | 0 | 632 (1,464) | 3 (13) |

There was no train stop: `train_skips` is 0. The forced-MTU overshoot is gone: drop trips 3, against 13 on 813a6058.

N4 1 MiB for comparison:
- **AUTO:** 1,567 retransmissions (813a6058: 3,290); 37 of 55 re-trains answered.
- **fmtu:** 1,941; 31 of 54 re-trains answered.

## 3. P4 128 KiB: slower in the middle of the run, not in the schedule phase
| run (P4 128 KiB) | p50 | first / last sample | retransmissions | drop trips | rate/cap: < 0.9 / 0.9-1.1 / > 1.1 |
|---|---|---|---|---|---|
| bdec801c AUTO | **76** | 280 / 42 | 36 | 19 | 43 % / 36 % / 22 % |
| bdec801c fmtu | **70** | 293 / 42 | 43 | 24 | 40 % / 60 % / 0 % |
| 813a6058 AUTO | 63 | 282 / 41 | 46 | 30 | 69 % / 25 % / 6 % |
| 813a6058 fmtu | 63 | 293 / 41 | 45 | 26 | 38 % / 62 % / 0 % |
| 519fd93f AUTO r1 / r2 / r3 | 72 / 66 / 65 | 280-281 / 42-52 | | | |
| 519fd93f fmtu r1 / r2 / r3 | 63 / 65 / 64 | 293-303 / 42-47 | | | |

- **Not the sample timing:** in every run the samples sit at the same place in the 5 s step grid (median 2.92-3.0 s after a step), so the shift is not run-to-run timing against the schedule.
- **Same first and last samples, slower middle:**
  - The first sample (about 280-293 ms) and the last (42 ms) are the same in every build. The samples in between are about 7 ms slower on bdec801c, which moves the p50.
  - Retransmissions and drop trips are lower than on 813a6058, so the link is used more cautiously. P4 has steps up as well as down.
  - The two new rules that hold the rate back are the 105 % share cap and the carry-over that keeps the last train estimate in force for one more sample. The carry-over's known cost is that probing up starts one sample later after a rise; edd5feec caps the rounds that used to run above the estimate. Which of the two moves P4 is not visible from these counters.
- **Noise:** AUTO's 76 ms is just above 519fd93f's own spread (65-72). fmtu's 70 ms is clearly outside it (63-65).
- **The proposal to the implementer** is in their message, not in this report.
