### Summary over the 30 cells: median paired change of the per-run p50 against lib (ms; - is faster)

| arm | cells faster in every seed | cells slower in any seed | worst cell | best cell | wire/delivered (worst cell) | undelivered |
|---|---|---|---|---|---|---|
| lib+b | 18 | 7 | M2 128K +8.0 | P3 1M -74.0 | S2 1M 1.082 | 0 |
| lib+r | 12 | 2 | RS 128K +0.0 | P5a 1M -204.0 | S2 1M 1.076 | 0 |
| lib+bfsr | 21 | 7 | N3 128K -5.0 | P5a 1M -266.0 | S2 1M 1.111 | 0 |
| lib+btfsr | 23 | 5 | P4 128K +2.0 | P5a 1M -278.0 | S2 1M 1.112 | 0 |

#### RS 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 73.0 (61.0..77.0) | +0.0 | 0/0 | 1.011 | 1.09 | 0 |
| lib+b | 73.0 (61.0..101.0) | +6.0 | 3/3 | 1.012 | 1.20 | 0 |
| lib+r | 73.0 (61.0..77.0) | +0.0 | 0/0 | 1.011 | 1.09 | 0 |
| lib+bfsr | 57.0 (53.0..77.0) | -12.0 | 4/1 | 1.010 | 1.02 | 0 |
| lib+btfsr | 59.0 (57.0..73.0) | -10.0 | 4/1 | 1.034 | 3.30 | 0 |

#### RS 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 447.0 (433.0..453.0) | +0.0 | 0/0 | 1.022 | 2.17 | 0 |
| lib+b | 415.0 (389.0..429.0) | -32.0 | 6/0 | 1.029 | 2.84 | 0 |
| lib+r | 375.0 (365.0..393.0) | -70.0 | 6/0 | 1.024 | 2.34 | 0 |
| lib+bfsr | 339.0 (333.0..345.0) | -106.0 | 6/0 | 1.035 | 3.42 | 0 |
| lib+btfsr | 341.0 (333.0..361.0) | -100.0 | 6/0 | 1.038 | 3.67 | 0 |

#### N1 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 54.0 (42.0..58.0) | +0.0 | 0/0 | 1.005 | 0.54 | 0 |
| lib+b | 44.0 (34.0..54.0) | -6.0 | 5/0 | 1.005 | 0.47 | 0 |
| lib+r | 54.0 (42.0..58.0) | +0.0 | 0/0 | 1.005 | 0.54 | 0 |
| lib+bfsr | 46.0 (34.0..58.0) | -6.0 | 4/0 | 1.005 | 0.51 | 0 |
| lib+btfsr | 44.0 (34.0..54.0) | -8.0 | 5/0 | 1.027 | 2.62 | 0 |

#### N1 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 222.0 (214.0..238.0) | +0.0 | 0/0 | 1.005 | 0.54 | 0 |
| lib+b | 196.0 (186.0..206.0) | -28.0 | 6/0 | 1.005 | 0.53 | 0 |
| lib+r | 198.0 (190.0..206.0) | -24.0 | 6/0 | 1.006 | 0.56 | 0 |
| lib+bfsr | 196.0 (174.0..234.0) | -30.0 | 4/1 | 1.006 | 0.55 | 0 |
| lib+btfsr | 182.0 (178.0..234.0) | -36.0 | 5/1 | 1.009 | 0.84 | 0 |

#### N2 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 32.0 (32.0..32.0) | +0.0 | 0/0 | 1.001 | 0.10 | 0 |
| lib+b | 16.0 (16.0..16.0) | -16.0 | 6/0 | 1.001 | 0.11 | 0 |
| lib+r | 32.0 (32.0..32.0) | +0.0 | 0/0 | 1.001 | 0.10 | 0 |
| lib+bfsr | 16.0 (16.0..16.0) | -16.0 | 6/0 | 1.001 | 0.10 | 0 |
| lib+btfsr | 16.0 (16.0..16.0) | -16.0 | 6/0 | 1.021 | 2.05 | 0 |

#### N2 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 138.0 (112.0..140.0) | +0.0 | 0/0 | 1.015 | 1.47 | 0 |
| lib+b | 112.0 (96.0..128.0) | -16.0 | 6/0 | 1.018 | 1.77 | 0 |
| lib+r | 124.0 (104.0..140.0) | -8.0 | 5/0 | 1.016 | 1.54 | 0 |
| lib+bfsr | 90.0 (80.0..100.0) | -46.0 | 6/0 | 1.021 | 2.05 | 0 |
| lib+btfsr | 94.0 (92.0..100.0) | -42.0 | 6/0 | 1.027 | 2.60 | 0 |

#### N3 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 36.0 (35.0..36.0) | +0.0 | 0/0 | 1.001 | 0.10 | 0 |
| lib+b | 31.0 (28.0..31.0) | -5.0 | 6/0 | 1.001 | 0.10 | 0 |
| lib+r | 36.0 (35.0..36.0) | +0.0 | 0/0 | 1.001 | 0.10 | 0 |
| lib+bfsr | 31.0 (28.0..31.0) | -5.0 | 6/0 | 1.001 | 0.10 | 0 |
| lib+btfsr | 29.5 (28.0..31.0) | -6.0 | 6/0 | 1.024 | 2.30 | 0 |

#### N3 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 175.0 (172.0..179.0) | +0.0 | 0/0 | 1.001 | 0.11 | 0 |
| lib+b | 149.0 (147.0..151.0) | -28.0 | 6/0 | 1.001 | 0.11 | 0 |
| lib+r | 129.5 (128.0..140.0) | -45.5 | 6/0 | 1.001 | 0.10 | 0 |
| lib+bfsr | 119.5 (119.0..127.0) | -55.5 | 6/0 | 1.001 | 0.11 | 0 |
| lib+btfsr | 123.0 (119.0..123.0) | -54.0 | 6/0 | 1.004 | 0.39 | 0 |

#### N4 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 133.0 (127.0..139.0) | +0.0 | 0/0 | 1.046 | 4.36 | 0 |
| lib+b | 123.0 (115.0..135.0) | -12.0 | 5/0 | 1.043 | 4.14 | 0 |
| lib+r | 133.0 (127.0..139.0) | +0.0 | 0/0 | 1.046 | 4.36 | 0 |
| lib+bfsr | 125.0 (107.0..139.0) | -10.0 | 4/0 | 1.041 | 3.90 | 0 |
| lib+btfsr | 121.0 (111.0..127.0) | -14.0 | 6/0 | 1.073 | 6.77 | 0 |

#### N4 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 733.0 (699.0..763.0) | +0.0 | 0/0 | 1.048 | 4.58 | 0 |
| lib+b | 677.0 (647.0..707.0) | -42.0 | 6/0 | 1.047 | 4.53 | 0 |
| lib+r | 671.0 (663.0..687.0) | -50.0 | 6/0 | 1.045 | 4.31 | 0 |
| lib+bfsr | 617.0 (583.0..655.0) | -114.0 | 6/0 | 1.050 | 4.78 | 0 |
| lib+btfsr | 617.0 (579.0..627.0) | -110.0 | 6/0 | 1.050 | 4.78 | 0 |

#### P3 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 99.0 (93.0..105.0) | +0.0 | 0/0 | 1.010 | 1.02 | 0 |
| lib+b | 89.0 (85.0..97.0) | -10.0 | 5/0 | 1.010 | 0.99 | 0 |
| lib+r | 99.0 (93.0..105.0) | +0.0 | 0/0 | 1.010 | 1.02 | 0 |
| lib+bfsr | 85.0 (85.0..89.0) | -12.0 | 6/0 | 1.010 | 1.02 | 0 |
| lib+btfsr | 85.0 (85.0..93.0) | -12.0 | 6/0 | 1.033 | 3.17 | 0 |

#### P3 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 795.0 (613.0..805.0) | +0.0 | 0/0 | 1.015 | 1.52 | 0 |
| lib+b | 719.0 (621.0..725.0) | -74.0 | 5/1 | 1.017 | 1.67 | 0 |
| lib+r | 685.0 (673.0..701.0) | -110.0 | 5/1 | 1.016 | 1.54 | 0 |
| lib+bfsr | 611.0 (601.0..653.0) | -184.0 | 5/1 | 1.021 | 2.01 | 0 |
| lib+btfsr | 607.0 (601.0..629.0) | -188.0 | 5/1 | 1.022 | 2.17 | 0 |

#### P4 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 85.0 (81.0..93.0) | +0.0 | 0/0 | 1.011 | 1.06 | 0 |
| lib+b | 93.0 (77.0..97.0) | +6.0 | 2/4 | 1.009 | 0.94 | 0 |
| lib+r | 85.0 (81.0..93.0) | +0.0 | 0/0 | 1.011 | 1.06 | 0 |
| lib+bfsr | 73.0 (73.0..97.0) | -10.0 | 4/1 | 1.011 | 1.06 | 0 |
| lib+btfsr | 87.0 (81.0..113.0) | +2.0 | 1/3 | 1.032 | 3.14 | 0 |

#### P4 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 615.0 (609.0..625.0) | +0.0 | 0/0 | 1.010 | 1.02 | 0 |
| lib+b | 573.0 (565.0..581.0) | -44.0 | 6/0 | 1.011 | 1.13 | 0 |
| lib+r | 567.0 (533.0..609.0) | -54.0 | 6/0 | 1.010 | 1.03 | 0 |
| lib+bfsr | 501.0 (489.0..521.0) | -114.0 | 6/0 | 1.015 | 1.51 | 0 |
| lib+btfsr | 495.0 (477.0..513.0) | -124.0 | 6/0 | 1.018 | 1.73 | 0 |

#### P5a 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 93.0 (93.0..97.0) | +0.0 | 0/0 | 1.010 | 0.97 | 0 |
| lib+b | 65.0 (61.0..77.0) | -30.0 | 6/0 | 1.011 | 1.06 | 0 |
| lib+r | 93.0 (93.0..97.0) | +0.0 | 0/0 | 1.010 | 0.97 | 0 |
| lib+bfsr | 63.0 (57.0..65.0) | -30.0 | 6/0 | 1.010 | 0.97 | 0 |
| lib+btfsr | 61.0 (57.0..65.0) | -34.0 | 6/0 | 1.034 | 3.28 | 0 |

#### P5a 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 681.0 (681.0..689.0) | +0.0 | 0/0 | 1.016 | 1.54 | 0 |
| lib+b | 629.0 (621.0..641.0) | -54.0 | 6/0 | 1.020 | 1.92 | 0 |
| lib+r | 479.0 (433.0..493.0) | -204.0 | 6/0 | 1.016 | 1.59 | 0 |
| lib+bfsr | 415.0 (401.0..437.0) | -266.0 | 6/0 | 1.035 | 3.33 | 0 |
| lib+btfsr | 405.0 (377.0..417.0) | -278.0 | 6/0 | 1.040 | 3.83 | 0 |

#### P5b 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 95.0 (93.0..109.0) | +0.0 | 0/0 | 1.010 | 1.01 | 0 |
| lib+b | 73.0 (69.0..93.0) | -20.0 | 5/0 | 1.011 | 1.11 | 0 |
| lib+r | 95.0 (93.0..109.0) | +0.0 | 0/0 | 1.010 | 1.01 | 0 |
| lib+bfsr | 71.0 (57.0..101.0) | -26.0 | 6/0 | 1.010 | 1.04 | 0 |
| lib+btfsr | 65.0 (61.0..73.0) | -34.0 | 6/0 | 1.033 | 3.17 | 0 |

#### P5b 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 683.0 (677.0..685.0) | +0.0 | 0/0 | 1.015 | 1.50 | 0 |
| lib+b | 625.0 (621.0..637.0) | -56.0 | 6/0 | 1.018 | 1.74 | 0 |
| lib+r | 489.0 (489.0..525.0) | -192.0 | 6/0 | 1.016 | 1.58 | 0 |
| lib+bfsr | 437.0 (393.0..461.0) | -244.0 | 6/0 | 1.027 | 2.67 | 0 |
| lib+btfsr | 457.0 (389.0..457.0) | -228.0 | 6/0 | 1.031 | 3.04 | 0 |

#### P6 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 61.0 (53.0..69.0) | +0.0 | 0/0 | 1.011 | 1.12 | 0 |
| lib+b | 61.0 (45.0..61.0) | -4.0 | 3/1 | 1.010 | 1.04 | 0 |
| lib+r | 61.0 (53.0..69.0) | +0.0 | 0/0 | 1.011 | 1.12 | 0 |
| lib+bfsr | 49.0 (45.0..53.0) | -14.0 | 6/0 | 1.010 | 1.02 | 0 |
| lib+btfsr | 55.0 (45.0..61.0) | -8.0 | 6/0 | 1.033 | 3.23 | 0 |

#### P6 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 413.0 (389.0..413.0) | +0.0 | 0/0 | 1.019 | 1.87 | 0 |
| lib+b | 377.0 (361.0..389.0) | -34.0 | 6/0 | 1.021 | 2.10 | 0 |
| lib+r | 353.0 (349.0..373.0) | -60.0 | 6/0 | 1.020 | 2.01 | 0 |
| lib+bfsr | 325.0 (317.0..329.0) | -86.0 | 6/0 | 1.036 | 3.45 | 0 |
| lib+btfsr | 321.0 (317.0..341.0) | -92.0 | 6/0 | 1.037 | 3.52 | 0 |

#### P7 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 93.0 (85.0..97.0) | +0.0 | 0/0 | 1.011 | 1.06 | 0 |
| lib+b | 77.0 (73.0..85.0) | -10.0 | 6/0 | 1.010 | 1.04 | 0 |
| lib+r | 93.0 (85.0..97.0) | +0.0 | 0/0 | 1.011 | 1.06 | 0 |
| lib+bfsr | 73.0 (69.0..97.0) | -16.0 | 5/1 | 1.010 | 1.02 | 0 |
| lib+btfsr | 79.0 (77.0..81.0) | -14.0 | 6/0 | 1.033 | 3.19 | 0 |

#### P7 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 617.0 (609.0..621.0) | +0.0 | 0/0 | 1.010 | 1.04 | 0 |
| lib+b | 585.0 (573.0..597.0) | -30.0 | 6/0 | 1.013 | 1.29 | 0 |
| lib+r | 603.0 (581.0..609.0) | -14.0 | 6/0 | 1.011 | 1.12 | 0 |
| lib+bfsr | 535.0 (517.0..541.0) | -82.0 | 6/0 | 1.017 | 1.69 | 0 |
| lib+btfsr | 529.0 (525.0..545.0) | -84.0 | 6/0 | 1.028 | 2.69 | 0 |

#### M1 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 57.0 (57.0..61.0) | +0.0 | 0/0 | 1.010 | 0.96 | 0 |
| lib+b | 57.0 (45.0..61.0) | -2.0 | 3/1 | 1.010 | 1.02 | 0 |
| lib+r | 57.0 (57.0..61.0) | +0.0 | 0/0 | 1.010 | 0.96 | 0 |
| lib+bfsr | 45.0 (45.0..53.0) | -12.0 | 6/0 | 1.009 | 0.89 | 0 |
| lib+btfsr | 51.0 (45.0..57.0) | -8.0 | 5/0 | 1.032 | 3.09 | 0 |

#### M1 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 401.0 (377.0..409.0) | +0.0 | 0/0 | 1.019 | 1.90 | 0 |
| lib+b | 367.0 (341.0..381.0) | -42.0 | 6/0 | 1.021 | 2.02 | 0 |
| lib+r | 349.0 (345.0..353.0) | -52.0 | 6/0 | 1.020 | 1.96 | 0 |
| lib+bfsr | 321.0 (313.0..333.0) | -84.0 | 6/0 | 1.026 | 2.48 | 0 |
| lib+btfsr | 329.0 (317.0..341.0) | -78.0 | 6/0 | 1.031 | 3.04 | 0 |

#### M2 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 118.0 (76.0..124.0) | +0.0 | 0/0 | 1.024 | 2.39 | 0 |
| lib+b | 116.0 (100.0..188.0) | +8.0 | 2/3 | 1.027 | 2.58 | 0 |
| lib+r | 118.0 (76.0..124.0) | +0.0 | 0/0 | 1.024 | 2.39 | 0 |
| lib+bfsr | 108.0 (92.0..116.0) | -10.0 | 4/2 | 1.025 | 2.44 | 0 |
| lib+btfsr | 100.0 (76.0..116.0) | -14.0 | 4/1 | 1.046 | 4.40 | 0 |

#### M2 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 472.0 (444.0..508.0) | +0.0 | 0/0 | 1.031 | 3.03 | 0 |
| lib+b | 446.0 (428.0..492.0) | -12.0 | 6/0 | 1.034 | 3.30 | 0 |
| lib+r | 428.0 (400.0..452.0) | -40.0 | 6/0 | 1.034 | 3.29 | 0 |
| lib+bfsr | 388.0 (372.0..424.0) | -72.0 | 6/0 | 1.035 | 3.40 | 0 |
| lib+btfsr | 410.0 (380.0..432.0) | -56.0 | 6/0 | 1.042 | 3.99 | 0 |

#### S1 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 297.0 (293.0..301.0) | +0.0 | 0/0 | 1.010 | 1.00 | 0 |
| lib+b | 281.0 (281.0..281.0) | -16.0 | 6/0 | 1.034 | 3.26 | 0 |
| lib+r | 297.0 (293.0..301.0) | +0.0 | 0/0 | 1.010 | 1.00 | 0 |
| lib+bfsr | 281.0 (281.0..281.0) | -16.0 | 6/0 | 1.035 | 3.39 | 0 |
| lib+btfsr | 281.0 (281.0..281.0) | -16.0 | 6/0 | 1.056 | 5.32 | 0 |

#### S1 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 2411.0 (2409.0..2417.0) | +0.0 | 0/0 | 1.010 | 1.04 | 0 |
| lib+b | 2349.0 (2345.0..2373.0) | -62.0 | 6/0 | 1.013 | 1.28 | 0 |
| lib+r | 2329.0 (2325.0..2353.0) | -82.0 | 6/0 | 1.014 | 1.44 | 0 |
| lib+bfsr | 2273.0 (2245.0..2293.0) | -140.0 | 6/0 | 1.015 | 1.48 | 0 |
| lib+btfsr | 2273.0 (2257.0..2301.0) | -140.0 | 6/0 | 1.018 | 1.76 | 0 |

#### S2 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 338.0 (328.0..364.0) | +0.0 | 0/0 | 1.065 | 6.08 | 0 |
| lib+b | 306.0 (292.0..328.0) | -42.0 | 5/0 | 1.078 | 7.27 | 0 |
| lib+r | 338.0 (328.0..364.0) | +0.0 | 0/0 | 1.065 | 6.08 | 0 |
| lib+bfsr | 300.0 (292.0..316.0) | -34.0 | 6/0 | 1.065 | 6.14 | 0 |
| lib+btfsr | 302.0 (300.0..336.0) | -32.0 | 6/0 | 1.100 | 9.05 | 0 |

#### S2 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 2536.0 (2340.0..2564.0) | +0.0 | 0/0 | 1.075 | 6.96 | 0 |
| lib+b | 2496.0 (2448.0..2524.0) | -32.0 | 4/2 | 1.082 | 7.61 | 0 |
| lib+r | 2442.0 (2416.0..2476.0) | -82.0 | 5/1 | 1.076 | 7.09 | 0 |
| lib+bfsr | 2332.0 (2304.0..2372.0) | -200.0 | 5/1 | 1.111 | 9.95 | 0 |
| lib+btfsr | 2366.0 (2300.0..2388.0) | -168.0 | 6/0 | 1.112 | 10.10 | 0 |

