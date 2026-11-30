# Packet-train benchmark: scoring tables


## 128 KiB


### RS, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/102 | 53 / 290 / 318 | 57, 53, 50 | 41 | 0.97 | 73 % | 16 % | 12 % | 108 ms / 4.0 s |
| fmtu | 3 | 0/102 | 54 / 291 / 640 | 52, 56, 54 | 38 | 0.97 | 69 % | 12 % | 19 % | 61 ms / 0.0 s |
| 448b685f | 5 | 0/170 | 84 / 286 / 333 | 98, 101, 91, 52, 59 | 46 | 1.02 | 55 % | 23 % | 21 % | 100 ms / 4.0 s |
| fixed95 | 3 | 0/102 | 60 / 279 / 291 | 60, 60, 61 | 43 | - | - | - | - | 59 ms / - |
| cyclonedds | 5 | 0/165 | 59 / 307 / 407 | 59, 56, 59, 73, 57 | - | - | - | - | - | 41 ms / - |
| fastdds | 5 | 0/165 | 91 / 618 / 621 | 89, 92, 91, 91, 92 | - | - | - | - | - | 51 ms / - |

- **AUTO** vs cyclonedds **TIE**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**
- **fmtu** vs cyclonedds **TIE**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**

### N1, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 39 / 63 / 115 | 32, 40, 40 | 30 | 0.91 | 40 % | 25 % | 36 % | 114 ms / 12.0 s |
| fmtu | 3 | 0/135 | 40 / 62 / 83 | 39, 38, 40 | 19 | 0.89 | 41 % | 16 % | 43 % | 61 ms / 4.0 s |
| 448b685f | 3 | 0/135 | 37 / 67 / 116 | 34, 49, 36 | 40 | 0.60 | 27 % | 14 % | 59 % | 115 ms / 32.0 s |
| fixed95 | 3 | 0/135 | 35 / 58 / 122 | 36, 35, 35 | 37 | - | - | - | - | 40 ms / - |
| cyclonedds | 3 | 0/135 | 38 / 84 / 164 | 32, 38, 43 | - | - | - | - | - | 18 ms / - |
| fastdds | 3 | 0/135 | 42 / 62 / 75 | 41, 35, 43 | - | - | - | - | - | 18 ms / - |

- **AUTO** vs cyclonedds **TIE**, fastdds **TIE**, fixed95 **TIE**, 448b685f **TIE**
- **fmtu** vs cyclonedds **TIE**, fastdds **TIE**, fixed95 **LOSE**, 448b685f **TIE**

### N2, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 16 / 150 / 398 | 16, 20, 16 | 95 | 1.00 | 74 % | 10 % | 16 % | 106 ms / 8.0 s |
| fmtu | 3 | 0/135 | 19 / 153 / 397 | 19, 16, 20 | 98 | 1.00 | 84 % | 8 % | 8 % | 40 ms / 4.0 s |
| 448b685f | 3 | 0/135 | 55 / 144 / 322 | 44, 47, 59 | 47 | 0.16 | 0 % | 16 % | 84 % | 105 ms / never |
| fixed95 | 3 | 0/135 | 15 / 127 / 304 | 15, 15, 15 | 55 | - | - | - | - | 16 ms / - |
| cyclonedds | 3 | 0/135 | 14 / 143 / 244 | 14, 14, 14 | - | - | - | - | - | 13 ms / - |
| fastdds | 3 | 0/135 | 14 / 180 / 250 | 15, 14, 14 | - | - | - | - | - | 14 ms / - |

- **AUTO** vs cyclonedds **LOSE**, fastdds **LOSE**, fixed95 **LOSE**, 448b685f **WIN**
- **fmtu** vs cyclonedds **LOSE**, fastdds **LOSE**, fixed95 **LOSE**, 448b685f **WIN**

### N3, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 29 / 50 / 117 | 27, 31, 29 | 55 | 0.98 | 77 % | 0 % | 23 % | 115 ms / 8.0 s |
| fmtu | 3 | 0/135 | 26 / 41 / 69 | 26, 27, 26 | 3 | 0.98 | 85 % | 0 % | 15 % | 48 ms / 4.0 s |
| 448b685f | 3 | 0/135 | 73 / 115 / 250 | 77, 65, 68 | 50 | 0.19 | 0 % | 0 % | 100 % | 115 ms / never |
| fixed95 | 3 | 0/135 | 24 / 35 / 147 | 24, 24, 26 | 55 | - | - | - | - | 22 ms / - |
| cyclonedds | 3 | 0/135 | 27 / 45 / 170 | 27, 27, 26 | - | - | - | - | - | 21 ms / - |
| fastdds | 3 | 0/135 | 27 / 37 / 83 | 27, 26, 28 | - | - | - | - | - | 22 ms / - |

- **AUTO** vs cyclonedds **LOSE**, fastdds **TIE**, fixed95 **LOSE**, 448b685f **WIN**
- **fmtu** vs cyclonedds **TIE**, fastdds **TIE**, fixed95 **TIE**, 448b685f **WIN**

### N4, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 118 / 165 / 344 | 113, 122, 119 | 177 | 0.87 | 63 % | 7 % | 30 % | 162 ms / 8.0 s |
| fmtu | 3 | 0/135 | 122 / 197 / 1,220 | 130, 123, 118 | 165 | 0.73 | 48 % | 7 % | 44 % | 247 ms / 4.0 s |
| 448b685f | 3 | 0/135 | 147 / 252 / 609 | 156, 159, 135 | 180 | 0.62 | 33 % | 10 % | 57 % | 134 ms / 16.0 s |
| fixed95 | 3 | 0/135 | 109 / 143 / 839 | 108, 110, 109 | 151 | - | - | - | - | 111 ms / - |
| cyclonedds | 3 | 0/135 | 123 / 194 / 548 | 120, 128, 124 | - | - | - | - | - | 50 ms / - |
| fastdds | 3 | 0/135 | 116 / 197 / 259 | 111, 122, 116 | - | - | - | - | - | 56 ms / - |

- **AUTO** vs cyclonedds **TIE**, fastdds **TIE**, fixed95 **LOSE**, 448b685f **WIN**
- **fmtu** vs cyclonedds **TIE**, fastdds **TIE**, fixed95 **LOSE**, 448b685f **WIN**

### P7, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 83 / 161 / 196 | 85, 83, 80 | 51 | 0.85 | 53 % | 10 % | 37 % | 98 ms / 4.0 s |
| fmtu | 3 | 0/135 | 77 / 149 / 192 | 76, 78, 77 | 50 | 0.97 | 70 % | 10 % | 20 % | 76 ms / 0.0 s |
| 448b685f | 3 | 0/135 | 85 / 162 / 211 | 89, 84, 84 | 52 | 1.02 | 50 % | 27 % | 23 % | 99 ms / 8.0 s |
| fixed95 | 3 | 0/135 | 71 / 142 / 190 | 70, 74, 70 | 48 | - | - | - | - | 72 ms / - |
| cyclonedds | 3 | 0/135 | 74 / 161 / 271 | 75, 74, 74 | - | - | - | - | - | 41 ms / - |
| fastdds | 3 | 0/135 | 131 / 252 / 414 | 131, 129, 131 | - | - | - | - | - | 70 ms / - |

- **AUTO** vs cyclonedds **LOSE**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **TIE**
- **fmtu** vs cyclonedds **LOSE**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **WIN**

### S1, 128 KiB

*Note: 448b685f has no S1/S2 128 KiB data: the 448b685f column here is 7c6e4fe3 (v7, 5 runs).*

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/45 | 291 / 300 / 673 | 291, 291, 290 | 30 | 0.97 | 72 % | 20 % | 8 % | 283 ms / 4.1 s |
| fmtu | 3 | 0/45 | 287 / 296 / 309 | 283, 291, 291 | 15 | 0.97 | 100 % | 0 % | 0 % | 299 ms / 0.1 s |
| 448b685f | 5 | 0/75 | 281 / p99 520† / 1,007 | 281, 281, 284, 281, 284 | 42 | 1.02 | 80 % | 13 % | 7 % | - ms / 16.1 s |
| fixed95 | 5 | 0/76 | 292 / p99 308† / 327 | 292, 292, 293, 293, 292 | 15 | - | - | - | - | - ms / - |
| cyclonedds | 4 | 0/60 | 307 / 407 / 460 | 307, 307, 307, 336 | - | - | - | - | - | 307 ms / - |
| fastdds | 4 | 0/60 | 3,574 / 3,784 / 4,317 | 3,612, 3,545, 3,620, 3,570 | - | - | - | - | - | 2,972 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **LOSE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**

### M2, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/45 | 84 / 132 / 833 | 98, 85, 78 | 35 | 0.85 | 66 % | 0 % | 34 % | 132 ms / 16.0 s |
| fmtu | 3 | 0/45 | 98 / 159 / 314 | 99, 104, 85 | 58 | 0.54 | 36 % | 0 % | 64 % | 138 ms / 12.0 s |
| 448b685f | 3 | 0/45 | 92 / p99 172† / 380 | 76, 92, 203 | 42 | 0.52 | 2 % | 0 % | 98 % | - ms / never |
| fixed95 | 5 | 0/75 | 76 / p99 121† / 554 | 72, 80, 82, 76, 71 | 44 | - | - | - | - | - ms / - |
| cyclonedds | 4 | 0/60 | 99 / 171 / 297 | 99, 99, 100, 56 | - | - | - | - | - | 56 ms / - |
| fastdds | 4 | 0/60 | 106 / 107 / 134 | 106, 105, 106, 104 | - | - | - | - | - | 79 ms / - |

- **AUTO** vs cyclonedds **TIE**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**
- **fmtu** vs cyclonedds **TIE**, fastdds **TIE**, fixed95 **LOSE**, 448b685f **TIE**

### P3, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 85 / 288 / 331 | 86, 84, 85 | 47 | 0.97 | 95 % | 0 % | 5 % | 106 ms / 4.0 s |
| fmtu | 3 | 0/135 | 81 / 282 / 322 | 81, 85, 80 | 38 | 1.02 | 97 % | 0 % | 3 % | 61 ms / 0.0 s |
| 448b685f | 3 | 0/135 | 95 / 282 / 306 | 90, 97, 90 | 49 | 1.02 | 76 % | 9 % | 15 % | 99 ms / 4.0 s |
| fixed95 | 3 | 0/135 | 89 / 279 / 286 | 86, 87, 89 | 47 | - | - | - | - | 83 ms / - |
| cyclonedds | 3 | 0/135 | 101 / 278 / 362 | 101, 101, 101 | - | - | - | - | - | 42 ms / - |
| fastdds | 3 | 0/135 | 162 / 618 / 721 | 162, 172, 158 | - | - | - | - | - | 55 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**

### P4, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 69 / 178 / 568 | 73, 65, 69 | 50 | 0.97 | 83 % | 8 % | 9 % | 280 ms / 4.1 s |
| fmtu | 3 | 0/135 | 68 / 173 / 432 | 68, 69, 67 | 41 | 0.97 | 94 % | 2 % | 4 % | 308 ms / 0.1 s |
| 448b685f | 3 | 0/135 | 76 / 201 / 349 | 66, 79, 87 | 58 | 0.92 | 72 % | 9 % | 19 % | 282 ms / 8.2 s |
| fixed95 | 3 | 0/135 | 70 / 161 / 288 | 70, 70, 73 | 51 | - | - | - | - | 280 ms / - |
| cyclonedds | 3 | 0/135 | 82 / 183 / 316 | 76, 87, 78 | - | - | - | - | - | 41 ms / - |
| fastdds | 3 | 0/135 | 131 / 355 / 618 | 134, 133, 120 | - | - | - | - | - | 62 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**

### P5a, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 88 / 119 / 247 | 87, 90, 87 | 49 | 0.97 | 40 % | 35 % | 25 % | 104 ms / 4.0 s |
| fmtu | 3 | 0/135 | 87 / 118 / 302 | 85, 95, 87 | 46 | 0.97 | 41 % | 37 % | 21 % | 65 ms / 0.0 s |
| 448b685f | 3 | 0/135 | 105 / 116 / 149 | 101, 107, 107 | 59 | 1.15 | 31 % | 44 % | 25 % | 100 ms / 4.0 s |
| fixed95 | 3 | 0/135 | 71 / 117 / 192 | 71, 70, 71 | 50 | - | - | - | - | 61 ms / - |
| cyclonedds | 3 | 0/135 | 114 / 153 / 234 | 114, 114, 114 | - | - | - | - | - | 41 ms / - |
| fastdds | 3 | 0/135 | 91 / 252 / 1,192 | 91, 91, 91 | - | - | - | - | - | 63 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **TIE**, fixed95 **LOSE**, 448b685f **WIN**

### P5b, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 87 / 120 / 179 | 86, 87, 87 | 55 | 0.97 | 76 % | 10 % | 15 % | 98 ms / 4.0 s |
| fmtu | 3 | 0/135 | 87 / 119 / 232 | 87, 89, 87 | 43 | 0.97 | 82 % | 5 % | 13 % | 62 ms / 0.0 s |
| 448b685f | 3 | 0/135 | 104 / 120 / 236 | 100, 104, 114 | 53 | 1.03 | 58 % | 24 % | 18 % | 98 ms / 4.0 s |
| fixed95 | 3 | 0/135 | 72 / 115 / 160 | 72, 71, 73 | 50 | - | - | - | - | 63 ms / - |
| cyclonedds | 3 | 0/135 | 113 / 143 / 246 | 112, 113, 113 | - | - | - | - | - | 41 ms / - |
| fastdds | 3 | 0/135 | 92 / 252 / 253 | 92, 92, 92 | - | - | - | - | - | 50 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **WIN**

### P6, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/114 | 44 / 58 / 289 | 44, 44, 43 | 41 | 0.97 | 90 % | 1 % | 9 % | 99 ms / 4.0 s |
| fmtu | 3 | 0/114 | 43 / 55 / 325 | 44, 43, 43 | 40 | 0.97 | 99 % | 0 % | 0 % | 63 ms / 0.0 s |
| 448b685f | 3 | 0/114 | 44 / 78 / 282 | 45, 42, 48 | 46 | 1.03 | 65 % | 13 % | 22 % | 99 ms / 4.0 s |
| fixed95 | 3 | 0/114 | 45 / 53 / 280 | 45, 45, 45 | 46 | - | - | - | - | 46 ms / - |
| cyclonedds | 3 | 0/111 | 55 / 119 / 313 | 55, 55, 55 | - | - | - | - | - | 41 ms / - |
| fastdds | 3 | 0/111 | 91 / 92 / 621 | 91, 91, 91 | - | - | - | - | - | 47 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**

### M1, 128 KiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/45 | 43 / 54 / 109 | 43, 45, 44 | 18 | 0.97 | 91 % | 0 % | 9 % | 99 ms / 4.0 s |
| fmtu | 3 | 0/45 | 43 / 54 / 62 | 45, 43, 43 | 13 | 0.97 | 100 % | 0 % | 0 % | 62 ms / 0.0 s |
| 448b685f | 3 | 0/45 | 46 / p99 109† / 109 | 46, 42, 46 | 17 | 0.99 | 64 % | 21 % | 15 % | - ms / 4.0 s |
| fixed95 | 5 | 0/75 | 44 / p99 55† / 78 | 44, 44, 44, 44, 43 | 18 | - | - | - | - | - ms / - |
| cyclonedds | 4 | 0/60 | 55 / 119 / 156 | 55, 55, 55, 55 | - | - | - | - | - | 41 ms / - |
| fastdds | 4 | 0/60 | 89 / 92 / 92 | 91, 88, 91, 89 | - | - | - | - | - | 50 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**

### S2, 128 KiB

*Note: 448b685f has no S1/S2 128 KiB data: the 448b685f column here is 7c6e4fe3 (v7, 5 runs).*

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/45 | 328 / 381 / 522 | 344, 325, 335 | 105 | 0.97 | 84 % | 16 % | 0 % | 332 ms / 4.2 s |
| fmtu | 3 | 0/45 | 338 / 549 / 862 | 338, 468, 303 | 76 | 0.97 | 69 % | 7 % | 24 % | 364 ms / 0.2 s |
| 448b685f | 5 | 0/75 | 350 / p99 924† / 966 | 595, 431, 328, 350, 345 | 107 | 0.77 | 49 % | 13 % | 38 % | - ms / 8.4 s |
| fixed95 | 5 | 0/75 | 321 / p99 572† / 675 | 361, 317, 321, 327, 311 | 80 | - | - | - | - | - ms / - |
| cyclonedds | 4 | 0/60 | 438 / 681 / 1,060 | 439, 435, 439, 439 | - | - | - | - | - | 381 ms / - |
| fastdds | 4 | 0/60 | 2,319 / 2,708 / 2,933 | 2,342, 2,412, 2,195, 2,311 | - | - | - | - | - | 1,743 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**
- **fmtu** vs cyclonedds **TIE**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**

## 1 MiB


### RS, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/102 | 341 / 2,407 / 7,164 | 339, 336, 347 | 539 | 0.97 | 73 % | 5 % | 22 % | 372 ms / 4.0 s |
| fmtu | 3 | 0/102 | 323 / 2,418 / 10,011 | 323, 323, 323 | 469 | 0.97 | 89 % | 1 % | 9 % | 334 ms / 0.0 s |
| 448b685f | 12 | 5/408 | 388 / 2,732 / 16,033 | 360, 386, 406, 365, 398, 396, 369, 482, 394, 360, 406, 380 | 3,314 | 1.02 | 62 % | 12 % | 26 % | 372 ms / 0.2 s |
| fixed95 | 3 | 0/102 | 450 / 5,264 / 9,404 | 450, 451, 449 | 13,507 | - | - | - | - | 449 ms / - |
| cyclonedds | 5 | 0/165 | 821 / 2,605 / 4,637 | 822, 912, 821, 819, 821 | - | - | - | - | - | 748 ms / - |
| fastdds | 5 | 0/165 | 2,874 / 27,612 / 38,322 | 2,933, 1,954, 2,966, 981, 2,926 | - | - | - | - | - | 1,008 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**

### N1, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 186 / 411 / 470 | 226, 179, 172 | 331 | 0.58 | 28 % | 15 % | 56 % | 311 ms / 0.3 s |
| fmtu | 3 | 0/135 | 177 / 403 / 492 | 176, 197, 160 | 176 | 0.79 | 51 % | 9 % | 41 % | 284 ms / 0.1 s |
| 448b685f | 3 | 0/135 | 243 / 457 / 955 | 215, 257, 261 | 433 | 0.64 | 27 % | 15 % | 59 % | 334 ms / 4.1 s |
| fixed95 | 3 | 0/135 | 149 / 310 / 1,671 | 148, 149, 149 | 453 | - | - | - | - | 254 ms / - |
| cyclonedds | 3 | 0/135 | 232 / 402 / 588 | 237, 229, 230 | - | - | - | - | - | 193 ms / - |
| fastdds | 3 | 0/135 | 391 / 1,216 / 2,042 | 392, 386, 383 | - | - | - | - | - | 155 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **WIN**

### N2, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 66 / 1,313 / 2,802 | 66, 64, 69 | 2,408 | 0.97 | 55 % | 7 % | 38 % | 230 ms / 4.0 s |
| fmtu | 3 | 0/135 | 64 / 1,308 / 1,768 | 66, 63, 63 | 2,216 | 0.99 | 60 % | 15 % | 25 % | 82 ms / 0.0 s |
| 448b685f | 3 | 0/135 | 221 / 1,137 / 2,121 | 284, 215, 180 | 1,773 | 0.43 | 9 % | 24 % | 68 % | 227 ms / 4.1 s |
| fixed95 | 3 | 0/135 | 67 / 1,224 / 2,025 | 67, 67, 67 | 2,033 | - | - | - | - | 68 ms / - |
| cyclonedds | 3 | 0/135 | 160 / 1,081 / 1,665 | 160, 175, 159 | - | - | - | - | - | 158 ms / - |
| fastdds | 3 | 0/135 | 146 / 1,811 / 2,814 | 146, 144, 146 | - | - | - | - | - | 119 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**

### N3, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 117 / 390 / 14,617 | 114, 119, 117 | 185 | 0.61 | 39 % | 0 % | 61 % | 280 ms / 4.0 s |
| fmtu | 3 | 0/135 | 112 / 135 / 462 | 112, 114, 111 | 36 | 0.98 | 99 % | 0 % | 1 % | 127 ms / 0.1 s |
| 448b685f | 3 | 1/135 | 193 / 992 / 18,685 | 203, 220, 175 | 357 | 0.50 | 29 % | 2 % | 68 % | 300 ms / 8.0 s |
| fixed95 | 3 | 0/135 | 114 / 190 / 515 | 113, 115, 113 | 138 | - | - | - | - | 116 ms / - |
| cyclonedds | 3 | 0/135 | 214 / 271 / 342 | 214, 214, 213 | - | - | - | - | - | 184 ms / - |
| fastdds | 3 | 0/135 | 341 / 381 / 408 | 341, 344, 341 | - | - | - | - | - | 231 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**

### N4, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 764 / 1,046 / 1,926 | 836, 842, 674 | 1,624 | 0.86 | 58 % | 6 % | 36 % | 526 ms / 4.1 s |
| fmtu | 3 | 0/135 | 749 / 1,107 / 2,147 | 882, 710, 736 | 1,640 | 0.86 | 54 % | 8 % | 38 % | 517 ms / 0.1 s |
| 448b685f | 3 | 0/135 | 891 / 1,206 / 2,971 | 891, 904, 796 | 2,578 | 0.74 | 42 % | 15 % | 43 % | 534 ms / 0.5 s |
| fixed95 | 3 | 0/135 | 656 / 956 / 1,663 | 640, 685, 656 | 2,783 | - | - | - | - | 579 ms / - |
| cyclonedds | 3 | 0/135 | 848 / 1,297 / 1,651 | 848, 895, 768 | - | - | - | - | - | 529 ms / - |
| fastdds | 3 | 0/135 | 3,731 / 7,491 / 9,545 | 4,395, 3,249, 4,370 | - | - | - | - | - | 1,222 ms / - |

- **AUTO** vs cyclonedds **TIE**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**
- **fmtu** vs cyclonedds **TIE**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **TIE**

### P7, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 579 / 1,267 / 2,351 | 565, 585, 579 | 1,636 | 0.97 | 63 % | 11 % | 26 % | 490 ms / 0.2 s |
| fmtu | 3 | 0/135 | 590 / 1,262 / 1,592 | 629, 578, 580 | 1,469 | 0.97 | 62 % | 7 % | 31 % | 487 ms / 0.0 s |
| 448b685f | 3 | 2/135 | 557 / 1,311 / 12,503 | 561, 547, 568 | 4,465 | 0.97 | 52 % | 16 % | 32 % | 494 ms / 0.2 s |
| fixed95 | 3 | 0/135 | 522 / 1,223 / 1,645 | 529, 520, 520 | 6,135 | - | - | - | - | 517 ms / - |
| cyclonedds | 3 | 0/135 | 819 / 1,122 / 1,707 | 821, 819, 819 | - | - | - | - | - | 749 ms / - |
| fastdds | 3 | 0/135 | 2,220 / 4,192 / 5,817 | 2,267, 2,220, 2,212 | - | - | - | - | - | 1,091 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **LOSE**

### S1, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/45 | 2,401 / 2,453 / 2,828 | 2,407, 2,391, 2,400 | 430 | 0.96 | 92 % | 7 % | 1 % | 2,346 ms / 0.9 s |
| fmtu | 3 | 0/45 | 2,404 / 2,419 / 2,429 | 2,403, 2,404, 2,409 | 114 | 0.95 | 100 % | 0 % | 0 % | 2,420 ms / 0.1 s |
| 448b685f | 3 | 0/45 | 2,258 / p99 2,663† / 2,671 | 2,258, 2,257, 2,268 | 432 | 1.02 | 90 % | 7 % | 2 % | - ms / 1.9 s |
| fixed95 | 5 | 0/75 | 2,374 / p99 2,400† / 2,424 | 2,372, 2,374, 2,385, 2,371, 2,374 | 124 | - | - | - | - | - ms / - |
| cyclonedds | 5 | 0/75 | 2,527 / 2,627 / 2,719 | 2,562, 2,513, 2,513, 2,567, 2,515 | - | - | - | - | - | 2,484 ms / - |
| fastdds | 5 | 34/75 | 30,211 / 32,656 / 34,317 | 26,425, 31,020, 30,738, 30,760, 30,633 | - | - | - | - | - | 14,574 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **LOSE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **LOSE**

### M2, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/45 | 373 / 545 / 733 | 385, 367, 363 | 333 | 0.97 | 51 % | 1 % | 48 % | 486 ms / 4.1 s |
| fmtu | 3 | 0/45 | 381 / 854 / 1,760 | 374, 417, 382 | 339 | 0.49 | 43 % | 6 % | 52 % | 416 ms / 0.1 s |
| 448b685f | 3 | 0/45 | 506 / p99 803† / 1,081 | 506, 464, 624 | 988 | 0.52 | 32 % | 5 % | 63 % | - ms / 12.1 s |
| fixed95 | 5 | 0/76 | 371 / p99 489† / 893 | 376, 367, 358, 373, 371 | 282 | - | - | - | - | - ms / - |
| cyclonedds | 5 | 0/75 | 865 / 1,163 / 1,811 | 867, 863, 866, 863, 870 | - | - | - | - | - | 794 ms / - |
| fastdds | 5 | 0/75 | 1,219 / 1,265 / 1,285 | 1,218, 1,214, 1,218, 1,232, 1,227 | - | - | - | - | - | 1,113 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**

### P3, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 631 / 2,391 / 2,427 | 632, 629, 631 | 348 | 0.97 | 93 % | 0 % | 7 % | 368 ms / 0.2 s |
| fmtu | 3 | 0/135 | 632 / 2,399 / 2,423 | 634, 632, 631 | 445 | 0.97 | 90 % | 2 % | 8 % | 344 ms / 0.1 s |
| 448b685f | 3 | 0/135 | 634 / 2,258 / 2,355 | 640, 628, 638 | 940 | 1.02 | 77 % | 5 % | 18 % | 369 ms / 0.2 s |
| fixed95 | 3 | 0/135 | 633 / 2,778 / 6,073 | 635, 635, 630 | 16,819 | - | - | - | - | 626 ms / - |
| cyclonedds | 3 | 0/135 | 822 / 2,540 / 3,557 | 825, 819, 820 | - | - | - | - | - | 753 ms / - |
| fastdds | 3 | 18/135 | 2,095 / 22,439 / 30,768 | 2,087, 2,305, 2,077 | - | - | - | - | - | 990 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**

### P4, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 494 / 1,366 / 2,257 | 494, 493, 495 | 363 | 0.97 | 96 % | 4 % | 0 % | 2,244 ms / 0.3 s |
| fmtu | 3 | 0/135 | 495 / 1,366 / 2,414 | 491, 494, 547 | 529 | 0.97 | 87 % | 2 % | 11 % | 2,401 ms / 0.1 s |
| 448b685f | 3 | 2/135 | 521 / 1,440 / 21,769 | 523, 482, 521 | 1,280 | 1.00 | 72 % | 7 % | 21 % | 2,244 ms / 0.4 s |
| fixed95 | 3 | 0/135 | 513 / 1,441 / 5,995 | 515, 516, 512 | 9,447 | - | - | - | - | 5,891 ms / - |
| cyclonedds | 3 | 0/135 | 820 / 1,516 / 2,673 | 819, 858, 820 | - | - | - | - | - | 753 ms / - |
| fastdds | 3 | 0/135 | 3,921 / 14,838 / 18,458 | 3,921, 3,932, 3,917 | - | - | - | - | - | 965 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**

### P5a, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 904 / 1,083 / 1,868 | 902, 884, 937 | 4,411 | 0.97 | 72 % | 11 % | 18 % | 386 ms / 0.2 s |
| fmtu | 3 | 0/135 | 932 / 992 / 1,374 | 889, 866, 938 | 3,869 | 0.97 | 72 % | 7 % | 22 % | 337 ms / 0.0 s |
| 448b685f | 3 | 0/135 | 890 / 1,227 / 1,603 | 893, 890, 884 | 4,446 | 0.77 | 49 % | 8 % | 43 % | 382 ms / 0.3 s |
| fixed95 | 3 | 0/135 | 833 / 970 / 1,121 | 833, 830, 834 | 11,518 | - | - | - | - | 476 ms / - |
| cyclonedds | 3 | 0/135 | 873 / 1,030 / 1,222 | 829, 918, 918 | - | - | - | - | - | 749 ms / - |
| fastdds | 3 | 3/135 | 1,304 / 4,369 / 8,088 | 1,305, 1,309, 1,297 | - | - | - | - | - | 979 ms / - |

- **AUTO** vs cyclonedds **TIE**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **TIE**
- **fmtu** vs cyclonedds **TIE**, fastdds **WIN**, fixed95 **LOSE**, 448b685f **TIE**

### P5b, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/135 | 880 / 946 / 1,225 | 873, 846, 935 | 1,608 | 0.97 | 74 % | 5 % | 20 % | 371 ms / 0.2 s |
| fmtu | 3 | 0/135 | 888 / 953 / 1,164 | 846, 912, 888 | 1,679 | 0.97 | 89 % | 5 % | 6 % | 336 ms / 0.0 s |
| 448b685f | 3 | 0/135 | 884 / 1,005 / 1,638 | 882, 886, 884 | 1,916 | 1.02 | 67 % | 6 % | 27 % | 373 ms / 0.2 s |
| fixed95 | 3 | 0/135 | 830 / 966 / 1,746 | 830, 880, 764 | 11,137 | - | - | - | - | 478 ms / - |
| cyclonedds | 3 | 0/135 | 918 / 1,032 / 1,199 | 918, 917, 919 | - | - | - | - | - | 748 ms / - |
| fastdds | 3 | 3/135 | 3,946 / 8,358 / 9,376 | 3,458, 2,788, 3,958 | - | - | - | - | - | 1,038 ms / - |

- **AUTO** vs cyclonedds **TIE**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **TIE**

### P6, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/114 | 316 / 378 / 6,412 | 317, 316, 317 | 781 | 0.97 | 74 % | 6 % | 21 % | 370 ms / 0.2 s |
| fmtu | 3 | 0/114 | 317 / 347 / 6,081 | 319, 317, 317 | 1,105 | 0.97 | 71 % | 9 % | 20 % | 335 ms / 0.0 s |
| 448b685f | 3 | 0/114 | 328 / 473 / 3,686 | 326, 322, 331 | 2,597 | 0.96 | 57 % | 15 % | 28 % | 374 ms / 0.2 s |
| fixed95 | 3 | 0/114 | 330 / 340 / 5,339 | 331, 331, 330 | 2,236 | - | - | - | - | 330 ms / - |
| cyclonedds | 3 | 0/111 | 818 / 917 / 2,385 | 818, 818, 817 | - | - | - | - | - | 748 ms / - |
| fastdds | 3 | 0/111 | 1,088 / 1,117 / 6,074 | 1,088, 1,102, 1,081 | - | - | - | - | - | 1,039 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **WIN**

### M1, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/45 | 320 / 330 / 380 | 320, 322, 318 | 161 | 0.97 | 76 % | 1 % | 23 % | 379 ms / 0.2 s |
| fmtu | 3 | 0/45 | 316 / 343 / 536 | 318, 316, 316 | 253 | 0.97 | 83 % | 1 % | 16 % | 335 ms / 0.0 s |
| 448b685f | 3 | 0/45 | 348 / p99 559† / 840 | 348, 361, 316 | 1,016 | 0.78 | 47 % | 12 % | 41 % | - ms / 0.2 s |
| fixed95 | 5 | 0/75 | 323 / p99 333† / 357 | 323, 326, 323, 323, 323 | 124 | - | - | - | - | - ms / - |
| cyclonedds | 5 | 0/75 | 818 / 851 / 1,013 | 818, 818, 753, 818, 818 | - | - | - | - | - | 748 ms / - |
| fastdds | 5 | 0/75 | 1,069 / 1,092 / 1,103 | 1,085, 1,080, 975, 976, 1,084 | - | - | - | - | - | 1,057 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **WIN**, 448b685f **TIE**

### S2, 1 MiB

| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle |
|---|---|---|---|---|---|---|---|---|---|---|
| AUTO | 3 | 0/45 | 2,504 / 3,597 / 6,050 | 2,492, 2,602, 2,481 | 1,289 | 0.97 | 71 % | 12 % | 17 % | 3,132 ms / 1.8 s |
| fmtu | 3 | 0/45 | 2,504 / 3,208 / 3,680 | 2,489, 2,455, 2,541 | 781 | 0.97 | 87 % | 4 % | 9 % | 2,521 ms / 0.1 s |
| 448b685f | 3 | 0/45 | 2,641 / p99 4,490† / 5,051 | 2,745, 2,633, 2,641 | 2,160 | 1.02 | 52 % | 24 % | 25 % | - ms / 1.6 s |
| fixed95 | 5 | 0/75 | 2,499 / p99 2,731† / 3,381 | 2,510, 2,484, 2,499, 2,466, 2,523 | 567 | - | - | - | - | - ms / - |
| cyclonedds | 5 | 0/75 | 3,785 / 4,376 / 4,973 | 4,009, 3,783, 3,820, 3,698, 3,785 | - | - | - | - | - | 3,508 ms / - |
| fastdds | 5 | 34/75 | 28,977 / 32,358 / 34,256 | 29,805, 28,001, 26,751, 30,035, 30,647 | - | - | - | - | - | 13,326 ms / - |

- **AUTO** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**
- **fmtu** vs cyclonedds **WIN**, fastdds **WIN**, fixed95 **TIE**, 448b685f **WIN**

† old build without a per-sample trace: median of the per-run p50, median of the per-run p99 (no p90), max of the per-run max.

## Totals (WIN / TIE / LOSE over the 15 workloads, strict per-run p50)

| payload | arm | vs CycloneDDS | vs Fast DDS | vs fixed 95 % | vs ADAPTIVE 448b685f |
|---|---|---|---|---|---|
| 128 KiB | AUTO | 8/4/3 | 11/3/1 | 4/5/6 | 6/8/1 |
| 128 KiB | fmtu | 7/6/2 | 9/5/1 | 5/3/7 | 7/8/0 |
| 1 MiB | AUTO | 12/3/0 | 15/0/0 | 4/7/4 | 6/8/1 |
| 1 MiB | fmtu | 13/2/0 | 15/0/0 | 4/6/5 | 7/6/2 |
