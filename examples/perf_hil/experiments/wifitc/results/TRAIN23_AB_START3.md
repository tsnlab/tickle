# start3 A/B: c64ae3be (probe after a guard cut while a train is fresh) vs aa394c1e (2026-12-03)

## Setup
- **Rig:** emulation with `tc netem` on two Raspberry Pi 5s, not real Wi-Fi or 5G.
- **Runs:** N4, P5b, S1, S2 and M2 1 MiB, both TickLE arms, 3 runs per arm, the two builds interleaved, 14:13-16:28. 60 runs.
- **DDS columns:** the fresh CycloneDDS / Fast DDS runs of `wtc_train10_20261202`.
- **Raw data:** `~/rig_results_safe/wtc_ab_start3_20261203` (`tails.md`, `collapse.txt`).
- **Tail flag rule (report only):** the candidate's p99 is more than 1.2x and +50 ms above the reference, or its max more than 1.25x and +100 ms above.

## Result: the winner is aa394c1e
The coordinator's rule: c64ae3be wins only if N4's tails improve and M2's p99 / max are not clearly worse. It meets neither condition.

| cell | arm | c64ae3be p50 / p99 / max (ms) | aa394c1e p50 / p99 / max (ms) | tail flag |
|---|---|---|---|---|
| N4 1 MiB | AUTO | 694 / 1,499 / **1,824** | 645 / 1,292 / 1,355 | **max worse** |
| N4 1 MiB | fmtu | 676 / 1,471 / 1,687 | 656 / 1,441 / 1,544 | - |
| P5b 1 MiB | AUTO | 882 / 1,174 / 1,462 | 882 / 1,581 / 1,610 | - (c64ae3be better) |
| P5b 1 MiB | fmtu | 882 / 1,068 / 1,277 | 883 / 1,118 / 1,532 | - |
| S1 1 MiB | AUTO | 2,245 / 7,513 / 7,513 | 2,252 / 6,783 / 6,783 | - (both have one slow run) |
| S1 1 MiB | fmtu | 2,254 / 2,640 / 2,640 | 2,249 / 2,503 / 2,503 | - |
| S2 1 MiB | AUTO | 2,399 / **12,457 / 12,457** | 2,342 / 9,253 / 9,253 | **p99 / max worse** |
| S2 1 MiB | fmtu | 2,327 / **6,294 / 6,294** | 2,335 / 4,395 / 4,395 | **p99 / max worse** |
| M2 1 MiB | AUTO | 357 / **895 / 895** | 375 / 558 / 558 | **p99 / max worse** |
| M2 1 MiB | fmtu | 353 / 839 / 839 | 359 / 1,139 / 1,139 | - |

- **Collapses:** S2: c64ae3be 1 of 6, aa394c1e 0 of 6. S1: 0 of 6 on both.
- **Undelivered:** 0 on both.

**TickLE tails against the DDS stacks** (c64ae3be shown; aa394c1e's S2 / S1 AUTO tails are of the same kind):
- **S2 1 MiB:** AUTO and fmtu max are above CycloneDDS's 4,611 ms.
- **S1 1 MiB AUTO:** max above CycloneDDS's 2,732 ms.
- **N4 1 MiB AUTO:** max above CycloneDDS's 1,733 ms.
- **P5b 1 MiB:** p99 / max above CycloneDDS's 1,108 / 1,158 ms.
- **M2 1 MiB:** below both stacks.

These go into the full-run report as known issues, with the N4 and P5b tails.

## Next
- **Smoke on aa394c1e** (`ab/algo-2.3-start2`), `launch_win.sh`:
  - 48 runs, 3 runs per arm on P3, S2, M2 and P5b 1 MiB and on P4 128 KiB;
  - the gate with P5a 128 KiB as an exception on both arms; single-run misses re-gated on 3 runs;
  - P5b 1 MiB AUTO tail judged against bdec801c's pooled runs by the tail rule.
- **On a pass:** the 180-run full benchmark, then the research A/B of `ab/algo-2.3-oc` dcfdff98 (research only).
