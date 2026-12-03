| cell | arm | cand runs: p50 / p99 / max ms | 7fb539cc runs: p50 / p99 / max | tail flag |
|---|---|---|---|---|
| M1 128 KiB | AUTO | 3: 42 / 101 / 101 | 3: 42 / 248 / 248 | - |
| M1 128 KiB | fmtu | 3: 42 / 75 / 75 | 3: 42 / 60 / 60 | - |
| S1 1 MiB | AUTO | 3: 2,247 / 2,601 / 2,601 | 3: 2,251 / 2,694 / 2,694 | - |
| S1 1 MiB | fmtu | 3: 2,242 / 2,297 / 2,297 | 3: 2,249 / 2,592 / 2,592 | - |
| S2 1 MiB | AUTO | 6: 2,373 / 13,040 / 13,040 | 6: 2,363 / 3,689 / 3,689 | **p99 13,040 vs 3,689; max 13,040 vs 3,689** |
| S2 1 MiB | fmtu | 6: 2,323 / 4,027 / 4,027 | 6: 2,314 / 8,521 / 8,521 | - |

| cell | cand AUTO | cand fmtu | CycloneDDS | Fast DDS | p99 / max vs both DDS |
|---|---|---|---|---|---|
| M1 128 KiB | 42 / 101 / 101 | 42 / 75 / 75 | 55 / 216 / 216 | 91 / 93 / 93 | TickLE p99 or max above a DDS stack: AUTO |
| S1 1 MiB | 2,247 / 2,601 / 2,601 | 2,242 / 2,297 / 2,297 | 2,513 / 2,732 / 2,732 | 31,579 / 34,383 / 34,383 | TickLE p99 and max below both |
| S2 1 MiB | 2,373 / 13,040 / 13,040 | 2,323 / 4,027 / 4,027 | 3,802 / 4,611 / 4,611 | 27,152 / 31,196 / 31,196 | TickLE p99 or max above a DDS stack: AUTO |

TAIL FLAGS: S2 rl1m AUTO: p99 13,040 vs 3,689; max 13,040 vs 3,689
