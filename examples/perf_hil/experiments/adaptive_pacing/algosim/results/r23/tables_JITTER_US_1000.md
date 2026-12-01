### Summary over the 30 cells: median paired change of the per-run p50 against lib (ms; - is faster)

| arm | cells faster in every seed | cells slower in any seed | worst cell | best cell | wire/delivered (worst cell) | undelivered |
|---|---|---|---|---|---|---|
| lib+b | 13 | 16 | P3 1M +6.5 | S2 1M -53.5 | S2 1M 1.101 | 0 |
| lib+r | 8 | 7 | P7 1M +10.6 | P5a 1M -163.9 | S2 1M 1.095 | 0 |
| lib+bfsr | 20 | 10 | N2 1M +6.4 | P5a 1M -249.1 | S2 1M 1.123 | 0 |
| lib+btfsr | 20 | 10 | P6 128K +0.3 | P5a 1M -242.4 | S2 1M 1.108 | 0 |

#### RS 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 66.1 (63.3..73.1) | +0.0 | 0/0 | 1.011 | 1.11 | 0 |
| lib+b | 59.0 (58.1..66.5) | -5.8 | 5/1 | 1.011 | 1.06 | 0 |
| lib+r | 66.1 (63.3..73.1) | +0.0 | 0/0 | 1.011 | 1.11 | 0 |
| lib+bfsr | 52.5 (52.1..62.1) | -13.8 | 6/0 | 1.010 | 0.99 | 0 |
| lib+btfsr | 54.7 (52.1..63.0) | -10.8 | 6/0 | 1.031 | 3.05 | 0 |

#### RS 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 354.4 (338.6..363.5) | +0.0 | 0/0 | 1.017 | 1.72 | 0 |
| lib+b | 338.2 (328.3..347.8) | -15.0 | 6/0 | 1.024 | 2.37 | 0 |
| lib+r | 338.1 (326.5..346.1) | -14.4 | 6/0 | 1.018 | 1.82 | 0 |
| lib+bfsr | 319.9 (314.1..331.2) | -28.1 | 6/0 | 1.030 | 2.94 | 0 |
| lib+btfsr | 323.7 (319.9..354.1) | -27.9 | 5/1 | 1.035 | 3.34 | 0 |

#### N1 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 48.0 (36.9..51.7) | +0.0 | 0/0 | 1.006 | 0.55 | 0 |
| lib+b | 47.4 (30.8..50.6) | -1.7 | 5/0 | 1.006 | 0.62 | 0 |
| lib+r | 48.0 (36.9..51.7) | +0.0 | 0/0 | 1.006 | 0.55 | 0 |
| lib+bfsr | 36.7 (29.4..46.6) | -5.4 | 5/1 | 1.006 | 0.55 | 0 |
| lib+btfsr | 35.1 (29.4..45.2) | -8.0 | 6/0 | 1.027 | 2.63 | 0 |

#### N1 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 181.6 (180.1..188.6) | +0.0 | 0/0 | 1.005 | 0.53 | 0 |
| lib+b | 174.6 (164.9..179.9) | -5.9 | 6/0 | 1.005 | 0.54 | 0 |
| lib+r | 175.2 (172.0..185.0) | -8.0 | 5/1 | 1.005 | 0.51 | 0 |
| lib+bfsr | 164.2 (156.4..170.6) | -17.0 | 6/0 | 1.006 | 0.55 | 0 |
| lib+btfsr | 167.8 (152.9..182.1) | -18.6 | 6/0 | 1.008 | 0.82 | 0 |

#### N2 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 22.5 (18.8..39.2) | +0.0 | 0/0 | 1.001 | 0.14 | 0 |
| lib+b | 13.4 (13.4..13.4) | -9.1 | 6/0 | 1.001 | 0.12 | 0 |
| lib+r | 22.5 (18.8..39.2) | +0.0 | 0/0 | 1.001 | 0.14 | 0 |
| lib+bfsr | 13.4 (13.4..13.4) | -9.1 | 6/0 | 1.001 | 0.10 | 0 |
| lib+btfsr | 13.4 (13.4..13.4) | -9.1 | 6/0 | 1.018 | 1.79 | 0 |

#### N2 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 90.5 (71.9..120.7) | +0.0 | 0/0 | 1.030 | 2.94 | 0 |
| lib+b | 84.5 (80.2..125.8) | +4.7 | 2/4 | 1.037 | 3.56 | 0 |
| lib+r | 88.1 (78.0..116.7) | -2.1 | 4/2 | 1.044 | 4.18 | 0 |
| lib+bfsr | 96.0 (69.7..127.3) | +6.4 | 2/4 | 1.044 | 4.21 | 0 |
| lib+btfsr | 78.9 (70.1..275.7) | -1.1 | 3/3 | 1.043 | 4.13 | 0 |

#### N3 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 27.5 (26.5..29.8) | +0.0 | 0/0 | 1.001 | 0.11 | 0 |
| lib+b | 25.8 (25.8..25.8) | -1.7 | 6/0 | 1.001 | 0.14 | 0 |
| lib+r | 27.5 (26.5..29.8) | +0.0 | 0/0 | 1.001 | 0.11 | 0 |
| lib+bfsr | 25.8 (25.8..26.8) | -1.2 | 6/0 | 1.001 | 0.14 | 0 |
| lib+btfsr | 25.8 (24.8..26.8) | -1.7 | 6/0 | 1.024 | 2.31 | 0 |

#### N3 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 117.3 (116.0..127.4) | +0.0 | 0/0 | 1.001 | 0.10 | 0 |
| lib+b | 109.7 (107.8..142.1) | -8.8 | 5/1 | 1.001 | 0.09 | 0 |
| lib+r | 113.2 (111.8..121.7) | -4.8 | 6/0 | 1.001 | 0.10 | 0 |
| lib+bfsr | 110.9 (107.8..112.1) | -6.8 | 6/0 | 1.001 | 0.12 | 0 |
| lib+btfsr | 108.3 (107.8..111.2) | -8.7 | 6/0 | 1.004 | 0.38 | 0 |

#### N4 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 123.5 (118.5..129.0) | +0.0 | 0/0 | 1.045 | 4.35 | 0 |
| lib+b | 117.7 (110.8..123.4) | -4.7 | 5/1 | 1.044 | 4.19 | 0 |
| lib+r | 123.5 (118.5..129.0) | +0.0 | 0/0 | 1.045 | 4.35 | 0 |
| lib+bfsr | 115.7 (99.0..122.2) | -9.5 | 5/1 | 1.045 | 4.29 | 0 |
| lib+btfsr | 116.0 (107.4..117.9) | -9.5 | 6/0 | 1.066 | 6.21 | 0 |

#### N4 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 667.0 (647.0..701.3) | +0.0 | 0/0 | 1.049 | 4.65 | 0 |
| lib+b | 616.2 (603.2..658.8) | -42.4 | 6/0 | 1.049 | 4.68 | 0 |
| lib+r | 620.9 (598.2..666.1) | -37.7 | 6/0 | 1.045 | 4.27 | 0 |
| lib+bfsr | 594.7 (552.1..638.3) | -61.9 | 6/0 | 1.049 | 4.68 | 0 |
| lib+btfsr | 574.7 (547.1..641.0) | -97.4 | 6/0 | 1.055 | 5.18 | 0 |

#### P3 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 83.7 (82.1..88.7) | +0.0 | 0/0 | 1.010 | 1.02 | 0 |
| lib+b | 86.2 (82.4..94.5) | +0.9 | 2/4 | 1.011 | 1.10 | 0 |
| lib+r | 83.7 (82.1..88.7) | +0.0 | 0/0 | 1.010 | 1.02 | 0 |
| lib+bfsr | 84.1 (82.4..88.1) | -0.4 | 4/2 | 1.011 | 1.11 | 0 |
| lib+btfsr | 83.2 (80.8..92.1) | -2.0 | 4/2 | 1.032 | 3.08 | 0 |

#### P3 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 616.8 (602.2..644.4) | +0.0 | 0/0 | 1.011 | 1.12 | 0 |
| lib+b | 623.5 (610.4..639.2) | +6.5 | 2/4 | 1.016 | 1.54 | 0 |
| lib+r | 608.5 (599.3..658.1) | -1.7 | 3/3 | 1.010 | 1.00 | 0 |
| lib+bfsr | 599.4 (598.1..640.1) | -15.8 | 5/1 | 1.018 | 1.75 | 0 |
| lib+btfsr | 610.1 (598.7..636.1) | -6.1 | 4/2 | 1.022 | 2.10 | 0 |

#### P4 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 73.8 (66.7..74.8) | +0.0 | 0/0 | 1.011 | 1.06 | 0 |
| lib+b | 74.3 (66.8..83.3) | +0.2 | 2/4 | 1.010 | 1.00 | 0 |
| lib+r | 73.8 (66.7..74.8) | +0.0 | 0/0 | 1.011 | 1.06 | 0 |
| lib+bfsr | 69.4 (68.1..74.1) | -0.9 | 5/1 | 1.010 | 0.97 | 0 |
| lib+btfsr | 69.1 (68.1..73.5) | -2.8 | 5/1 | 1.032 | 3.08 | 0 |

#### P4 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 508.6 (493.0..518.3) | +0.0 | 0/0 | 1.010 | 1.00 | 0 |
| lib+b | 499.4 (473.0..515.9) | -4.2 | 3/3 | 1.018 | 1.73 | 0 |
| lib+r | 496.0 (490.2..504.3) | -10.9 | 5/1 | 1.011 | 1.05 | 0 |
| lib+bfsr | 483.5 (473.5..499.2) | -21.4 | 5/1 | 1.017 | 1.69 | 0 |
| lib+btfsr | 488.9 (473.2..499.1) | -19.7 | 5/1 | 1.025 | 2.45 | 0 |

#### P5a 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 84.9 (83.6..96.0) | +0.0 | 0/0 | 1.011 | 1.11 | 0 |
| lib+b | 61.9 (58.1..64.8) | -25.0 | 6/0 | 1.010 | 1.01 | 0 |
| lib+r | 84.9 (83.6..96.0) | +0.0 | 0/0 | 1.011 | 1.11 | 0 |
| lib+bfsr | 59.7 (57.8..65.2) | -25.5 | 6/0 | 1.011 | 1.10 | 0 |
| lib+btfsr | 58.9 (54.1..62.8) | -27.4 | 6/0 | 1.032 | 3.12 | 0 |

#### P5a 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 627.0 (602.9..662.3) | +0.0 | 0/0 | 1.013 | 1.25 | 0 |
| lib+b | 578.8 (546.9..600.4) | -41.2 | 6/0 | 1.019 | 1.85 | 0 |
| lib+r | 455.1 (449.0..474.3) | -163.9 | 6/0 | 1.011 | 1.11 | 0 |
| lib+bfsr | 383.8 (364.6..400.9) | -249.1 | 6/0 | 1.029 | 2.83 | 0 |
| lib+btfsr | 382.0 (366.1..417.2) | -242.4 | 6/0 | 1.032 | 3.08 | 0 |

#### P5b 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 82.9 (78.5..93.2) | +0.0 | 0/0 | 1.011 | 1.07 | 0 |
| lib+b | 70.1 (59.0..74.5) | -17.9 | 6/0 | 1.010 | 1.00 | 0 |
| lib+r | 82.9 (78.5..93.2) | +0.0 | 0/0 | 1.011 | 1.07 | 0 |
| lib+bfsr | 61.7 (59.6..74.1) | -21.2 | 6/0 | 1.010 | 0.97 | 0 |
| lib+btfsr | 64.1 (56.6..80.5) | -21.6 | 5/1 | 1.033 | 3.21 | 0 |

#### P5b 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 610.2 (549.5..632.7) | +0.0 | 0/0 | 1.012 | 1.21 | 0 |
| lib+b | 569.3 (548.9..578.1) | -44.0 | 5/1 | 1.017 | 1.65 | 0 |
| lib+r | 443.9 (436.2..472.2) | -158.2 | 6/0 | 1.010 | 1.02 | 0 |
| lib+bfsr | 372.2 (361.2..415.1) | -224.8 | 6/0 | 1.019 | 1.83 | 0 |
| lib+btfsr | 382.5 (366.4..403.1) | -225.9 | 6/0 | 1.023 | 2.28 | 0 |

#### P6 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 51.8 (46.4..58.5) | +0.0 | 0/0 | 1.010 | 1.01 | 0 |
| lib+b | 54.7 (41.1..58.1) | -0.7 | 4/2 | 1.010 | 0.98 | 0 |
| lib+r | 51.8 (46.4..58.5) | +0.0 | 0/0 | 1.010 | 1.01 | 0 |
| lib+bfsr | 48.3 (41.1..52.1) | -6.6 | 5/1 | 1.011 | 1.08 | 0 |
| lib+btfsr | 52.1 (46.0..52.1) | +0.3 | 3/3 | 1.033 | 3.23 | 0 |

#### P6 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 324.0 (318.0..333.7) | +0.0 | 0/0 | 1.016 | 1.57 | 0 |
| lib+b | 317.3 (311.8..320.6) | -7.0 | 6/0 | 1.026 | 2.48 | 0 |
| lib+r | 323.4 (318.4..324.3) | -0.7 | 3/3 | 1.015 | 1.46 | 0 |
| lib+bfsr | 311.8 (307.7..316.7) | -12.8 | 6/0 | 1.028 | 2.76 | 0 |
| lib+btfsr | 311.4 (308.4..314.1) | -13.7 | 6/0 | 1.032 | 3.08 | 0 |

#### P7 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 79.5 (77.8..82.6) | +0.0 | 0/0 | 1.011 | 1.05 | 0 |
| lib+b | 73.2 (68.4..80.1) | -6.3 | 5/1 | 1.011 | 1.06 | 0 |
| lib+r | 79.5 (77.8..82.6) | +0.0 | 0/0 | 1.011 | 1.05 | 0 |
| lib+bfsr | 70.1 (68.9..72.7) | -9.3 | 6/0 | 1.010 | 1.02 | 0 |
| lib+btfsr | 71.0 (69.4..77.2) | -7.9 | 6/0 | 1.034 | 3.32 | 0 |

#### P7 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 536.5 (529.5..567.6) | +0.0 | 0/0 | 1.011 | 1.06 | 0 |
| lib+b | 534.1 (527.8..546.1) | -4.7 | 4/2 | 1.019 | 1.89 | 0 |
| lib+r | 552.9 (539.4..559.6) | +10.6 | 1/5 | 1.011 | 1.08 | 0 |
| lib+bfsr | 528.2 (500.2..535.6) | -4.6 | 6/0 | 1.023 | 2.21 | 0 |
| lib+btfsr | 503.6 (484.6..538.1) | -31.1 | 6/0 | 1.027 | 2.63 | 0 |

#### M1 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 51.5 (44.8..58.8) | +0.0 | 0/0 | 1.011 | 1.04 | 0 |
| lib+b | 48.0 (41.1..58.1) | -5.0 | 5/1 | 1.012 | 1.16 | 0 |
| lib+r | 51.5 (44.8..58.8) | +0.0 | 0/0 | 1.011 | 1.04 | 0 |
| lib+bfsr | 44.6 (41.1..50.1) | -5.8 | 5/1 | 1.010 | 0.96 | 0 |
| lib+btfsr | 46.4 (41.9..52.1) | -7.1 | 4/2 | 1.033 | 3.16 | 0 |

#### M1 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 320.3 (314.5..322.7) | +0.0 | 0/0 | 1.011 | 1.07 | 0 |
| lib+b | 317.5 (313.3..322.0) | -3.2 | 5/1 | 1.017 | 1.63 | 0 |
| lib+r | 319.8 (316.7..323.5) | -0.1 | 3/3 | 1.010 | 1.02 | 0 |
| lib+bfsr | 309.1 (304.8..314.1) | -8.6 | 6/0 | 1.012 | 1.23 | 0 |
| lib+btfsr | 309.4 (308.0..314.1) | -9.2 | 6/0 | 1.021 | 2.04 | 0 |

#### M2 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 97.8 (88.8..110.1) | +0.0 | 0/0 | 1.026 | 2.58 | 0 |
| lib+b | 95.5 (56.1..112.1) | -3.5 | 3/3 | 1.029 | 2.80 | 0 |
| lib+r | 97.8 (88.8..110.1) | +0.0 | 0/0 | 1.026 | 2.58 | 0 |
| lib+bfsr | 93.2 (87.2..104.6) | -6.8 | 4/2 | 1.026 | 2.56 | 0 |
| lib+btfsr | 88.2 (76.4..106.1) | -1.8 | 4/2 | 1.048 | 4.57 | 0 |

#### M2 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 397.0 (392.1..416.1) | +0.0 | 0/0 | 1.034 | 3.28 | 0 |
| lib+b | 377.6 (361.6..386.3) | -25.3 | 6/0 | 1.035 | 3.35 | 0 |
| lib+r | 385.2 (378.2..392.9) | -15.0 | 6/0 | 1.032 | 3.07 | 0 |
| lib+bfsr | 372.9 (372.1..379.3) | -24.1 | 6/0 | 1.042 | 3.98 | 0 |
| lib+btfsr | 368.5 (356.9..381.8) | -28.5 | 6/0 | 1.037 | 3.59 | 0 |

#### S1 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 285.0 (284.5..289.4) | +0.0 | 0/0 | 1.009 | 0.89 | 0 |
| lib+b | 277.5 (277.3..278.5) | -7.5 | 6/0 | 1.034 | 3.26 | 0 |
| lib+r | 285.0 (284.5..289.4) | +0.0 | 0/0 | 1.009 | 0.89 | 0 |
| lib+bfsr | 277.5 (277.1..277.8) | -7.5 | 6/0 | 1.031 | 2.99 | 0 |
| lib+btfsr | 278.0 (277.4..278.9) | -7.4 | 6/0 | 1.055 | 5.22 | 0 |

#### S1 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 2318.8 (2308.0..2337.9) | +0.0 | 0/0 | 1.014 | 1.40 | 0 |
| lib+b | 2272.8 (2251.9..2291.2) | -43.4 | 6/0 | 1.016 | 1.57 | 0 |
| lib+r | 2309.9 (2296.4..2315.4) | -11.8 | 6/0 | 1.011 | 1.07 | 0 |
| lib+bfsr | 2247.1 (2242.0..2252.5) | -69.3 | 6/0 | 1.021 | 2.07 | 0 |
| lib+btfsr | 2250.3 (2245.4..2258.1) | -68.5 | 6/0 | 1.018 | 1.73 | 0 |

#### S2 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 322.6 (314.1..347.8) | +0.0 | 0/0 | 1.059 | 5.54 | 0 |
| lib+b | 308.1 (291.7..323.3) | -21.0 | 5/1 | 1.077 | 7.13 | 0 |
| lib+r | 322.6 (314.1..347.8) | +0.0 | 0/0 | 1.059 | 5.54 | 0 |
| lib+bfsr | 296.9 (291.7..314.1) | -19.5 | 6/0 | 1.070 | 6.57 | 0 |
| lib+btfsr | 298.2 (297.9..301.1) | -23.1 | 6/0 | 1.095 | 8.70 | 0 |

#### S2 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 2446.6 (2434.7..2496.5) | +0.0 | 0/0 | 1.075 | 7.02 | 0 |
| lib+b | 2393.2 (2367.9..2459.5) | -53.5 | 6/0 | 1.101 | 9.14 | 0 |
| lib+r | 2419.2 (2401.2..2435.6) | -30.5 | 6/0 | 1.095 | 8.68 | 0 |
| lib+bfsr | 2309.8 (2296.3..2337.9) | -136.4 | 6/0 | 1.123 | 10.95 | 0 |
| lib+btfsr | 2335.1 (2298.1..2454.1) | -120.6 | 6/0 | 1.108 | 9.72 | 0 |

