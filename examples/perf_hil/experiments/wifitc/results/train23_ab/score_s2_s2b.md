# Packet-train benchmark: scoring tables


## 128 KiB


### RS, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 5 | 0/170 | 84 / 286 / 333 | 98, 101, 91, 52, 59 | 46 | 1.02 | 55 % | 23 % | 21 % | 100 ms / 4.0 s | 0 |
| fixed95 | 0 | no data ||||||||||
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/102 | 53 / 281 / 310 | 58, 56, 51 | 43 | 1.03 | 88 % | 1 % | 11 % | 98 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/102 | 52 / 281 / 341 | 56, 56, 52 | 37 | 1.02 | 69 % | 19 % | 12 % | 60 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### N1, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 37 / 67 / 116 | 34, 49, 36 | 40 | 0.60 | 27 % | 14 % | 59 % | 115 ms / 32.0 s | 0 |
| fixed95 | 3 | 0/135 | 35 / 58 / 122 | 36, 35, 35 | 37 | - | - | - | - | 40 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 42 / 65 / 114 | 38, 37, 56 | 27 | 0.48 | 35 % | 11 % | 54 % | 114 ms / 8.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 41 / 65 / 84 | 36, 41, 45 | 21 | 0.66 | 32 % | 17 % | 52 % | 60 ms / 4.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### N2, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 55 / 144 / 322 | 44, 47, 59 | 47 | 0.16 | 0 % | 16 % | 84 % | 105 ms / never | 0 |
| fixed95 | 3 | 0/135 | 15 / 127 / 304 | 15, 15, 15 | 55 | - | - | - | - | 16 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 15 / 129 / 281 | 14, 15, 15 | 45 | 1.05 | 69 % | 0 % | 31 % | 104 ms / 8.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 14 / 128 / 315 | 14, 14, 15 | 6 | 1.06 | 66 % | 34 % | 1 % | 39 ms / 4.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### N3, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 73 / 115 / 250 | 77, 65, 68 | 50 | 0.19 | 0 % | 0 % | 100 % | 115 ms / never | 0 |
| fixed95 | 3 | 0/135 | 24 / 35 / 147 | 24, 24, 26 | 55 | - | - | - | - | 22 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 26 / 42 / 116 | 28, 26, 26 | 10 | 1.02 | 73 % | 0 % | 27 % | 115 ms / 24.1 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 27 / 42 / 79 | 28, 27, 26 | 4 | 1.03 | 82 % | 0 % | 18 % | 46 ms / 8.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### N4, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 147 / 252 / 609 | 156, 159, 135 | 180 | 0.62 | 33 % | 10 % | 57 % | 134 ms / 16.0 s | 0 |
| fixed95 | 3 | 0/135 | 109 / 143 / 839 | 108, 110, 109 | 151 | - | - | - | - | 111 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 125 / 220 / 1,220 | 119, 145, 125 | 200 | 0.66 | 41 % | 7 % | 52 % | 124 ms / 20.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 121 / 164 / 371 | 103, 126, 117 | 126 | 0.72 | 47 % | 8 % | 45 % | 100 ms / 4.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### P7, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 85 / 162 / 211 | 89, 84, 84 | 52 | 1.02 | 50 % | 27 % | 23 % | 99 ms / 8.0 s | 0 |
| fixed95 | 0 | no data ||||||||||
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 78 / 160 / 195 | 81, 76, 76 | 58 | 1.03 | 52 % | 25 % | 24 % | 103 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 84 / 161 / 285 | 80, 90, 75 | 46 | 1.02 | 40 % | 31 % | 29 % | 77 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### S1, 128 KiB

*Note: 448b685f has no S1/S2 128 KiB data: the 448b685f column here is 7c6e4fe3 (v7, 5 runs).*

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 5 | 0/75 | 281 / p99 520† / 1,007 | 281, 281, 284, 281, 284 | 42 | 1.02 | 80 % | 13 % | 7 % | - ms / 16.1 s | 0 |
| fixed95 | 5 | 0/76 | 292 / p99 308† / 327 | 292, 292, 293, 293, 292 | 15 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/45 | 281 / 292 / 453 | 281, 281, 281 | 23 | 1.03 | 74 % | 26 % | 0 % | 281 ms / 4.1 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 281 / 282 / 439 | 281, 281, 281 | 17 | 1.03 | 92 % | 8 % | 0 % | 293 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### M2, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/45 | 92 / p99 172† / 380 | 76, 92, 203 | 42 | 0.52 | 2 % | 0 % | 98 % | - ms / never | 0 |
| fixed95 | 5 | 0/75 | 76 / p99 121† / 554 | 72, 80, 82, 76, 71 | 44 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/45 | 82 / 140 / 248 | 66, 97, 74 | 43 | 0.65 | 30 % | 0 % | 70 % | 132 ms / 8.1 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 82 / 153 / 566 | 74, 97, 95 | 50 | 1.02 | 57 % | 0 % | 43 % | 153 ms / 12.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### P3, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 95 / 282 / 306 | 90, 97, 90 | 49 | 1.02 | 76 % | 9 % | 15 % | 99 ms / 4.0 s | 0 |
| fixed95 | 0 | no data ||||||||||
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 89 / 281 / 329 | 84, 95, 84 | 48 | 1.03 | 92 % | 2 % | 6 % | 99 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 84 / 281 / 299 | 93, 82, 81 | 36 | 1.04 | 96 % | 0 % | 4 % | 63 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### P4, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 76 / 201 / 349 | 66, 79, 87 | 58 | 0.92 | 72 % | 9 % | 19 % | 282 ms / 8.2 s | 0 |
| fixed95 | 0 | no data ||||||||||
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 66 / 163 / 385 | 72, 66, 65 | 42 | 1.03 | 84 % | 12 % | 4 % | 281 ms / 4.1 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 64 / 165 / 303 | 63, 65, 64 | 48 | 1.02 | 100 % | 0 % | 0 % | 293 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### P5a, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 105 / 116 / 149 | 101, 107, 107 | 59 | 1.15 | 31 % | 44 % | 25 % | 100 ms / 4.0 s | 0 |
| fixed95 | 0 | no data ||||||||||
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 94 / 117 / 243 | 84, 113, 84 | 56 | 1.03 | 64 % | 16 % | 19 % | 99 ms / 4.2 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 83 / 117 / 146 | 84, 92, 61 | 43 | 1.03 | 64 % | 23 % | 14 % | 62 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### P5b, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 104 / 120 / 236 | 100, 104, 114 | 53 | 1.03 | 58 % | 24 % | 18 % | 98 ms / 4.0 s | 0 |
| fixed95 | 0 | no data ||||||||||
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 93 / 116 / 127 | 97, 93, 91 | 54 | 1.03 | 84 % | 7 % | 9 % | 101 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 84 / 119 / 286 | 84, 101, 82 | 46 | 1.03 | 79 % | 7 % | 14 % | 286 ms / 4.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### P6, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/114 | 44 / 78 / 282 | 45, 42, 48 | 46 | 1.03 | 65 % | 13 % | 22 % | 99 ms / 4.0 s | 0 |
| fixed95 | 0 | no data ||||||||||
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/114 | 42 / 54 / 286 | 45, 42, 42 | 49 | 1.02 | 81 % | 3 % | 16 % | 98 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/114 | 42 / 53 / 280 | 42, 42, 42 | 28 | 1.02 | 95 % | 5 % | 0 % | 61 ms / 4.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### M1, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/45 | 46 / p99 109† / 109 | 46, 42, 46 | 17 | 0.99 | 64 % | 21 % | 15 % | - ms / 4.0 s | 0 |
| fixed95 | 5 | 0/75 | 44 / p99 55† / 78 | 44, 44, 44, 44, 43 | 18 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/46 | 42 / 60 / 100 | 45, 42, 42 | 17 | 1.03 | 70 % | 9 % | 22 % | 99 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 42 / 54 / 289 | 42, 42, 42 | 13 | 1.03 | 73 % | 24 % | 2 % | 60 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### S2, 128 KiB

*Note: 448b685f has no S1/S2 128 KiB data: the 448b685f column here is 7c6e4fe3 (v7, 5 runs).*

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 5 | 0/75 | 350 / p99 924† / 966 | 595, 431, 328, 350, 345 | 107 | 0.77 | 49 % | 13 % | 38 % | - ms / 8.4 s | 0 |
| fixed95 | 5 | 0/75 | 321 / p99 572† / 675 | 361, 317, 321, 327, 311 | 80 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/45 | 321 / 394 / 691 | 317, 316, 324 | 91 | 1.03 | 90 % | 10 % | 0 % | 317 ms / 4.2 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 310 / 530 / 748 | 331, 304, 295 | 75 | 1.02 | 54 % | 22 % | 24 % | 467 ms / 8.2 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

## 1 MiB


### RS, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 12 | 5/408 | 388 / 2,732 / 16,033 | 360, 386, 406, 365, 398, 396, 369, 482, 394, 360, 406, 380 | 3,314 | 1.02 | 62 % | 12 % | 26 % | 372 ms / 0.2 s | 0 |
| fixed95 | 0 | no data ||||||||||
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/102 | 314 / 2,295 / 6,566 | 312, 311, 344 | 726 | 1.02 | 81 % | 1 % | 18 % | 384 ms / 0.3 s | 0 |
| fmtu@519fd93f | 3 | 0/102 | 323 / 2,292 / 6,029 | 311, 429, 315 | 885 | 1.01 | 74 % | 1 % | 25 % | 319 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### N1, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 243 / 457 / 955 | 215, 257, 261 | 433 | 0.64 | 27 % | 15 % | 59 % | 334 ms / 4.1 s | 0 |
| fixed95 | 3 | 0/135 | 149 / 310 / 1,671 | 148, 149, 149 | 453 | - | - | - | - | 254 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 161 / 327 / 454 | 153, 162, 168 | 321 | 0.96 | 43 % | 26 % | 31 % | 327 ms / 4.1 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 160 / 402 / 598 | 173, 152, 146 | 173 | 1.03 | 46 % | 24 % | 30 % | 268 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### N2, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 64 / 1,234 / 2,242 | 62, 63, 69 | 1,914 | 1.03 | 57 % | 6 % | 37 % | 231 ms / 4.0 s | 0 |
| fmtu | 3 | 0/135 | 63 / 1,226 / 1,800 | 66, 62, 59 | 1,839 | 1.04 | 60 % | 4 % | 37 % | 79 ms / 0.1 s | 0 |
| 448b685f | 3 | 0/135 | 221 / 1,137 / 2,121 | 284, 215, 180 | 1,773 | 0.43 | 9 % | 24 % | 68 % | 227 ms / 4.1 s | 0 |
| fixed95 | 3 | 0/135 | 67 / 1,224 / 2,025 | 67, 67, 67 | 2,033 | - | - | - | - | 68 ms / - | 0 |
| cyclonedds | 3 | 0/135 | 160 / 1,083 / 1,646 | 160, 159, 160 | - | - | - | - | - | 158 ms / - | 0 |
| fastdds | 3 | 0/135 | 141 / 1,816 / 2,812 | 145, 131, 145 | - | - | - | - | - | 108 ms / - | 0 |
| AUTO@base | 3 | 0/135 | 66 / 1,155 / 1,818 | 65, 68, 62 | 1,877 | 1.03 | 45 % | 13 % | 43 % | 232 ms / 4.0 s | 0 |
| fmtu@base | 3 | 0/135 | 62 / 1,227 / 2,180 | 62, 62, 64 | 1,892 | 1.05 | 52 % | 17 % | 31 % | 78 ms / 0.1 s | 0 |
| AUTO@s2c | 3 | 0/135 | 65 / 1,259 / 2,058 | 65, 65, 64 | 1,951 | 1.03 | 59 % | 4 % | 37 % | 276 ms / 4.0 s | 0 |
| fmtu@s2c | 3 | 0/135 | 62 / 1,139 / 1,732 | 62, 62, 62 | 1,866 | 1.02 | 64 % | 4 % | 32 % | 81 ms / 0.1 s | 0 |
| AUTO@519fd93f | 3 | 0/135 | 73 / 1,230 / 1,756 | 111, 69, 63 | 1,906 | 1.03 | 23 % | 29 % | 48 % | 229 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 66 / 1,225 / 1,970 | 63, 66, 67 | 1,897 | 1.05 | 48 % | 23 % | 28 % | 87 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**, AUTO@base **TIE**, AUTO@s2c **TIE**, AUTO@519fd93f **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**, fmtu@base **TIE**, fmtu@s2c **TIE**, fmtu@519fd93f **TIE**

### N3, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 1/135 | 193 / 992 / 18,685 | 203, 220, 175 | 357 | 0.50 | 29 % | 2 % | 68 % | 300 ms / 8.0 s | 0 |
| fixed95 | 3 | 0/135 | 114 / 190 / 515 | 113, 115, 113 | 138 | - | - | - | - | 116 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 112 / 294 / 1,242 | 146, 112, 104 | 115 | 0.34 | 18 % | 0 % | 82 % | 285 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 104 / 124 / 152 | 108, 105, 101 | 29 | 1.02 | 99 % | 0 % | 1 % | 124 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### N4, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 702 / 943 / 2,167 | 704, 686, 702 | 1,868 | 0.97 | 60 % | 7 % | 32 % | 532 ms / 0.3 s | 0 |
| fmtu | 3 | 0/135 | 636 / 944 / 1,510 | 623, 687, 673 | 1,321 | 1.01 | 72 % | 6 % | 22 % | 459 ms / 0.1 s | 0 |
| 448b685f | 3 | 0/135 | 891 / 1,206 / 2,971 | 891, 904, 796 | 2,578 | 0.74 | 42 % | 15 % | 43 % | 534 ms / 0.5 s | 0 |
| fixed95 | 3 | 0/135 | 656 / 956 / 1,663 | 640, 685, 656 | 2,783 | - | - | - | - | 579 ms / - | 0 |
| cyclonedds | 3 | 0/135 | 864 / 1,255 / 1,733 | 955, 790, 879 | - | - | - | - | - | 527 ms / - | 0 |
| fastdds | 3 | 0/135 | 3,569 / 7,416 / 8,378 | 3,672, 2,782, 3,603 | - | - | - | - | - | 1,177 ms / - | 0 |
| AUTO@base | 3 | 0/135 | 694 / 1,012 / 1,994 | 701, 716, 680 | 1,602 | 0.89 | 50 % | 12 % | 38 % | 605 ms / 0.4 s | 0 |
| fmtu@base | 3 | 0/135 | 711 / 1,029 / 1,890 | 723, 701, 711 | 1,882 | 0.98 | 59 % | 11 % | 30 % | 754 ms / 0.7 s | 0 |
| AUTO@s2c | 3 | 0/135 | 680 / 1,005 / 1,575 | 642, 680, 740 | 1,426 | 0.99 | 67 % | 9 % | 24 % | 650 ms / 0.2 s | 0 |
| fmtu@s2c | 3 | 0/135 | 672 / 956 / 1,462 | 654, 661, 691 | 1,464 | 0.97 | 64 % | 8 % | 29 % | 498 ms / 0.1 s | 0 |
| AUTO@519fd93f | 3 | 0/135 | 741 / 1,051 / 1,635 | 743, 741, 740 | 1,483 | 0.92 | 63 % | 8 % | 29 % | 564 ms / 0.3 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 822 / 1,138 / 1,723 | 882, 758, 775 | 2,160 | 0.75 | 48 % | 7 % | 45 % | 485 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **WIN**, AUTO@base **TIE**, AUTO@s2c **TIE**, AUTO@519fd93f **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**, fmtu@base **WIN**, fmtu@s2c **TIE**, fmtu@519fd93f **WIN**

### P7, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 2/135 | 557 / 1,311 / 12,503 | 561, 547, 568 | 4,465 | 0.97 | 52 % | 16 % | 32 % | 494 ms / 0.2 s | 0 |
| fixed95 | 0 | no data ||||||||||
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 562 / 1,274 / 2,372 | 561, 605, 562 | 1,873 | 1.02 | 61 % | 9 % | 30 % | 493 ms / 0.2 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 568 / 1,270 / 2,193 | 568, 566, 594 | 2,077 | 0.97 | 63 % | 9 % | 28 % | 468 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### S1, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/45 | 2,253 / 2,351 / 2,852 | 2,252, 2,251, 2,255 | 388 | 1.02 | 90 % | 8 % | 2 % | 2,772 ms / 1.4 s | 0 |
| fmtu | 3 | 0/45 | 2,249 / 2,286 / 2,544 | 2,239, 2,246, 2,258 | 125 | 1.02 | 98 % | 0 % | 2 % | 2,264 ms / 0.1 s | 0 |
| 448b685f | 3 | 0/45 | 2,258 / p99 2,663† / 2,671 | 2,258, 2,257, 2,268 | 432 | 1.02 | 90 % | 7 % | 2 % | - ms / 1.9 s | 0 |
| fixed95 | 5 | 0/75 | 2,374 / p99 2,400† / 2,424 | 2,372, 2,374, 2,385, 2,371, 2,374 | 124 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 3 | 0/45 | 2,513 / 2,629 / 2,732 | 2,525, 2,528, 2,513 | - | - | - | - | - | 2,484 ms / - | 0 |
| fastdds | 3 | 21/45 | 31,091 / 32,935 / 34,383 | 32,454, 29,323, 30,376 | - | - | - | - | - | 14,626 ms / - | 0 |
| AUTO@base | 3 | 0/46 | 2,260 / 2,362 / 2,683 | 2,263, 2,261, 2,248 | 299 | 1.02 | 92 % | 6 % | 2 % | 2,330 ms / 1.4 s | 0 |
| fmtu@base | 3 | 0/45 | 2,257 / 2,301 / 2,353 | 2,254, 2,257, 2,271 | 125 | 1.02 | 100 % | 0 % | 0 % | 2,254 ms / 0.1 s | 0 |
| AUTO@s2c | 3 | 0/45 | 2,252 / 2,631 / 3,272 | 2,247, 2,259, 2,256 | 414 | 1.02 | 88 % | 9 % | 4 % | 2,957 ms / 1.9 s | 0 |
| fmtu@s2c | 3 | 0/45 | 2,253 / 2,276 / 2,292 | 2,253, 2,257, 2,252 | 140 | 1.02 | 100 % | 0 % | 0 % | 2,260 ms / 0.1 s | 0 |
| AUTO@519fd93f | 3 | 0/45 | 2,281 / 2,308 / 3,140 | 2,281, 2,288, 2,273 | 339 | 1.01 | 89 % | 8 % | 3 % | 2,649 ms / 3.1 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 2,284 / 2,315 / 2,924 | 2,272, 2,280, 2,286 | 311 | 1.01 | 94 % | 5 % | 1 % | 2,709 ms / 2.3 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**, AUTO@base **TIE**, AUTO@s2c **TIE**, AUTO@519fd93f **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**, fmtu@base **TIE**, fmtu@s2c **TIE**, fmtu@519fd93f **WIN**

### M2, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/45 | 384 / 570 / 1,116 | 381, 384, 398 | 352 | 0.53 | 42 % | 0 % | 58 % | 549 ms / 0.3 s | 0 |
| fmtu | 3 | 0/45 | 349 / 448 / 593 | 349, 346, 359 | 341 | 1.02 | 59 % | 0 % | 41 % | 366 ms / 0.1 s | 0 |
| 448b685f | 3 | 0/45 | 506 / p99 803† / 1,081 | 506, 464, 624 | 988 | 0.52 | 32 % | 5 % | 63 % | - ms / 12.1 s | 0 |
| fixed95 | 5 | 0/76 | 371 / p99 489† / 893 | 376, 367, 358, 373, 371 | 282 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 3 | 0/45 | 867 / 1,063 / 1,463 | 866, 870, 865 | - | - | - | - | - | 794 ms / - | 0 |
| fastdds | 3 | 0/45 | 1,224 / 1,276 / 4,087 | 1,222, 1,222, 1,229 | - | - | - | - | - | 1,140 ms / - | 0 |
| AUTO@base | 3 | 0/45 | 365 / 614 / 1,316 | 358, 380, 360 | 312 | 0.99 | 59 % | 0 % | 41 % | 483 ms / 0.2 s | 0 |
| fmtu@base | 3 | 0/45 | 375 / 609 / 962 | 409, 367, 368 | 347 | 0.63 | 40 % | 0 % | 60 % | 367 ms / 0.1 s | 0 |
| AUTO@s2c | 3 | 0/45 | 387 / 708 / 1,035 | 346, 395, 465 | 340 | 0.53 | 41 % | 1 % | 59 % | 513 ms / 0.3 s | 0 |
| fmtu@s2c | 3 | 0/45 | 366 / 429 / 610 | 351, 351, 386 | 300 | 1.02 | 83 % | 0 % | 17 % | 403 ms / 0.1 s | 0 |
| AUTO@519fd93f | 3 | 0/45 | 371 / 566 / 821 | 402, 350, 371 | 344 | 0.71 | 56 % | 0 % | 44 % | 620 ms / 4.1 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 353 / 405 / 628 | 357, 359, 346 | 282 | 1.03 | 75 % | 0 % | 25 % | 389 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **WIN**, AUTO@base **LOSE**, AUTO@s2c **TIE**, AUTO@519fd93f **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**, fmtu@base **WIN**, fmtu@s2c **TIE**, fmtu@519fd93f **TIE**

### P3, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 626 / 2,232 / 2,375 | 626, 625, 633 | 530 | 1.02 | 94 % | 0 % | 6 % | 368 ms / 0.2 s | 0 |
| fmtu | 3 | 0/135 | 626 / 2,239 / 2,271 | 626, 626, 627 | 414 | 1.02 | 94 % | 0 % | 6 % | 320 ms / 0.0 s | 0 |
| 448b685f | 3 | 0/135 | 634 / 2,258 / 2,355 | 640, 628, 638 | 940 | 1.02 | 77 % | 5 % | 18 % | 369 ms / 0.2 s | 0 |
| fixed95 | 0 | no data ||||||||||
| cyclonedds | 3 | 0/135 | 876 / 2,443 / 3,631 | 911, 871, 857 | - | - | - | - | - | 751 ms / - | 0 |
| fastdds | 3 | 17/135 | 2,218 / 24,479 / 30,115 | 2,108, 2,321, 2,256 | - | - | - | - | - | 1,037 ms / - | 0 |
| AUTO@base | 3 | 0/135 | 630 / 2,236 / 2,918 | 637, 630, 622 | 460 | 1.02 | 87 % | 0 % | 12 % | 381 ms / 0.2 s | 0 |
| fmtu@base | 3 | 0/135 | 626 / 2,246 / 3,125 | 625, 632, 626 | 423 | 1.02 | 92 % | 0 % | 8 % | 323 ms / 0.0 s | 0 |
| AUTO@s2c | 3 | 0/135 | 628 / 2,243 / 2,312 | 628, 622, 628 | 557 | 1.02 | 91 % | 0 % | 9 % | 404 ms / 4.1 s | 0 |
| fmtu@s2c | 3 | 0/135 | 625 / 2,243 / 2,541 | 630, 625, 625 | 327 | 1.02 | 94 % | 0 % | 6 % | 321 ms / 0.0 s | 0 |
| AUTO@519fd93f | 3 | 0/135 | 628 / 2,266 / 2,315 | 628, 628, 633 | 353 | 1.03 | 96 % | 0 % | 3 % | 375 ms / 0.2 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 629 / 2,273 / 2,404 | 629, 629, 630 | 320 | 1.02 | 89 % | 1 % | 10 % | 569 ms / 0.3 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 n/a, 448b685f **TIE**, AUTO@base **TIE**, AUTO@s2c **TIE**, AUTO@519fd93f **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 n/a, 448b685f **WIN**, fmtu@base **TIE**, fmtu@s2c **TIE**, fmtu@519fd93f **WIN**

### P4, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 2/135 | 521 / 1,440 / 21,769 | 523, 482, 521 | 1,280 | 1.00 | 72 % | 7 % | 21 % | 2,244 ms / 0.4 s | 0 |
| fixed95 | 0 | no data ||||||||||
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 476 / 1,298 / 2,255 | 480, 476, 469 | 958 | 1.00 | 80 % | 7 % | 13 % | 2,238 ms / 0.3 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 468 / 1,456 / 2,293 | 468, 468, 471 | 340 | 1.01 | 94 % | 0 % | 5 % | 2,293 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### P5a, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 890 / 1,227 / 1,603 | 893, 890, 884 | 4,446 | 0.77 | 49 % | 8 % | 43 % | 382 ms / 0.3 s | 0 |
| fixed95 | 0 | no data ||||||||||
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 886 / 998 / 1,762 | 890, 823, 889 | 3,725 | 0.98 | 49 % | 12 % | 39 % | 367 ms / 0.2 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 884 / 1,069 / 2,445 | 892, 882, 883 | 4,195 | 1.02 | 79 % | 8 % | 12 % | 318 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### P5b, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 884 / 1,005 / 1,638 | 882, 886, 884 | 1,916 | 1.02 | 67 % | 6 % | 27 % | 373 ms / 0.2 s | 0 |
| fixed95 | 0 | no data ||||||||||
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 884 / 904 / 1,262 | 884, 805, 887 | 1,762 | 1.02 | 74 % | 6 % | 20 % | 402 ms / 0.2 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 884 / 904 / 1,384 | 884, 884, 870 | 1,678 | 1.02 | 81 % | 5 % | 14 % | 321 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### P6, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/114 | 328 / 473 / 3,686 | 326, 322, 331 | 2,597 | 0.96 | 57 % | 15 % | 28 % | 374 ms / 0.2 s | 0 |
| fixed95 | 0 | no data ||||||||||
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/114 | 305 / 456 / 5,220 | 311, 302, 304 | 614 | 0.96 | 60 % | 7 % | 32 % | 396 ms / 0.2 s | 0 |
| fmtu@519fd93f | 3 | 0/114 | 303 / 445 / 7,925 | 303, 303, 304 | 1,173 | 1.02 | 69 % | 7 % | 24 % | 322 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### M1, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/45 | 348 / p99 559† / 840 | 348, 361, 316 | 1,016 | 0.78 | 47 % | 12 % | 41 % | - ms / 0.2 s | 0 |
| fixed95 | 5 | 0/75 | 323 / p99 333† / 357 | 323, 326, 323, 323, 323 | 124 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@base | 0 | no data ||||||||||
| fmtu@base | 0 | no data ||||||||||
| AUTO@s2c | 0 | no data ||||||||||
| fmtu@s2c | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/45 | 305 / 388 / 580 | 304, 305, 307 | 158 | 1.02 | 71 % | 1 % | 28 % | 388 ms / 0.3 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 301 / 319 / 577 | 300, 301, 306 | 116 | 1.03 | 80 % | 0 % | 20 % | 321 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@base n/a, AUTO@s2c n/a, AUTO@519fd93f n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@base n/a, fmtu@s2c n/a, fmtu@519fd93f n/a

### S2, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/45 | 2,299 / 3,021 / 4,351 | 2,299, 2,300, 2,274 | 964 | 1.03 | 84 % | 8 % | 8 % | 3,021 ms / 1.3 s | 0 |
| fmtu | 3 | 0/45 | 2,376 / 4,345 / 6,606 | 2,818, 2,450, 2,238 | 1,140 | 1.02 | 64 % | 8 % | 28 % | 2,376 ms / 0.6 s | 0 |
| 448b685f | 3 | 0/45 | 2,641 / p99 4,490† / 5,051 | 2,745, 2,633, 2,641 | 2,160 | 1.02 | 52 % | 24 % | 25 % | - ms / 1.6 s | 0 |
| fixed95 | 5 | 0/75 | 2,499 / p99 2,731† / 3,381 | 2,510, 2,484, 2,499, 2,466, 2,523 | 567 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 3 | 0/45 | 3,802 / 4,282 / 4,611 | 3,857, 3,917, 3,748 | - | - | - | - | - | 3,517 ms / - | 0 |
| fastdds | 3 | 20/45 | 27,152 / 30,721 / 31,196 | 29,631, 26,727, 27,353 | - | - | - | - | - | 12,924 ms / - | 0 |
| AUTO@base | 3 | 0/45 | 2,375 / 3,863 / 8,294 | 2,302, 3,245, 2,327 | 1,227 | 1.02 | 63 % | 17 % | 20 % | 3,644 ms / 4.2 s | 0 |
| fmtu@base | 3 | 0/45 | 2,399 / 2,965 / 6,794 | 2,463, 2,451, 2,319 | 712 | 1.02 | 83 % | 4 % | 13 % | 2,652 ms / 0.2 s | 0 |
| AUTO@s2c | 3 | 0/45 | 2,641 / 5,845 / 7,175 | 3,309, 3,097, 2,427 | 1,149 | 1.02 | 52 % | 11 % | 37 % | 3,656 ms / 1.4 s | 0 |
| fmtu@s2c | 3 | 0/45 | 2,355 / 3,579 / 6,322 | 2,359, 2,434, 2,330 | 1,054 | 1.02 | 78 % | 8 % | 14 % | 4,420 ms / 4.5 s | 1 |
| AUTO@519fd93f | 3 | 0/45 | 2,390 / 3,584 / 9,355 | 2,365, 2,515, 2,389 | 1,150 | 1.02 | 79 % | 10 % | 11 % | 7,048 ms / 2.6 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 2,391 / 3,622 / 6,550 | 2,367, 2,565, 2,602 | 2,176 | 1.03 | 62 % | 18 % | 20 % | 2,764 ms / 1.5 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**, AUTO@base **WIN**, AUTO@s2c **WIN**, AUTO@519fd93f **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**, fmtu@base **TIE**, fmtu@s2c **TIE**, fmtu@519fd93f **TIE**

† old build without a per-sample trace: median of the per-run p50, median of the per-run p99 (no p90), max of the per-run max.

## Totals (WIN / TIE / LOSE over the 15 workloads, strict per-run p50)

| payload | arm | vs CycloneDDS | vs Fast DDS | vs fixed 95 % | vs ADAPTIVE 448b685f | vs the same arm at base | vs the same arm at s2c | vs the same arm at 519fd93f |
|---|---|---|---|---|---|---|---|---|
| 128 KiB | AUTO | 0/0/0 | 0/0/0 | 0/0/0 | 0/0/0 | 0/0/0 | 0/0/0 | 0/0/0 |
| 128 KiB | fmtu | 0/0/0 | 0/0/0 | 0/0/0 | 0/0/0 | 0/0/0 | 0/0/0 | 0/0/0 |
| 1 MiB | AUTO | 6/0/0 | 6/0/0 | 2/1/2 | 5/1/0 | 1/4/1 | 1/5/0 | 3/3/0 |
| 1 MiB | fmtu | 6/0/0 | 6/0/0 | 2/3/0 | 4/2/0 | 2/4/0 | 0/6/0 | 3/3/0 |
