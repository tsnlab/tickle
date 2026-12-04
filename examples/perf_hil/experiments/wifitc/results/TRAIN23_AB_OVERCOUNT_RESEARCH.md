# Research A/B: overcount spread change (ab/algo-2.3-oc-a f0985441, research only) vs ab/algo-2.3 = 7fb539cc (2026-12-04)

## Setup
- **Rig:** emulation with `tc netem` on two Raspberry Pi 5s, not real Wi-Fi or 5G. The real `eth0`/`wlan0` were not touched.
- **Candidate:** f0985441 = 7fb539cc + only the library part of the spread-overcount change. It is research only, not a candidate.
- **Base:** the Pis' 7fb539cc build. The launcher checked that the default binary equals the 7fb539cc build. The status line's "vs aa394c1e" is a stale label in the launcher template; the comparison is against 7fb539cc.
- **Runs:** P5a, P5b, S2, N4, P6 1 MiB, both TickLE arms, 3 runs each, interleaved, pcaps on, 12:19-15:22. 60 runs.
- **DDS columns:** the fresh CycloneDDS / Fast DDS runs of `wtc_train10_20261202`.
- **Raw data:** `~/rig_results_safe/wtc_ab_ocres_20261204`.

## Summary
1. **P5a 1 MiB, the target cell:**
   - **p50:** AUTO 856, fmtu 850 ms on f0985441, against 883 / 883 on 7fb539cc and 842 for CycloneDDS. Closer, but still above CycloneDDS.
   - **Tails:** better. p99 1,371 / 1,466 against 1,632 / 1,758; max 1,497 / 1,657 against 1,815 / 1,975. Still above CycloneDDS's 1,151 / 1,196.
2. **Other gains:**
   - P5b 1 MiB AUTO tail: p99 1,151 vs 1,314 ms.
   - P6 1 MiB AUTO tail: max 3,463 vs 11,149 ms.
   - S2 1 MiB fmtu tail: max 3,266 vs 4,698 ms.
3. **Costs (tail flags):**
   - N4 1 MiB AUTO max: 1,956 vs 1,289 ms.
   - P6 1 MiB fmtu p99: 4,325 vs 3,157 ms.
4. **S2 1 MiB AUTO start-up collapse on both builds, one run each:**
   - **7fb539cc (now ab/algo-2.3):** r1 had 3 samples undelivered and a max of 18.6 s.
   - **f0985441:** r3 had 4 undelivered and a max of 20.8 s.
   - **Earlier S2 AUTO runs on 7fb539cc:** none in 6 (full) + 3 (smoke) + 9 (A/Bs).
   - So **7fb539cc's S2 1 MiB AUTO start-up still collapses occasionally, with lost samples: here 1 of 3 runs; overall 1 of 21 S2 AUTO runs so far.** It is a known issue for the user.

## Tables (p50 / p99 / max, ms)
| cell | arm | cand runs: p50 / p99 / max ms | winner runs: p50 / p99 / max | tail flag |
|---|---|---|---|---|
| P5a 1 MiB | AUTO | 3: 856 / 1,371 / 1,497 | 3: 883 / 1,632 / 1,815 | - |
| P5a 1 MiB | fmtu | 3: 850 / 1,466 / 1,657 | 3: 883 / 1,758 / 1,975 | - |
| P5b 1 MiB | AUTO | 3: 883 / 1,151 / 1,325 | 3: 882 / 1,314 / 1,558 | - |
| P5b 1 MiB | fmtu | 3: 883 / 1,047 / 1,933 | 3: 883 / 1,329 / 1,796 | - |
| S2 1 MiB | AUTO | 3: 2,377 / 20,793 / 20,793 | 3: 2,385 / 18,624 / 18,624 | - |
| S2 1 MiB | fmtu | 3: 2,292 / 3,266 / 3,266 | 3: 2,314 / 4,698 / 4,698 | - |
| N4 1 MiB | AUTO | 3: 670 / 1,274 / 1,956 | 3: 672 / 1,096 / 1,289 | **max 1,956 vs 1,289** |
| N4 1 MiB | fmtu | 3: 684 / 1,508 / 1,585 | 3: 657 / 1,313 / 1,542 | - |
| P6 1 MiB | AUTO | 3: 299 / 3,170 / 3,463 | 3: 299 / 7,151 / 11,149 | - |
| P6 1 MiB | fmtu | 3: 299 / 4,325 / 5,559 | 3: 299 / 3,157 / 5,456 | **p99 4,325 vs 3,157; ** |

| cell | cand AUTO | cand fmtu | CycloneDDS | Fast DDS | p99 / max vs both DDS |
|---|---|---|---|---|---|
| P5a 1 MiB | 856 / 1,371 / 1,497 | 850 / 1,466 / 1,657 | 842 / 1,151 / 1,196 | 1,325 / 8,326 / 8,550 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| P5b 1 MiB | 883 / 1,151 / 1,325 | 883 / 1,047 / 1,933 | 918 / 1,108 / 1,158 | 3,927 / 9,025 / 9,176 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| S2 1 MiB | 2,377 / 20,793 / 20,793 | 2,292 / 3,266 / 3,266 | 3,802 / 4,611 / 4,611 | 27,152 / 31,196 / 31,196 | TickLE p99 or max above a DDS stack: AUTO |
| N4 1 MiB | 670 / 1,274 / 1,956 | 684 / 1,508 / 1,585 | 864 / 1,629 / 1,733 | 3,569 / 8,283 / 8,378 | TickLE p99 or max above a DDS stack: AUTO |
| P6 1 MiB | 299 / 3,170 / 3,463 | 299 / 4,325 / 5,559 | 818 / 2,207 / 2,236 | 1,083 / 6,042 / 6,054 | TickLE p99 or max above a DDS stack: AUTO, fmtu |

TAIL FLAGS: N4 rl1m AUTO: max 1,956 vs 1,289; P6 rl1m fmtu: p99 4,325 vs 3,157; 
