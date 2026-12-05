| cell | arm | cand runs: p50 / p99 / max ms | none runs: p50 / p99 / max | tail flag |
|---|---|---|---|---|
| N2 1 MiB | AUTO | 6: 63 / 1,777 / 2,216 | - | - |
| N2 1 MiB | fmtu | 6: 62 / 2,032 / 2,098 | - | - |
| M2 128 KiB | AUTO | 6: 86 / 310 / 310 | - | - |
| M2 128 KiB | fmtu | 6: 77 / 343 / 343 | - | - |
| N4 128 KiB | AUTO | 6: 105 / 559 / 1,141 | - | - |
| N4 128 KiB | fmtu | 6: 101 / 425 / 542 | - | - |

| cell | cand AUTO | cand fmtu | CycloneDDS | Fast DDS | p99 / max vs both DDS |
|---|---|---|---|---|---|
| N2 1 MiB | 63 / 1,777 / 2,216 | 62 / 2,032 / 2,098 | 160 / 1,487 / 1,646 | 141 / 2,810 / 2,812 | TickLE p99 or max above a DDS stack: AUTO, fmtu |
| M2 128 KiB | 86 / 310 / 310 | 77 / 343 / 343 | 99 / 362 / 362 | 105 / 335 / 335 | TickLE p99 or max above a DDS stack: fmtu |
| N4 128 KiB | 105 / 559 / 1,141 | 101 / 425 / 542 | 127 / 751 / 849 | 122 / 279 / 346 | TickLE p99 or max above a DDS stack: AUTO, fmtu |

TAIL FLAGS: none
