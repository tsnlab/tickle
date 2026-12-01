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
| AUTO@86e92d39 | 3 | 0/102 | 53 / 290 / 318 | 57, 53, 50 | 41 | 0.97 | 73 % | 16 % | 12 % | 108 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/102 | 54 / 291 / 640 | 52, 56, 54 | 38 | 0.97 | 69 % | 12 % | 19 % | 61 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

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
| AUTO@86e92d39 | 3 | 0/135 | 39 / 63 / 115 | 32, 40, 40 | 30 | 0.91 | 40 % | 25 % | 36 % | 114 ms / 12.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 40 / 62 / 83 | 39, 38, 40 | 19 | 0.89 | 41 % | 16 % | 43 % | 61 ms / 4.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

### N2, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 1 | 0/45 | 14 / 127 / 220 | 14 | 2 | 1.05 | 80 % | 0 % | 20 % | 105 ms / 8.0 s | 0 |
| fmtu | 1 | 0/45 | 14 / 127 / 220 | 14 | 5 | 1.05 | 74 % | 1 % | 25 % | 38 ms / 4.0 s | 0 |
| 448b685f | 3 | 0/135 | 55 / 144 / 322 | 44, 47, 59 | 47 | 0.16 | 0 % | 16 % | 84 % | 105 ms / never | 0 |
| fixed95 | 3 | 0/135 | 15 / 127 / 304 | 15, 15, 15 | 55 | - | - | - | - | 16 ms / - | 0 |
| cyclonedds | 1 | 0/45 | 14 / 143 / 223 | 14 | - | - | - | - | - | 14 ms / - | 0 |
| fastdds | 1 | 0/45 | 14 / 167 / 250 | 14 | - | - | - | - | - | 14 ms / - | 0 |
| AUTO@519fd93f | 3 | 0/135 | 15 / 129 / 281 | 14, 15, 15 | 45 | 1.05 | 69 % | 0 % | 31 % | 104 ms / 8.0 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 14 / 128 / 315 | 14, 14, 15 | 6 | 1.06 | 66 % | 34 % | 1 % | 39 ms / 4.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 16 / 150 / 398 | 16, 20, 16 | 95 | 1.00 | 74 % | 10 % | 16 % | 106 ms / 8.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 19 / 153 / 397 | 19, 16, 20 | 98 | 1.00 | 84 % | 8 % | 8 % | 40 ms / 4.0 s | 0 |

- **AUTO** vs cyclonedds **LOSE**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**, AUTO@519fd93f **WIN**, AUTO@86e92d39 **WIN**
- **fmtu** vs cyclonedds **LOSE**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**, fmtu@519fd93f **WIN**, fmtu@86e92d39 **WIN**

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
| AUTO@86e92d39 | 3 | 0/135 | 29 / 50 / 117 | 27, 31, 29 | 55 | 0.98 | 77 % | 0 % | 23 % | 115 ms / 8.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 26 / 41 / 69 | 26, 27, 26 | 3 | 0.98 | 85 % | 0 % | 15 % | 48 ms / 4.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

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
| AUTO@86e92d39 | 3 | 0/135 | 118 / 165 / 344 | 113, 122, 119 | 177 | 0.87 | 63 % | 7 % | 30 % | 162 ms / 8.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 122 / 197 / 1,220 | 130, 123, 118 | 165 | 0.73 | 48 % | 7 % | 44 % | 247 ms / 4.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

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
| AUTO@86e92d39 | 3 | 0/135 | 83 / 161 / 196 | 85, 83, 80 | 51 | 0.85 | 53 % | 10 % | 37 % | 98 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 77 / 149 / 192 | 76, 78, 77 | 50 | 0.97 | 70 % | 10 % | 20 % | 76 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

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
| AUTO@86e92d39 | 3 | 0/45 | 291 / 300 / 673 | 291, 291, 290 | 30 | 0.97 | 72 % | 20 % | 8 % | 283 ms / 4.1 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 287 / 296 / 309 | 283, 291, 291 | 15 | 0.97 | 100 % | 0 % | 0 % | 299 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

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
| AUTO@86e92d39 | 3 | 0/45 | 84 / 132 / 833 | 98, 85, 78 | 35 | 0.85 | 66 % | 0 % | 34 % | 132 ms / 16.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 98 / 159 / 314 | 99, 104, 85 | 58 | 0.54 | 36 % | 0 % | 64 % | 138 ms / 12.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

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
| AUTO@86e92d39 | 3 | 0/135 | 85 / 288 / 331 | 86, 84, 85 | 47 | 0.97 | 95 % | 0 % | 5 % | 106 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 81 / 282 / 322 | 81, 85, 80 | 38 | 1.02 | 97 % | 0 % | 3 % | 61 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

### P4, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 1 | 0/45 | 76 / 162 / 386 | 76 | 36 | 1.04 | 36 % | 22 % | 42 % | 280 ms / 8.1 s | 0 |
| fmtu | 1 | 0/45 | 70 / 162 / 293 | 70 | 43 | 0.92 | 74 % | 0 % | 26 % | 293 ms / 0.1 s | 0 |
| 448b685f | 3 | 0/135 | 76 / 201 / 349 | 66, 79, 87 | 58 | 0.92 | 72 % | 9 % | 19 % | 282 ms / 8.2 s | 0 |
| fixed95 | 3 | 0/135 | 70 / 161 / 288 | 70, 70, 73 | 51 | - | - | - | - | 280 ms / - | 0 |
| cyclonedds | 1 | 0/45 | 82 / 193 / 276 | 82 | - | - | - | - | - | 42 ms / - | 0 |
| fastdds | 1 | 0/45 | 131 / 359 / 493 | 131 | - | - | - | - | - | 46 ms / - | 0 |
| AUTO@519fd93f | 3 | 0/135 | 66 / 163 / 385 | 72, 66, 65 | 42 | 1.03 | 84 % | 12 % | 4 % | 281 ms / 4.1 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 64 / 165 / 303 | 63, 65, 64 | 48 | 1.02 | 100 % | 0 % | 0 % | 293 ms / 0.1 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 69 / 178 / 568 | 73, 65, 69 | 50 | 0.97 | 83 % | 8 % | 9 % | 280 ms / 4.1 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 68 / 173 / 432 | 68, 69, 67 | 41 | 0.97 | 94 % | 2 % | 4 % | 308 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **TIE**, AUTO@519fd93f **LOSE**, AUTO@86e92d39 **LOSE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**, fmtu@519fd93f **LOSE**, fmtu@86e92d39 **LOSE**

### P5a, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 1 | 0/45 | 56 / 115 / 116 | 56 | 42 | 1.04 | 55 % | 30 % | 15 % | 110 ms / 4.0 s | 0 |
| fmtu | 1 | 0/45 | 52 / 115 / 116 | 52 | 39 | 1.03 | 36 % | 32 % | 32 % | 59 ms / 0.0 s | 0 |
| 448b685f | 3 | 0/135 | 105 / 116 / 149 | 101, 107, 107 | 59 | 1.15 | 31 % | 44 % | 25 % | 100 ms / 4.0 s | 0 |
| fixed95 | 3 | 0/135 | 71 / 117 / 192 | 71, 70, 71 | 50 | - | - | - | - | 61 ms / - | 0 |
| cyclonedds | 1 | 0/45 | 127 / 153 / 224 | 127 | - | - | - | - | - | 40 ms / - | 0 |
| fastdds | 1 | 0/45 | 92 / 251 / 253 | 92 | - | - | - | - | - | 46 ms / - | 0 |
| AUTO@519fd93f | 3 | 0/135 | 94 / 117 / 243 | 84, 113, 84 | 56 | 1.03 | 64 % | 16 % | 19 % | 99 ms / 4.2 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 83 / 117 / 146 | 84, 92, 61 | 43 | 1.03 | 64 % | 23 % | 14 % | 62 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 88 / 119 / 247 | 87, 90, 87 | 49 | 0.97 | 40 % | 35 % | 25 % | 104 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 87 / 118 / 302 | 85, 95, 87 | 46 | 0.97 | 41 % | 37 % | 21 % | 65 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**, AUTO@519fd93f **WIN**, AUTO@86e92d39 **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**, fmtu@519fd93f **WIN**, fmtu@86e92d39 **WIN**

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
| AUTO@86e92d39 | 3 | 0/135 | 87 / 120 / 179 | 86, 87, 87 | 55 | 0.97 | 76 % | 10 % | 15 % | 98 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 87 / 119 / 232 | 87, 89, 87 | 43 | 0.97 | 82 % | 5 % | 13 % | 62 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

### P6, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 1 | 0/38 | 42 / 78 / 279 | 42 | 33 | 1.02 | 80 % | 1 % | 20 % | 105 ms / 4.0 s | 0 |
| fmtu | 1 | 0/38 | 42 / 51 / 279 | 42 | 40 | 1.03 | 86 % | 14 % | 0 % | 60 ms / 0.0 s | 0 |
| 448b685f | 3 | 0/114 | 44 / 78 / 282 | 45, 42, 48 | 46 | 1.03 | 65 % | 13 % | 22 % | 99 ms / 4.0 s | 0 |
| fixed95 | 3 | 0/114 | 45 / 53 / 280 | 45, 45, 45 | 46 | - | - | - | - | 46 ms / - | 0 |
| cyclonedds | 1 | 0/37 | 55 / 130 / 276 | 55 | - | - | - | - | - | 41 ms / - | 0 |
| fastdds | 1 | 0/37 | 89 / 92 / 500 | 89 | - | - | - | - | - | 50 ms / - | 0 |
| AUTO@519fd93f | 3 | 0/114 | 42 / 54 / 286 | 45, 42, 42 | 49 | 1.02 | 81 % | 3 % | 16 % | 98 ms / 4.0 s | 0 |
| fmtu@519fd93f | 3 | 0/114 | 42 / 53 / 280 | 42, 42, 42 | 28 | 1.02 | 95 % | 5 % | 0 % | 61 ms / 4.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/114 | 44 / 58 / 289 | 44, 44, 43 | 41 | 0.97 | 90 % | 1 % | 9 % | 99 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/114 | 43 / 55 / 325 | 44, 43, 43 | 40 | 0.97 | 99 % | 0 % | 0 % | 63 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**, AUTO@519fd93f **WIN**, AUTO@86e92d39 **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**, fmtu@519fd93f **WIN**, fmtu@86e92d39 **WIN**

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
| AUTO@86e92d39 | 3 | 0/45 | 43 / 54 / 109 | 43, 45, 44 | 18 | 0.97 | 91 % | 0 % | 9 % | 99 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 43 / 54 / 62 | 45, 43, 43 | 13 | 0.97 | 100 % | 0 % | 0 % | 62 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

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
| AUTO@86e92d39 | 3 | 0/45 | 328 / 381 / 522 | 344, 325, 335 | 105 | 0.97 | 84 % | 16 % | 0 % | 332 ms / 4.2 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 338 / 549 / 862 | 338, 468, 303 | 76 | 0.97 | 69 % | 7 % | 24 % | 364 ms / 0.2 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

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
| AUTO@86e92d39 | 3 | 0/102 | 341 / 2,407 / 7,164 | 339, 336, 347 | 539 | 0.97 | 73 % | 5 % | 22 % | 372 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/102 | 323 / 2,418 / 10,011 | 323, 323, 323 | 469 | 0.97 | 89 % | 1 % | 9 % | 334 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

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
| AUTO@86e92d39 | 3 | 0/135 | 186 / 411 / 470 | 226, 179, 172 | 331 | 0.58 | 28 % | 15 % | 56 % | 311 ms / 0.3 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 177 / 403 / 492 | 176, 197, 160 | 176 | 0.79 | 51 % | 9 % | 41 % | 284 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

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
| AUTO@86e92d39 | 3 | 0/135 | 66 / 1,313 / 2,802 | 66, 64, 69 | 2,408 | 0.97 | 55 % | 7 % | 38 % | 230 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 64 / 1,308 / 1,768 | 66, 63, 63 | 2,216 | 0.99 | 60 % | 15 % | 25 % | 82 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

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
| AUTO@86e92d39 | 3 | 0/135 | 117 / 390 / 14,617 | 114, 119, 117 | 185 | 0.61 | 39 % | 0 % | 61 % | 280 ms / 4.0 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 112 / 135 / 462 | 112, 114, 111 | 36 | 0.98 | 99 % | 0 % | 1 % | 127 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

### N4, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 1 | 0/45 | 680 / 907 / 1,192 | 680 | 1,567 | 1.00 | 73 % | 2 % | 25 % | 558 ms / 0.4 s | 0 |
| fmtu | 1 | 0/45 | 665 / 923 / 1,081 | 665 | 1,941 | 0.99 | 59 % | 9 % | 31 % | 486 ms / 0.1 s | 0 |
| 448b685f | 3 | 0/135 | 891 / 1,206 / 2,971 | 891, 904, 796 | 2,578 | 0.74 | 42 % | 15 % | 43 % | 534 ms / 0.5 s | 0 |
| fixed95 | 3 | 0/135 | 656 / 956 / 1,663 | 640, 685, 656 | 2,783 | - | - | - | - | 579 ms / - | 0 |
| cyclonedds | 1 | 0/45 | 933 / 1,271 / 1,839 | 933 | - | - | - | - | - | 541 ms / - | 0 |
| fastdds | 1 | 0/45 | 4,274 / 7,625 / 8,901 | 4,274 | - | - | - | - | - | 1,222 ms / - | 0 |
| AUTO@519fd93f | 3 | 0/135 | 741 / 1,051 / 1,635 | 743, 741, 740 | 1,483 | 0.92 | 63 % | 8 % | 29 % | 564 ms / 0.3 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 822 / 1,138 / 1,723 | 882, 758, 775 | 2,160 | 0.75 | 48 % | 7 % | 45 % | 485 ms / 0.1 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 764 / 1,046 / 1,926 | 836, 842, 674 | 1,624 | 0.86 | 58 % | 6 % | 36 % | 526 ms / 4.1 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 749 / 1,107 / 2,147 | 882, 710, 736 | 1,640 | 0.86 | 54 % | 8 % | 38 % | 517 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**, AUTO@519fd93f **WIN**, AUTO@86e92d39 **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**, fmtu@519fd93f **WIN**, fmtu@86e92d39 **WIN**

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
| AUTO@86e92d39 | 3 | 0/135 | 579 / 1,267 / 2,351 | 565, 585, 579 | 1,636 | 0.97 | 63 % | 11 % | 26 % | 490 ms / 0.2 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 590 / 1,262 / 1,592 | 629, 578, 580 | 1,469 | 0.97 | 62 % | 7 % | 31 % | 487 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

### S1, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 1 | 0/15 | 2,262 / 2,286 / 2,643 | 2,262 | 309 | 1.02 | 90 % | 8 % | 3 % | 2,643 ms / 2.0 s | 0 |
| fmtu | 1 | 0/15 | 2,268 / 2,338 / 2,369 | 2,268 | 121 | 1.02 | 99 % | 0 % | 1 % | 2,240 ms / 0.1 s | 0 |
| 448b685f | 3 | 0/45 | 2,258 / p99 2,663† / 2,671 | 2,258, 2,257, 2,268 | 432 | 1.02 | 90 % | 7 % | 2 % | - ms / 1.9 s | 0 |
| fixed95 | 5 | 0/75 | 2,374 / p99 2,400† / 2,424 | 2,372, 2,374, 2,385, 2,371, 2,374 | 124 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 1 | 0/15 | 2,544 / 2,584 / 2,671 | 2,544 | - | - | - | - | - | 2,484 ms / - | 0 |
| fastdds | 1 | 7/15 | 33,408 / 34,408 / 34,408 | 33,408 | - | - | - | - | - | 16,066 ms / - | 0 |
| AUTO@519fd93f | 3 | 0/45 | 2,281 / 2,308 / 3,140 | 2,281, 2,288, 2,273 | 339 | 1.01 | 89 % | 8 % | 3 % | 2,649 ms / 3.1 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 2,284 / 2,315 / 2,924 | 2,272, 2,280, 2,286 | 311 | 1.01 | 94 % | 5 % | 1 % | 2,709 ms / 2.3 s | 0 |
| AUTO@86e92d39 | 3 | 0/45 | 2,401 / 2,453 / 2,828 | 2,407, 2,391, 2,400 | 430 | 0.96 | 92 % | 7 % | 1 % | 2,346 ms / 0.9 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 2,404 / 2,419 / 2,429 | 2,403, 2,404, 2,409 | 114 | 0.95 | 100 % | 0 % | 0 % | 2,420 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**, AUTO@519fd93f **WIN**, AUTO@86e92d39 **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**, fmtu@519fd93f **WIN**, fmtu@86e92d39 **WIN**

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
| AUTO@86e92d39 | 3 | 0/45 | 373 / 545 / 733 | 385, 367, 363 | 333 | 0.97 | 51 % | 1 % | 48 % | 486 ms / 4.1 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 381 / 854 / 1,760 | 374, 417, 382 | 339 | 0.49 | 43 % | 6 % | 52 % | 416 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

### P3, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 1 | 0/45 | 633 / 2,242 / 2,286 | 633 | 1,076 | 1.02 | 82 % | 0 % | 18 % | 458 ms / 4.0 s | 0 |
| fmtu | 1 | 0/45 | 625 / 2,224 / 2,341 | 625 | 688 | 1.03 | 81 % | 0 % | 19 % | 324 ms / 0.0 s | 0 |
| 448b685f | 3 | 0/135 | 634 / 2,258 / 2,355 | 640, 628, 638 | 940 | 1.02 | 77 % | 5 % | 18 % | 369 ms / 0.2 s | 0 |
| fixed95 | 3 | 0/135 | 633 / 2,778 / 6,073 | 635, 635, 630 | 16,819 | - | - | - | - | 626 ms / - | 0 |
| cyclonedds | 1 | 0/45 | 819 / 2,435 / 3,489 | 819 | - | - | - | - | - | 756 ms / - | 0 |
| fastdds | 1 | 6/45 | 2,256 / 28,695 / 29,533 | 2,256 | - | - | - | - | - | 1,041 ms / - | 0 |
| AUTO@519fd93f | 3 | 0/135 | 628 / 2,266 / 2,315 | 628, 628, 633 | 353 | 1.03 | 96 % | 0 % | 3 % | 375 ms / 0.2 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 629 / 2,273 / 2,404 | 629, 629, 630 | 320 | 1.02 | 89 % | 1 % | 10 % | 569 ms / 0.3 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 631 / 2,391 / 2,427 | 632, 629, 631 | 348 | 0.97 | 93 % | 0 % | 7 % | 368 ms / 0.2 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 632 / 2,399 / 2,423 | 634, 632, 631 | 445 | 0.97 | 90 % | 2 % | 8 % | 344 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**, AUTO@519fd93f **TIE**, AUTO@86e92d39 **LOSE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**, fmtu@519fd93f **WIN**, fmtu@86e92d39 **WIN**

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
| AUTO@86e92d39 | 3 | 0/135 | 494 / 1,366 / 2,257 | 494, 493, 495 | 363 | 0.97 | 96 % | 4 % | 0 % | 2,244 ms / 0.3 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 495 / 1,366 / 2,414 | 491, 494, 547 | 529 | 0.97 | 87 % | 2 % | 11 % | 2,401 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

### P5a, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 1 | 0/45 | 883 / 924 / 1,535 | 883 | 3,849 | 1.02 | 64 % | 6 % | 30 % | 368 ms / 0.2 s | 0 |
| fmtu | 1 | 0/45 | 834 / 971 / 1,232 | 834 | 4,057 | 0.99 | 60 % | 6 % | 33 % | 322 ms / 0.0 s | 0 |
| 448b685f | 3 | 0/135 | 890 / 1,227 / 1,603 | 893, 890, 884 | 4,446 | 0.77 | 49 % | 8 % | 43 % | 382 ms / 0.3 s | 0 |
| fixed95 | 3 | 0/135 | 833 / 970 / 1,121 | 833, 830, 834 | 11,518 | - | - | - | - | 476 ms / - | 0 |
| cyclonedds | 1 | 0/45 | 828 / 1,029 / 1,219 | 828 | - | - | - | - | - | 748 ms / - | 0 |
| fastdds | 1 | 0/45 | 1,197 / 4,177 / 4,997 | 1,197 | - | - | - | - | - | 942 ms / - | 0 |
| AUTO@519fd93f | 3 | 0/135 | 886 / 998 / 1,762 | 890, 823, 889 | 3,725 | 0.98 | 49 % | 12 % | 39 % | 367 ms / 0.2 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 884 / 1,069 / 2,445 | 892, 882, 883 | 4,195 | 1.02 | 79 % | 8 % | 12 % | 318 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 904 / 1,083 / 1,868 | 902, 884, 937 | 4,411 | 0.97 | 72 % | 11 % | 18 % | 386 ms / 0.2 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 932 / 992 / 1,374 | 889, 866, 938 | 3,869 | 0.97 | 72 % | 7 % | 22 % | 337 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds **LOSE**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **WIN**, AUTO@519fd93f **TIE**, AUTO@86e92d39 **WIN**
- **fmtu** vs cyclonedds **LOSE**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**, fmtu@519fd93f **WIN**, fmtu@86e92d39 **WIN**

### P5b, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 1 | 0/45 | 883 / 892 / 1,122 | 883 | 1,919 | 1.02 | 89 % | 2 % | 8 % | 418 ms / 0.1 s | 0 |
| fmtu | 1 | 0/45 | 883 / 998 / 1,171 | 883 | 2,550 | 1.02 | 76 % | 4 % | 20 % | 590 ms / 4.1 s | 0 |
| 448b685f | 3 | 0/135 | 884 / 1,005 / 1,638 | 882, 886, 884 | 1,916 | 1.02 | 67 % | 6 % | 27 % | 373 ms / 0.2 s | 0 |
| fixed95 | 3 | 0/135 | 830 / 966 / 1,746 | 830, 880, 764 | 11,137 | - | - | - | - | 478 ms / - | 0 |
| cyclonedds | 1 | 0/45 | 921 / 1,030 / 1,119 | 921 | - | - | - | - | - | 749 ms / - | 0 |
| fastdds | 1 | 1/45 | 3,951 / 7,089 / 8,904 | 3,951 | - | - | - | - | - | 1,032 ms / - | 0 |
| AUTO@519fd93f | 3 | 0/135 | 884 / 904 / 1,262 | 884, 805, 887 | 1,762 | 1.02 | 74 % | 6 % | 20 % | 402 ms / 0.2 s | 0 |
| fmtu@519fd93f | 3 | 0/135 | 884 / 904 / 1,384 | 884, 884, 870 | 1,678 | 1.02 | 81 % | 5 % | 14 % | 321 ms / 0.0 s | 0 |
| AUTO@86e92d39 | 3 | 0/135 | 880 / 946 / 1,225 | 873, 846, 935 | 1,608 | 0.97 | 74 % | 5 % | 20 % | 371 ms / 0.2 s | 0 |
| fmtu@86e92d39 | 3 | 0/135 | 888 / 953 / 1,164 | 846, 912, 888 | 1,679 | 0.97 | 89 % | 5 % | 6 % | 336 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **TIE**, AUTO@519fd93f **TIE**, AUTO@86e92d39 **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **TIE**, fmtu@519fd93f **TIE**, fmtu@86e92d39 **TIE**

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
| AUTO@86e92d39 | 3 | 0/114 | 316 / 378 / 6,412 | 317, 316, 317 | 781 | 0.97 | 74 % | 6 % | 21 % | 370 ms / 0.2 s | 0 |
| fmtu@86e92d39 | 3 | 0/114 | 317 / 347 / 6,081 | 319, 317, 317 | 1,105 | 0.97 | 71 % | 9 % | 20 % | 335 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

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
| AUTO@86e92d39 | 3 | 0/45 | 320 / 330 / 380 | 320, 322, 318 | 161 | 0.97 | 76 % | 1 % | 23 % | 379 ms / 0.2 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 316 / 343 / 536 | 318, 316, 316 | 253 | 0.97 | 83 % | 1 % | 16 % | 335 ms / 0.0 s | 0 |

- **AUTO** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, AUTO@519fd93f n/a, AUTO@86e92d39 n/a
- **fmtu** vs cyclonedds n/a, fastdds n/a, fixed95 n/a, 448b685f n/a, fmtu@519fd93f n/a, fmtu@86e92d39 n/a

### S2, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 1 | 0/15 | 2,357 / 2,964 / 3,271 | 2,357 | 999 | 1.03 | 82 % | 8 % | 11 % | 2,859 ms / 1.4 s | 0 |
| fmtu | 1 | 0/15 | 2,275 / 2,676 / 3,178 | 2,275 | 632 | 1.07 | 95 % | 0 % | 5 % | 2,338 ms / 0.1 s | 0 |
| 448b685f | 3 | 0/45 | 2,641 / p99 4,490† / 5,051 | 2,745, 2,633, 2,641 | 2,160 | 1.02 | 52 % | 24 % | 25 % | - ms / 1.6 s | 0 |
| fixed95 | 5 | 0/75 | 2,499 / p99 2,731† / 3,381 | 2,510, 2,484, 2,499, 2,466, 2,523 | 567 | - | - | - | - | - ms / - | 0 |
| cyclonedds | 1 | 0/15 | 3,780 / 4,308 / 4,433 | 3,780 | - | - | - | - | - | 3,490 ms / - | 0 |
| fastdds | 1 | 7/15 | 27,693 / 32,296 / 32,296 | 27,693 | - | - | - | - | - | 13,459 ms / - | 0 |
| AUTO@519fd93f | 3 | 0/45 | 2,390 / 3,584 / 9,355 | 2,365, 2,515, 2,389 | 1,150 | 1.02 | 79 % | 10 % | 11 % | 7,048 ms / 2.6 s | 0 |
| fmtu@519fd93f | 3 | 0/45 | 2,391 / 3,622 / 6,550 | 2,367, 2,565, 2,602 | 2,176 | 1.03 | 62 % | 18 % | 20 % | 2,764 ms / 1.5 s | 0 |
| AUTO@86e92d39 | 3 | 0/45 | 2,504 / 3,597 / 6,050 | 2,492, 2,602, 2,481 | 1,289 | 0.97 | 71 % | 12 % | 17 % | 3,132 ms / 1.8 s | 0 |
| fmtu@86e92d39 | 3 | 0/45 | 2,504 / 3,208 / 3,680 | 2,489, 2,455, 2,541 | 781 | 0.97 | 87 % | 4 % | 9 % | 2,521 ms / 0.1 s | 0 |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**, AUTO@519fd93f **WIN**, AUTO@86e92d39 **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**, fmtu@519fd93f **WIN**, fmtu@86e92d39 **WIN**

† old build without a per-sample trace: median of the per-run p50, median of the per-run p99 (no p90), max of the per-run max.

## Totals (WIN / TIE / LOSE over the 15 workloads, strict per-run p50)

| payload | arm | vs CycloneDDS | vs Fast DDS | vs fixed 95 % | vs ADAPTIVE 448b685f | vs the same arm at 519fd93f | vs the same arm at 86e92d39 |
|---|---|---|---|---|---|---|---|
| 128 KiB | AUTO | 3/0/1 | 4/0/0 | 3/0/1 | 2/2/0 | 3/0/1 | 3/0/1 |
| 128 KiB | fmtu | 3/0/1 | 4/0/0 | 3/1/0 | 2/2/0 | 3/0/1 | 3/0/1 |
| 1 MiB | AUTO | 5/0/1 | 6/0/0 | 2/2/2 | 3/3/0 | 3/3/0 | 3/2/1 |
| 1 MiB | fmtu | 5/0/1 | 6/0/0 | 3/2/1 | 4/2/0 | 5/1/0 | 5/1/0 |
