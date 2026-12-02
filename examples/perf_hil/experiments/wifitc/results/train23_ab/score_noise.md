# Packet-train benchmark: scoring tables


## 128 KiB


### RS, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 5 | 0/170 | 84 / 286 / 333 | 98, 101, 91, 52, 59 | 46 | 1.02 | 55 % | 23 % | 21 % | 100 ms / 4.0 s | 0 |
| fixed95 | 3 | 0/102 | 60 / 279 / 291 | 60, 60, 61 | 43 | - | - | - | - | 59 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/102 | 53 / 281 / 310 | 58, 56, 51 | 43 | 1.03 | 88 % | 1 % | 11 % | 98 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/102 | 52 / 281 / 341 | 56, 56, 52 | 37 | 1.02 | 69 % | 19 % | 12 % | 60 ms / 0.0 s | 0 |
| AUTO@bdec801c | 3 | 0/102 | 51 / 280 / 351 | 52, 49, 52 | 37 | 1.03 | 57 % | 5 % | 38 % | 100 ms / 4.0 s | 0 |
| fmtu@bdec801c | 3 | 0/102 | 48 / 280 / 306 | 49, 48, 46 | 41 | 1.03 | 82 % | 5 % | 14 % | 61 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/102 | 53 / 290 / 318 | 57, 53, 50 | 41 | 0.97 | 73 % | 16 % | 12 % | 108 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/102 | 54 / 291 / 640 | 52, 56, 54 | 38 | 0.97 | 69 % | 12 % | 19 % | 61 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### N1, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 37 / 67 / 116 | 34, 49, 36 | 40 | 0.60 | 27 % | 14 % | 59 % | 115 ms / 32.0 s | 0 |
| fixed95 | 3 | 0/135 | 35 / 58 / 122 | 36, 35, 35 | 37 | - | - | - | - | 40 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 42 / 65 / 114 | 38, 37, 56 | 27 | 0.48 | 35 % | 11 % | 54 % | 114 ms / 8.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 41 / 65 / 84 | 36, 41, 45 | 21 | 0.66 | 32 % | 17 % | 52 % | 60 ms / 4.0 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 36 / 59 / 115 | 38, 34, 31 | 21 | 0.70 | 37 % | 13 % | 50 % | 115 ms / 8.0 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 35 / 60 / 316 | 37, 35, 33 | 22 | 0.97 | 53 % | 21 % | 26 % | 297 ms / 8.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 39 / 63 / 115 | 32, 40, 40 | 30 | 0.91 | 40 % | 25 % | 36 % | 114 ms / 12.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 40 / 62 / 83 | 39, 38, 40 | 19 | 0.89 | 41 % | 16 % | 43 % | 61 ms / 4.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### N2, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 55 / 144 / 322 | 44, 47, 59 | 47 | 0.16 | 0 % | 16 % | 84 % | 105 ms / never | 0 |
| fixed95 | 3 | 0/135 | 15 / 127 / 304 | 15, 15, 15 | 55 | - | - | - | - | 16 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 15 / 129 / 281 | 14, 15, 15 | 45 | 1.05 | 69 % | 0 % | 31 % | 104 ms / 8.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 14 / 128 / 315 | 14, 14, 15 | 6 | 1.06 | 66 % | 34 % | 1 % | 39 ms / 4.0 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 14 / 126 / 221 | 14, 14, 14 | 4 | 0.52 | 48 % | 1 % | 51 % | 104 ms / 8.0 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 14 / 127 / 222 | 15, 14, 14 | 2 | 1.05 | 84 % | 15 % | 1 % | 37 ms / 4.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 16 / 150 / 398 | 16, 20, 16 | 95 | 1.00 | 74 % | 10 % | 16 % | 106 ms / 8.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 19 / 153 / 397 | 19, 16, 20 | 98 | 1.00 | 84 % | 8 % | 8 % | 40 ms / 4.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### N3, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 73 / 115 / 250 | 77, 65, 68 | 50 | 0.19 | 0 % | 0 % | 100 % | 115 ms / never | 0 |
| fixed95 | 3 | 0/135 | 24 / 35 / 147 | 24, 24, 26 | 55 | - | - | - | - | 22 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 26 / 42 / 116 | 28, 26, 26 | 10 | 1.02 | 73 % | 0 % | 27 % | 115 ms / 24.1 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 27 / 42 / 79 | 28, 27, 26 | 4 | 1.03 | 82 % | 0 % | 18 % | 46 ms / 8.0 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 25 / 39 / 119 | 25, 23, 27 | 3 | 1.03 | 75 % | 0 % | 25 % | 115 ms / 12.0 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 25 / 35 / 68 | 26, 25, 23 | 4 | 1.03 | 99 % | 0 % | 1 % | 45 ms / 16.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 29 / 50 / 117 | 27, 31, 29 | 55 | 0.98 | 77 % | 0 % | 23 % | 115 ms / 8.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 26 / 41 / 69 | 26, 27, 26 | 3 | 0.98 | 85 % | 0 % | 15 % | 48 ms / 4.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### N4, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 147 / 252 / 609 | 156, 159, 135 | 180 | 0.62 | 33 % | 10 % | 57 % | 134 ms / 16.0 s | 0 |
| fixed95 | 3 | 0/135 | 109 / 143 / 839 | 108, 110, 109 | 151 | - | - | - | - | 111 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 125 / 220 / 1,220 | 119, 145, 125 | 200 | 0.66 | 41 % | 7 % | 52 % | 124 ms / 20.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 121 / 164 / 371 | 103, 126, 117 | 126 | 0.72 | 47 % | 8 % | 45 % | 100 ms / 4.0 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 100 / 151 / 617 | 94, 115, 98 | 189 | 0.93 | 50 % | 16 % | 34 % | 138 ms / 4.0 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 97 / 131 / 374 | 94, 100, 98 | 161 | 0.94 | 55 % | 22 % | 24 % | 97 ms / 8.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 118 / 165 / 344 | 113, 122, 119 | 177 | 0.87 | 63 % | 7 % | 30 % | 162 ms / 8.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 122 / 197 / 1,220 | 130, 123, 118 | 165 | 0.73 | 48 % | 7 % | 44 % | 247 ms / 4.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### P7, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 85 / 162 / 211 | 89, 84, 84 | 52 | 1.02 | 50 % | 27 % | 23 % | 99 ms / 8.0 s | 0 |
| fixed95 | 3 | 0/135 | 71 / 142 / 190 | 70, 74, 70 | 48 | - | - | - | - | 72 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 78 / 160 / 195 | 81, 76, 76 | 58 | 1.03 | 52 % | 25 % | 24 % | 103 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 84 / 161 / 285 | 80, 90, 75 | 46 | 1.02 | 40 % | 31 % | 29 % | 77 ms / 0.0 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 74 / 154 / 362 | 70, 74, 73 | 44 | 0.87 | 45 % | 13 % | 42 % | 98 ms / 4.0 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 74 / 142 / 188 | 74, 66, 74 | 47 | 0.89 | 63 % | 8 % | 29 % | 74 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 83 / 161 / 196 | 85, 83, 80 | 51 | 0.85 | 53 % | 10 % | 37 % | 98 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 77 / 149 / 192 | 76, 78, 77 | 50 | 0.97 | 70 % | 10 % | 20 % | 76 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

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
| AUTO@519fd93f | 3 | 0/45 | 281 / 292 / 453 | 281, 281, 281 | 23 | 1.03 | 74 % | 26 % | 0 % | 281 ms / 4.1 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 281 / 282 / 439 | 281, 281, 281 | 17 | 1.03 | 92 % | 8 % | 0 % | 293 ms / 0.1 s | 0 |
| AUTO@bdec801c | 3 | 0/45 | 281 / 386 / 724 | 281, 281, 281 | 40 | 0.77 | 65 % | 16 % | 20 % | 280 ms / 4.1 s | 0 |
| fmtu@bdec801c | 3 | 0/45 | 281 / 340 / 435 | 281, 281, 284 | 35 | 1.02 | 94 % | 6 % | 0 % | 293 ms / 0.1 s | 0 |
| AUTO@86e92d39 | 3 | 0/45 | 291 / 300 / 673 | 291, 291, 290 | 30 | 0.97 | 72 % | 20 % | 8 % | 283 ms / 4.1 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 287 / 296 / 309 | 283, 291, 291 | 15 | 0.97 | 100 % | 0 % | 0 % | 299 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### M2, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/45 | 92 / p99 172† / 380 | 76, 92, 203 | 42 | 0.52 | 2 % | 0 % | 98 % | - ms / never | 0 |
| fixed95 | 5 | 0/75 | 76 / p99 121† / 554 | 72, 80, 82, 76, 71 | 44 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/45 | 82 / 140 / 248 | 66, 97, 74 | 43 | 0.65 | 30 % | 0 % | 70 % | 132 ms / 8.1 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 82 / 153 / 566 | 74, 97, 95 | 50 | 1.02 | 57 % | 0 % | 43 % | 153 ms / 12.0 s | 0 |
| AUTO@bdec801c | 3 | 0/45 | 90 / 165 / 344 | 85, 90, 93 | 53 | 0.54 | 19 % | 0 % | 81 % | 163 ms / 8.1 s | 0 |
| fmtu@bdec801c | 3 | 0/45 | 81 / 103 / 154 | 77, 69, 84 | 41 | 0.69 | 48 % | 0 % | 52 % | 118 ms / 4.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/45 | 84 / 132 / 833 | 98, 85, 78 | 35 | 0.85 | 66 % | 0 % | 34 % | 132 ms / 16.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 98 / 159 / 314 | 99, 104, 85 | 58 | 0.54 | 36 % | 0 % | 64 % | 138 ms / 12.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### P3, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 95 / 282 / 306 | 90, 97, 90 | 49 | 1.02 | 76 % | 9 % | 15 % | 99 ms / 4.0 s | 0 |
| fixed95 | 3 | 0/135 | 89 / 279 / 286 | 86, 87, 89 | 47 | - | - | - | - | 83 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 89 / 281 / 329 | 84, 95, 84 | 48 | 1.03 | 92 % | 2 % | 6 % | 99 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 84 / 281 / 299 | 93, 82, 81 | 36 | 1.04 | 96 % | 0 % | 4 % | 63 ms / 0.0 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 84 / 279 / 291 | 84, 84, 84 | 40 | 1.03 | 81 % | 0 % | 19 % | 97 ms / 4.0 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 84 / 279 / 336 | 78, 92, 83 | 49 | 1.03 | 88 % | 0 % | 12 % | 61 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 85 / 288 / 331 | 86, 84, 85 | 47 | 0.97 | 95 % | 0 % | 5 % | 106 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 81 / 282 / 322 | 81, 85, 80 | 38 | 1.02 | 97 % | 0 % | 3 % | 61 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### P4, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 65 / 189 / 284 | 65, 66, 63 | 43 | 0.99 | 86 % | 7 % | 7 % | 281 ms / 4.1 s | 0 |
| fmtu | 3 | 0/135 | 63 / 163 / 432 | 63, 63, 63 | 42 | 1.03 | 85 % | 2 % | 12 % | 294 ms / 0.1 s | 0 |
| 448b685f | 3 | 0/135 | 76 / 201 / 349 | 66, 79, 87 | 58 | 0.92 | 72 % | 9 % | 19 % | 282 ms / 8.2 s | 0 |
| fixed95 | 3 | 0/135 | 70 / 161 / 288 | 70, 70, 73 | 51 | - | - | - | - | 280 ms / - | 0 |
| cyclonedds | 3 | 0/135 | 83 / 187 / 399 | 81, 85, 95 | - | - | - | - | - | 42 ms / - | 0 |
| fastdds | 3 | 0/135 | 131 / 359 / 621 | 131, 131, 113 | - | - | - | - | - | 59 ms / - | 0 |
| AUTO@519fd93f | 3 | 0/135 | 66 / 163 / 385 | 72, 66, 65 | 42 | 1.03 | 84 % | 12 % | 4 % | 281 ms / 4.1 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 64 / 165 / 303 | 63, 65, 64 | 48 | 1.02 | 100 % | 0 % | 0 % | 293 ms / 0.1 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 66 / 164 / 280 | 69, 66, 63 | 45 | 0.99 | 71 % | 5 % | 25 % | 280 ms / 4.1 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 63 / 164 / 434 | 63, 63, 66 | 50 | 0.98 | 63 % | 2 % | 36 % | 293 ms / 0.1 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 69 / 178 / 568 | 73, 65, 69 | 50 | 0.97 | 83 % | 8 % | 9 % | 280 ms / 4.1 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 68 / 173 / 432 | 68, 69, 67 | 41 | 0.97 | 94 % | 2 % | 4 % | 308 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**, AUTO@519fd93f **TIE**, AUTO@bdec801c **TIE**, AUTO@86e92d39 **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**, fmtu@519fd93f **TIE**, fmtu@bdec801c **TIE**, fmtu@86e92d39 **WIN**

### P5a, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 52 / 115 / 127 | 52, 55, 52 | 44 | 1.04 | 42 % | 42 % | 16 % | 98 ms / 4.0 s | 0 |
| fmtu | 3 | 0/135 | 56 / 115 / 294 | 55, 58, 56 | 41 | 1.04 | 66 % | 22 % | 12 % | 65 ms / 0.0 s | 0 |
| 448b685f | 3 | 0/135 | 105 / 116 / 149 | 101, 107, 107 | 59 | 1.15 | 31 % | 44 % | 25 % | 100 ms / 4.0 s | 0 |
| fixed95 | 3 | 0/135 | 71 / 117 / 192 | 71, 70, 71 | 50 | - | - | - | - | 61 ms / - | 0 |
| cyclonedds | 3 | 0/135 | 113 / 145 / 224 | 113, 114, 62 | - | - | - | - | - | 41 ms / - | 0 |
| fastdds | 3 | 0/135 | 92 / 251 / 253 | 92, 92, 92 | - | - | - | - | - | 55 ms / - | 0 |
| AUTO@519fd93f | 3 | 0/135 | 94 / 117 / 243 | 84, 113, 84 | 56 | 1.03 | 64 % | 16 % | 19 % | 99 ms / 4.2 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 83 / 117 / 146 | 84, 92, 61 | 43 | 1.03 | 64 % | 23 % | 14 % | 62 ms / 0.0 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 52 / 115 / 237 | 52, 53, 52 | 47 | 1.03 | 48 % | 13 % | 40 % | 102 ms / 4.0 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 52 / 115 / 280 | 72, 50, 50 | 47 | 1.03 | 52 % | 24 % | 24 % | 72 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 88 / 119 / 247 | 87, 90, 87 | 49 | 0.97 | 40 % | 35 % | 25 % | 104 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 87 / 118 / 302 | 85, 95, 87 | 46 | 0.97 | 41 % | 37 % | 21 % | 65 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**, AUTO@519fd93f **WIN**, AUTO@bdec801c **TIE**, AUTO@86e92d39 **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**, fmtu@519fd93f **WIN**, fmtu@bdec801c **TIE**, fmtu@86e92d39 **WIN**

### P5b, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 104 / 120 / 236 | 100, 104, 114 | 53 | 1.03 | 58 % | 24 % | 18 % | 98 ms / 4.0 s | 0 |
| fixed95 | 3 | 0/135 | 72 / 115 / 160 | 72, 71, 73 | 50 | - | - | - | - | 63 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 93 / 116 / 127 | 97, 93, 91 | 54 | 1.03 | 84 % | 7 % | 9 % | 101 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 84 / 119 / 286 | 84, 101, 82 | 46 | 1.03 | 79 % | 7 % | 14 % | 286 ms / 4.0 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 53 / 116 / 235 | 97, 53, 53 | 42 | 1.03 | 74 % | 17 % | 9 % | 108 ms / 4.2 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 59 / 117 / 282 | 52, 47, 75 | 52 | 1.03 | 69 % | 13 % | 18 % | 60 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 87 / 120 / 179 | 86, 87, 87 | 55 | 0.97 | 76 % | 10 % | 15 % | 98 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 87 / 119 / 232 | 87, 89, 87 | 43 | 0.97 | 82 % | 5 % | 13 % | 62 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### P6, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/114 | 44 / 78 / 282 | 45, 42, 48 | 46 | 1.03 | 65 % | 13 % | 22 % | 99 ms / 4.0 s | 0 |
| fixed95 | 3 | 0/114 | 45 / 53 / 280 | 45, 45, 45 | 46 | - | - | - | - | 46 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/114 | 42 / 54 / 286 | 45, 42, 42 | 49 | 1.02 | 81 % | 3 % | 16 % | 98 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/114 | 42 / 53 / 280 | 42, 42, 42 | 28 | 1.02 | 95 % | 5 % | 0 % | 61 ms / 4.0 s | 0 |
| AUTO@bdec801c | 3 | 0/114 | 42 / 55 / 283 | 42, 43, 42 | 44 | 1.02 | 69 % | 1 % | 31 % | 99 ms / 4.0 s | 0 |
| fmtu@bdec801c | 3 | 0/114 | 42 / 51 / 279 | 42, 43, 43 | 33 | 1.03 | 87 % | 0 % | 12 % | 61 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/114 | 44 / 58 / 289 | 44, 44, 43 | 41 | 0.97 | 90 % | 1 % | 9 % | 99 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/114 | 43 / 55 / 325 | 44, 43, 43 | 40 | 0.97 | 99 % | 0 % | 0 % | 63 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### M1, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/45 | 46 / p99 109† / 109 | 46, 42, 46 | 17 | 0.99 | 64 % | 21 % | 15 % | - ms / 4.0 s | 0 |
| fixed95 | 5 | 0/75 | 44 / p99 55† / 78 | 44, 44, 44, 44, 43 | 18 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/46 | 42 / 60 / 100 | 45, 42, 42 | 17 | 1.03 | 70 % | 9 % | 22 % | 99 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 42 / 54 / 289 | 42, 42, 42 | 13 | 1.03 | 73 % | 24 % | 2 % | 60 ms / 0.0 s | 0 |
| AUTO@bdec801c | 3 | 0/45 | 42 / 59 / 110 | 42, 42, 42 | 17 | 1.02 | 77 % | 0 % | 23 % | 97 ms / 4.0 s | 0 |
| fmtu@bdec801c | 3 | 0/45 | 42 / 51 / 289 | 43, 42, 42 | 15 | 1.03 | 79 % | 0 % | 21 % | 281 ms / 4.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/45 | 43 / 54 / 109 | 43, 45, 44 | 18 | 0.97 | 91 % | 0 % | 9 % | 99 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 43 / 54 / 62 | 45, 43, 43 | 13 | 0.97 | 100 % | 0 % | 0 % | 62 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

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
| AUTO@519fd93f | 3 | 0/45 | 321 / 394 / 691 | 317, 316, 324 | 91 | 1.03 | 90 % | 10 % | 0 % | 317 ms / 4.2 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 310 / 530 / 748 | 331, 304, 295 | 75 | 1.02 | 54 % | 22 % | 24 % | 467 ms / 8.2 s | 0 |
| AUTO@bdec801c | 3 | 0/45 | 300 / 423 / 676 | 315, 300, 294 | 107 | 1.06 | 70 % | 22 % | 9 % | 320 ms / 4.3 s | 0 |
| fmtu@bdec801c | 3 | 0/45 | 341 / 627 / 1,364 | 404, 325, 320 | 135 | 1.03 | 62 % | 8 % | 30 % | 459 ms / 4.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/45 | 328 / 381 / 522 | 344, 325, 335 | 105 | 0.97 | 84 % | 16 % | 0 % | 332 ms / 4.2 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 338 / 549 / 862 | 338, 468, 303 | 76 | 0.97 | 69 % | 7 % | 24 % | 364 ms / 0.2 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

## 1 MiB


### RS, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 12 | 5/408 | 388 / 2,732 / 16,033 | 360, 386, 406, 365, 398, 396, 369, 482, 394, 360, 406, 380 | 3,314 | 1.02 | 62 % | 12 % | 26 % | 372 ms / 0.2 s | 0 |
| fixed95 | 3 | 0/102 | 450 / 5,264 / 9,404 | 450, 451, 449 | 13,507 | - | - | - | - | 449 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/102 | 314 / 2,295 / 6,566 | 312, 311, 344 | 726 | 1.02 | 81 % | 1 % | 18 % | 384 ms / 0.3 s | 0 |
| fmtu@519fd93f | 3 | 0/102 | 323 / 2,292 / 6,029 | 311, 429, 315 | 885 | 1.01 | 74 % | 1 % | 25 % | 319 ms / 0.0 s | 0 |
| AUTO@bdec801c | 3 | 0/102 | 308 / 2,262 / 10,480 | 311, 310, 304 | 1,012 | 1.02 | 83 % | 1 % | 16 % | 377 ms / 0.2 s | 0 |
| fmtu@bdec801c | 3 | 0/102 | 306 / 2,236 / 7,162 | 306, 303, 309 | 782 | 1.02 | 89 % | 1 % | 9 % | 324 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/102 | 341 / 2,407 / 7,164 | 339, 336, 347 | 539 | 0.97 | 73 % | 5 % | 22 % | 372 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/102 | 323 / 2,418 / 10,011 | 323, 323, 323 | 469 | 0.97 | 89 % | 1 % | 9 % | 334 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### N1, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 243 / 457 / 955 | 215, 257, 261 | 433 | 0.64 | 27 % | 15 % | 59 % | 334 ms / 4.1 s | 0 |
| fixed95 | 3 | 0/135 | 149 / 310 / 1,671 | 148, 149, 149 | 453 | - | - | - | - | 254 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 161 / 327 / 454 | 153, 162, 168 | 321 | 0.96 | 43 % | 26 % | 31 % | 327 ms / 4.1 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 160 / 402 / 598 | 173, 152, 146 | 173 | 1.03 | 46 % | 24 % | 30 % | 268 ms / 0.0 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 147 / 338 / 468 | 146, 146, 155 | 335 | 0.88 | 65 % | 2 % | 34 % | 320 ms / 0.2 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 146 / 404 / 838 | 146, 161, 143 | 444 | 0.97 | 46 % | 30 % | 25 % | 268 ms / 0.1 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 186 / 411 / 470 | 226, 179, 172 | 331 | 0.58 | 28 % | 15 % | 56 % | 311 ms / 0.3 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 177 / 403 / 492 | 176, 197, 160 | 176 | 0.79 | 51 % | 9 % | 41 % | 284 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### N2, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 221 / 1,137 / 2,121 | 284, 215, 180 | 1,773 | 0.43 | 9 % | 24 % | 68 % | 227 ms / 4.1 s | 0 |
| fixed95 | 3 | 0/135 | 67 / 1,224 / 2,025 | 67, 67, 67 | 2,033 | - | - | - | - | 68 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 73 / 1,230 / 1,756 | 111, 69, 63 | 1,906 | 1.03 | 23 % | 29 % | 48 % | 229 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 66 / 1,225 / 1,970 | 63, 66, 67 | 1,897 | 1.05 | 48 % | 23 % | 28 % | 87 ms / 0.0 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 58 / 1,205 / 1,703 | 56, 56, 62 | 1,826 | 1.05 | 53 % | 9 % | 38 % | 232 ms / 4.0 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 62 / 1,122 / 2,160 | 61, 67, 61 | 1,708 | 1.04 | 61 % | 17 % | 22 % | 79 ms / 0.1 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 66 / 1,313 / 2,802 | 66, 64, 69 | 2,408 | 0.97 | 55 % | 7 % | 38 % | 230 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 64 / 1,308 / 1,768 | 66, 63, 63 | 2,216 | 0.99 | 60 % | 15 % | 25 % | 82 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### N3, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 1/135 | 193 / 992 / 18,685 | 203, 220, 175 | 357 | 0.50 | 29 % | 2 % | 68 % | 300 ms / 8.0 s | 0 |
| fixed95 | 3 | 0/135 | 114 / 190 / 515 | 113, 115, 113 | 138 | - | - | - | - | 116 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 112 / 294 / 1,242 | 146, 112, 104 | 115 | 0.34 | 18 % | 0 % | 82 % | 285 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 104 / 124 / 152 | 108, 105, 101 | 29 | 1.02 | 99 % | 0 % | 1 % | 124 ms / 0.0 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 107 / 184 / 557 | 108, 105, 109 | 159 | 1.02 | 67 % | 0 % | 33 % | 286 ms / 4.0 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 105 / 125 / 330 | 105, 104, 108 | 39 | 1.02 | 99 % | 0 % | 1 % | 128 ms / 0.1 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 117 / 390 / 14,617 | 114, 119, 117 | 185 | 0.61 | 39 % | 0 % | 61 % | 280 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 112 / 135 / 462 | 112, 114, 111 | 36 | 0.98 | 99 % | 0 % | 1 % | 127 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### N4, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 680 / 940 / 1,258 | 680, 652, 689 | 1,572 | 0.94 | 63 % | 4 % | 33 % | 543 ms / 4.1 s | 0 |
| fmtu | 3 | 0/135 | 659 / 970 / 2,059 | 664, 700, 631 | 1,514 | 0.91 | 67 % | 5 % | 28 % | 475 ms / 0.1 s | 0 |
| 448b685f | 3 | 0/135 | 891 / 1,206 / 2,971 | 891, 904, 796 | 2,578 | 0.74 | 42 % | 15 % | 43 % | 534 ms / 0.5 s | 0 |
| fixed95 | 3 | 0/135 | 656 / 956 / 1,663 | 640, 685, 656 | 2,783 | - | - | - | - | 579 ms / - | 0 |
| cyclonedds | 3 | 0/135 | 864 / 1,255 / 1,733 | 955, 790, 879 | - | - | - | - | - | 527 ms / - | 0 |
| fastdds | 3 | 0/135 | 3,569 / 7,416 / 8,378 | 3,672, 2,782, 3,603 | - | - | - | - | - | 1,177 ms / - | 0 |
| AUTO@519fd93f | 3 | 0/135 | 741 / 1,051 / 1,635 | 743, 741, 740 | 1,483 | 0.92 | 63 % | 8 % | 29 % | 564 ms / 0.3 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 822 / 1,138 / 1,723 | 882, 758, 775 | 2,160 | 0.75 | 48 % | 7 % | 45 % | 485 ms / 0.1 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 687 / 962 / 1,248 | 686, 687, 708 | 1,541 | 0.97 | 60 % | 8 % | 32 % | 526 ms / 0.4 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 766 / 1,010 / 1,932 | 839, 732, 732 | 1,562 | 0.76 | 51 % | 6 % | 42 % | 474 ms / 0.1 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 764 / 1,046 / 1,926 | 836, 842, 674 | 1,624 | 0.86 | 58 % | 6 % | 36 % | 526 ms / 4.1 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 749 / 1,107 / 2,147 | 882, 710, 736 | 1,640 | 0.86 | 54 % | 8 % | 38 % | 517 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**, AUTO@519fd93f **WIN**, AUTO@bdec801c **TIE**, AUTO@86e92d39 **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**, fmtu@519fd93f **WIN**, fmtu@bdec801c **WIN**, fmtu@86e92d39 **WIN**

### P7, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 2/135 | 557 / 1,311 / 12,503 | 561, 547, 568 | 4,465 | 0.97 | 52 % | 16 % | 32 % | 494 ms / 0.2 s | 0 |
| fixed95 | 3 | 0/135 | 522 / 1,223 / 1,645 | 529, 520, 520 | 6,135 | - | - | - | - | 517 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 562 / 1,274 / 2,372 | 561, 605, 562 | 1,873 | 1.02 | 61 % | 9 % | 30 % | 493 ms / 0.2 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 568 / 1,270 / 2,193 | 568, 566, 594 | 2,077 | 0.97 | 63 % | 9 % | 28 % | 468 ms / 0.0 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 565 / 1,213 / 2,250 | 554, 566, 626 | 2,071 | 0.88 | 60 % | 4 % | 36 % | 502 ms / 0.2 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 523 / 1,194 / 1,533 | 528, 536, 523 | 1,783 | 1.02 | 70 % | 7 % | 22 % | 465 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 579 / 1,267 / 2,351 | 565, 585, 579 | 1,636 | 0.97 | 63 % | 11 % | 26 % | 490 ms / 0.2 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 590 / 1,262 / 1,592 | 629, 578, 580 | 1,469 | 0.97 | 62 % | 7 % | 31 % | 487 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### S1, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/45 | 2,258 / p99 2,663† / 2,671 | 2,258, 2,257, 2,268 | 432 | 1.02 | 90 % | 7 % | 2 % | - ms / 1.9 s | 0 |
| fixed95 | 5 | 0/75 | 2,374 / p99 2,400† / 2,424 | 2,372, 2,374, 2,385, 2,371, 2,374 | 124 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/45 | 2,281 / 2,308 / 3,140 | 2,281, 2,288, 2,273 | 339 | 1.01 | 89 % | 8 % | 3 % | 2,649 ms / 3.1 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 2,284 / 2,315 / 2,924 | 2,272, 2,280, 2,286 | 311 | 1.01 | 94 % | 5 % | 1 % | 2,709 ms / 2.3 s | 0 |
| AUTO@bdec801c | 3 | 0/45 | 2,251 / 2,299 / 5,706 | 2,252, 2,251, 2,250 | 359 | 1.02 | 89 % | 9 % | 2 % | 3,114 ms / 4.1 s | 0 |
| fmtu@bdec801c | 3 | 0/45 | 2,261 / 2,300 / 2,648 | 2,260, 2,267, 2,262 | 136 | 1.02 | 99 % | 0 % | 1 % | 2,256 ms / 0.1 s | 0 |
| AUTO@86e92d39 | 3 | 0/45 | 2,401 / 2,453 / 2,828 | 2,407, 2,391, 2,400 | 430 | 0.96 | 92 % | 7 % | 1 % | 2,346 ms / 0.9 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 2,404 / 2,419 / 2,429 | 2,403, 2,404, 2,409 | 114 | 0.95 | 100 % | 0 % | 0 % | 2,420 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### M2, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/45 | 506 / p99 803† / 1,081 | 506, 464, 624 | 988 | 0.52 | 32 % | 5 % | 63 % | - ms / 12.1 s | 0 |
| fixed95 | 5 | 0/76 | 371 / p99 489† / 893 | 376, 367, 358, 373, 371 | 282 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/45 | 371 / 566 / 821 | 402, 350, 371 | 344 | 0.71 | 56 % | 0 % | 44 % | 620 ms / 4.1 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 353 / 405 / 628 | 357, 359, 346 | 282 | 1.03 | 75 % | 0 % | 25 % | 389 ms / 0.1 s | 0 |
| AUTO@bdec801c | 3 | 0/45 | 361 / 877 / 1,136 | 367, 359, 361 | 444 | 0.53 | 46 % | 0 % | 54 % | 595 ms / 4.1 s | 0 |
| fmtu@bdec801c | 3 | 0/45 | 360 / 679 / 1,284 | 384, 355, 355 | 365 | 0.87 | 55 % | 0 % | 44 % | 407 ms / 0.2 s | 0 |
| AUTO@86e92d39 | 3 | 0/45 | 373 / 545 / 733 | 385, 367, 363 | 333 | 0.97 | 51 % | 1 % | 48 % | 486 ms / 4.1 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 381 / 854 / 1,760 | 374, 417, 382 | 339 | 0.49 | 43 % | 6 % | 52 % | 416 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### P3, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 634 / 2,258 / 2,355 | 640, 628, 638 | 940 | 1.02 | 77 % | 5 % | 18 % | 369 ms / 0.2 s | 0 |
| fixed95 | 3 | 0/135 | 633 / 2,778 / 6,073 | 635, 635, 630 | 16,819 | - | - | - | - | 626 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 628 / 2,266 / 2,315 | 628, 628, 633 | 353 | 1.03 | 96 % | 0 % | 3 % | 375 ms / 0.2 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 629 / 2,273 / 2,404 | 629, 629, 630 | 320 | 1.02 | 89 % | 1 % | 10 % | 569 ms / 0.3 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 630 / 2,219 / 2,881 | 630, 632, 626 | 1,018 | 1.02 | 88 % | 1 % | 12 % | 371 ms / 0.2 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 626 / 2,210 / 2,294 | 626, 625, 631 | 625 | 1.03 | 94 % | 0 % | 6 % | 322 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 631 / 2,391 / 2,427 | 632, 629, 631 | 348 | 0.97 | 93 % | 0 % | 7 % | 368 ms / 0.2 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 632 / 2,399 / 2,423 | 634, 632, 631 | 445 | 0.97 | 90 % | 2 % | 8 % | 344 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### P4, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 2/135 | 521 / 1,440 / 21,769 | 523, 482, 521 | 1,280 | 1.00 | 72 % | 7 % | 21 % | 2,244 ms / 0.4 s | 0 |
| fixed95 | 3 | 0/135 | 513 / 1,441 / 5,995 | 515, 516, 512 | 9,447 | - | - | - | - | 5,891 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 476 / 1,298 / 2,255 | 480, 476, 469 | 958 | 1.00 | 80 % | 7 % | 13 % | 2,238 ms / 0.3 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 468 / 1,456 / 2,293 | 468, 468, 471 | 340 | 1.01 | 94 % | 0 % | 5 % | 2,293 ms / 0.1 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 468 / 1,268 / 3,207 | 449, 522, 468 | 499 | 1.02 | 90 % | 4 % | 6 % | 2,254 ms / 0.4 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 468 / 1,264 / 2,261 | 448, 485, 449 | 424 | 1.02 | 87 % | 0 % | 13 % | 2,255 ms / 0.1 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 494 / 1,366 / 2,257 | 494, 493, 495 | 363 | 0.97 | 96 % | 4 % | 0 % | 2,244 ms / 0.3 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 495 / 1,366 / 2,414 | 491, 494, 547 | 529 | 0.97 | 87 % | 2 % | 11 % | 2,401 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### P5a, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 890 / 1,227 / 1,603 | 893, 890, 884 | 4,446 | 0.77 | 49 % | 8 % | 43 % | 382 ms / 0.3 s | 0 |
| fixed95 | 3 | 0/135 | 833 / 970 / 1,121 | 833, 830, 834 | 11,518 | - | - | - | - | 476 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 886 / 998 / 1,762 | 890, 823, 889 | 3,725 | 0.98 | 49 % | 12 % | 39 % | 367 ms / 0.2 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 884 / 1,069 / 2,445 | 892, 882, 883 | 4,195 | 1.02 | 79 % | 8 % | 12 % | 318 ms / 0.0 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 883 / 1,048 / 2,086 | 884, 883, 883 | 4,742 | 0.87 | 64 % | 7 % | 30 % | 371 ms / 0.2 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 883 / 1,131 / 2,278 | 883, 883, 883 | 5,662 | 1.02 | 72 % | 6 % | 22 % | 320 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 904 / 1,083 / 1,868 | 902, 884, 937 | 4,411 | 0.97 | 72 % | 11 % | 18 % | 386 ms / 0.2 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 932 / 992 / 1,374 | 889, 866, 938 | 3,869 | 0.97 | 72 % | 7 % | 22 % | 337 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### P5b, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/135 | 884 / 1,005 / 1,638 | 882, 886, 884 | 1,916 | 1.02 | 67 % | 6 % | 27 % | 373 ms / 0.2 s | 0 |
| fixed95 | 3 | 0/135 | 830 / 966 / 1,746 | 830, 880, 764 | 11,137 | - | - | - | - | 478 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/135 | 884 / 904 / 1,262 | 884, 805, 887 | 1,762 | 1.02 | 74 % | 6 % | 20 % | 402 ms / 0.2 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 884 / 904 / 1,384 | 884, 884, 870 | 1,678 | 1.02 | 81 % | 5 % | 14 % | 321 ms / 0.0 s | 0 |
| AUTO@bdec801c | 3 | 0/135 | 768 / 890 / 1,188 | 850, 881, 413 | 1,668 | 1.03 | 87 % | 2 % | 11 % | 375 ms / 0.2 s | 0 |
| fmtu@bdec801c | 3 | 0/135 | 883 / 926 / 2,253 | 883, 883, 883 | 1,696 | 1.02 | 77 % | 3 % | 21 % | 322 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 880 / 946 / 1,225 | 873, 846, 935 | 1,608 | 0.97 | 74 % | 5 % | 20 % | 371 ms / 0.2 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 888 / 953 / 1,164 | 846, 912, 888 | 1,679 | 0.97 | 89 % | 5 % | 6 % | 336 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### P6, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/114 | 328 / 473 / 3,686 | 326, 322, 331 | 2,597 | 0.96 | 57 % | 15 % | 28 % | 374 ms / 0.2 s | 0 |
| fixed95 | 3 | 0/114 | 330 / 340 / 5,339 | 331, 331, 330 | 2,236 | - | - | - | - | 330 ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/114 | 305 / 456 / 5,220 | 311, 302, 304 | 614 | 0.96 | 60 % | 7 % | 32 % | 396 ms / 0.2 s | 0 |
| fmtu@519fd93f | 3 | 0/114 | 303 / 445 / 7,925 | 303, 303, 304 | 1,173 | 1.02 | 69 % | 7 % | 24 % | 322 ms / 0.0 s | 0 |
| AUTO@bdec801c | 3 | 0/114 | 299 / 374 / 4,495 | 299, 300, 299 | 957 | 1.02 | 70 % | 5 % | 25 % | 374 ms / 4.0 s | 0 |
| fmtu@bdec801c | 3 | 0/114 | 300 / 346 / 4,636 | 304, 299, 302 | 764 | 1.02 | 83 % | 1 % | 16 % | 324 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/114 | 316 / 378 / 6,412 | 317, 316, 317 | 781 | 0.97 | 74 % | 6 % | 21 % | 370 ms / 0.2 s | 0 |
| fmtu@86e92d39 | 3 | 0/114 | 317 / 347 / 6,081 | 319, 317, 317 | 1,105 | 0.97 | 71 % | 9 % | 20 % | 335 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### M1, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 0 | no data ||||||||||
| fmtu | 0 | no data ||||||||||
| 448b685f | 3 | 0/45 | 348 / p99 559† / 840 | 348, 361, 316 | 1,016 | 0.78 | 47 % | 12 % | 41 % | - ms / 0.2 s | 0 |
| fixed95 | 5 | 0/75 | 323 / p99 333† / 357 | 323, 326, 323, 323, 323 | 124 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 0 | no data ||||||||||
| fastdds | 0 | no data ||||||||||
| AUTO@519fd93f | 3 | 0/45 | 305 / 388 / 580 | 304, 305, 307 | 158 | 1.02 | 71 % | 1 % | 28 % | 388 ms / 0.3 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 301 / 319 / 577 | 300, 301, 306 | 116 | 1.03 | 80 % | 0 % | 20 % | 321 ms / 0.0 s | 0 |
| AUTO@bdec801c | 3 | 0/45 | 299 / 311 / 369 | 299, 302, 299 | 158 | 1.02 | 84 % | 0 % | 16 % | 367 ms / 0.2 s | 0 |
| fmtu@bdec801c | 3 | 0/45 | 301 / 340 / 743 | 300, 301, 302 | 124 | 1.03 | 70 % | 0 % | 30 % | 323 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/45 | 320 / 330 / 380 | 320, 322, 318 | 161 | 0.97 | 76 % | 1 % | 23 % | 379 ms / 0.2 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 316 / 343 / 536 | 318, 316, 316 | 253 | 0.97 | 83 % | 1 % | 16 % | 335 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@bdec801c n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@bdec801c n/a, fmtu@86e92d39 n/a

### S2, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/45 | 2,329 / 2,999 / 3,959 | 2,320, 2,278, 2,556 | 1,016 | 1.02 | 82 % | 8 % | 10 % | 2,556 ms / 4.8 s | 0 |
| fmtu | 3 | 0/45 | 2,365 / 3,100 / 3,382 | 2,362, 2,368, 2,388 | 674 | 1.02 | 84 % | 4 % | 13 % | 2,404 ms / 0.2 s | 1 |
| 448b685f | 3 | 0/45 | 2,641 / p99 4,490† / 5,051 | 2,745, 2,633, 2,641 | 2,160 | 1.02 | 52 % | 24 % | 25 % | - ms / 1.6 s | 0 |
| fixed95 | 5 | 0/75 | 2,499 / p99 2,731† / 3,381 | 2,510, 2,484, 2,499, 2,466, 2,523 | 567 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 3 | 0/45 | 3,802 / 4,282 / 4,611 | 3,857, 3,917, 3,748 | - | - | - | - | - | 3,517 ms / - | 0 |
| fastdds | 3 | 20/45 | 27,152 / 30,721 / 31,196 | 29,631, 26,727, 27,353 | - | - | - | - | - | 12,924 ms / - | 0 |
| AUTO@519fd93f | 3 | 0/45 | 2,390 / 3,584 / 9,355 | 2,365, 2,515, 2,389 | 1,150 | 1.02 | 79 % | 10 % | 11 % | 7,048 ms / 2.6 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 2,391 / 3,622 / 6,550 | 2,367, 2,565, 2,602 | 2,176 | 1.03 | 62 % | 18 % | 20 % | 2,764 ms / 1.5 s | 0 |
| AUTO@bdec801c | 3 | 0/45 | 2,324 / 3,096 / 5,129 | 2,293, 2,342, 2,320 | 1,050 | 1.03 | 81 % | 12 % | 8 % | 3,304 ms / 3.2 s | 0 |
| fmtu@bdec801c | 3 | 0/45 | 2,351 / 2,888 / 3,935 | 2,304, 2,295, 2,367 | 673 | 1.03 | 86 % | 1 % | 13 % | 2,395 ms / 0.1 s | 0 |
| AUTO@86e92d39 | 3 | 0/45 | 2,504 / 3,597 / 6,050 | 2,492, 2,602, 2,481 | 1,289 | 0.97 | 71 % | 12 % | 17 % | 3,132 ms / 1.8 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 2,504 / 3,208 / 3,680 | 2,489, 2,455, 2,541 | 781 | 0.97 | 87 % | 4 % | 9 % | 2,521 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**, AUTO@519fd93f **TIE**, AUTO@bdec801c **TIE**, AUTO@86e92d39 **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**, fmtu@519fd93f **TIE**, fmtu@bdec801c **TIE**, fmtu@86e92d39 **WIN**

† old build without a per-sample trace: median of the per-run p50, median of the per-run p99 (no p90), max of the per-run max.

## Totals (WIN / TIE / LOSE over the 15 workloads, strict per-run p50)

| payload | arm | vs CycloneDDS | vs Fast DDS | vs fixed 95 % | vs ADAPTIVE 448b685f | vs the same arm at 519fd93f | vs the same arm at bdec801c | vs the same arm at 86e92d39 |
|---|---|---|---|---|---|---|---|---|
| 128 KiB | AUTO | 2/0/0 | 2/0/0 | 2/0/0 | 1/1/0 | 1/1/0 | 0/2/0 | 1/1/0 |
| 128 KiB | fmtu | 2/0/0 | 2/0/0 | 2/0/0 | 2/0/0 | 1/1/0 | 0/2/0 | 2/0/0 |
| 1 MiB | AUTO | 2/0/0 | 2/0/0 | 0/2/0 | 2/0/0 | 1/1/0 | 0/2/0 | 0/2/0 |
| 1 MiB | fmtu | 2/0/0 | 2/0/0 | 1/1/0 | 2/0/0 | 1/1/0 | 1/1/0 | 2/0/0 |
