### Summary over the 30 cells: median paired change of the per-run p50 against lib (ms; - is faster)

| arm | cells faster in every seed | cells slower in any seed | worst cell | best cell | wire/delivered (worst cell) | undelivered |
|---|---|---|---|---|---|---|
| lib+b | 17 | 8 | RS 128K +20.0 | P4 1M -72.0 | S2 1M 1.088 | 0 |
| lib+r | 12 | 3 | N2 1M +56.0 | P5a 1M -272.0 | S2 1M 1.085 | 0 |
| lib+bfsr | 19 | 6 | RS 128K +8.0 | P5a 1M -356.0 | S2 1M 1.094 | 0 |
| lib+btfsr | 18 | 9 | RS 128K +0.0 | P5a 1M -340.0 | S2 128K 1.109 | 0 |

#### RS 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 85.0 (77.0..85.0) | +0.0 | 0/0 | 1.011 | 1.05 | 0 |
| lib+b | 105.0 (69.0..117.0) | +20.0 | 1/5 | 1.010 | 1.02 | 0 |
| lib+r | 85.0 (77.0..85.0) | +0.0 | 0/0 | 1.011 | 1.05 | 0 |
| lib+bfsr | 93.0 (69.0..109.0) | +8.0 | 1/4 | 1.011 | 1.09 | 0 |
| lib+btfsr | 85.0 (61.0..133.0) | +0.0 | 3/3 | 1.031 | 3.05 | 0 |

#### RS 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 589.0 (533.0..613.0) | +0.0 | 0/0 | 1.017 | 1.71 | 0 |
| lib+b | 541.0 (485.0..573.0) | -48.0 | 6/0 | 1.021 | 2.09 | 0 |
| lib+r | 445.0 (437.0..453.0) | -148.0 | 6/0 | 1.020 | 1.99 | 0 |
| lib+bfsr | 413.0 (381.0..437.0) | -176.0 | 6/0 | 1.028 | 2.70 | 0 |
| lib+btfsr | 409.0 (389.0..437.0) | -172.0 | 6/0 | 1.024 | 2.36 | 0 |

#### N1 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 62.0 (50.0..66.0) | +0.0 | 0/0 | 1.005 | 0.49 | 0 |
| lib+b | 50.0 (34.0..66.0) | -8.0 | 5/0 | 1.006 | 0.55 | 0 |
| lib+r | 62.0 (50.0..66.0) | +0.0 | 0/0 | 1.005 | 0.49 | 0 |
| lib+bfsr | 50.0 (42.0..58.0) | -8.0 | 6/0 | 1.005 | 0.54 | 0 |
| lib+btfsr | 50.0 (34.0..58.0) | -12.0 | 6/0 | 1.027 | 2.63 | 0 |

#### N1 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 298.0 (282.0..314.0) | +0.0 | 0/0 | 1.005 | 0.53 | 0 |
| lib+b | 258.0 (250.0..290.0) | -32.0 | 6/0 | 1.005 | 0.54 | 0 |
| lib+r | 254.0 (226.0..274.0) | -40.0 | 6/0 | 1.005 | 0.52 | 0 |
| lib+bfsr | 214.0 (202.0..226.0) | -88.0 | 6/0 | 1.006 | 0.55 | 0 |
| lib+btfsr | 230.0 (202.0..258.0) | -68.0 | 6/0 | 1.008 | 0.81 | 0 |

#### N2 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 56.0 (56.0..56.0) | +0.0 | 0/0 | 1.001 | 0.12 | 0 |
| lib+b | 16.0 (16.0..16.0) | -40.0 | 6/0 | 1.001 | 0.10 | 0 |
| lib+r | 56.0 (56.0..56.0) | +0.0 | 0/0 | 1.001 | 0.12 | 0 |
| lib+bfsr | 16.0 (16.0..16.0) | -40.0 | 6/0 | 1.001 | 0.10 | 0 |
| lib+btfsr | 16.0 (16.0..16.0) | -40.0 | 6/0 | 1.021 | 2.02 | 0 |

#### N2 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 312.0 (312.0..336.0) | +0.0 | 0/0 | 1.001 | 0.10 | 0 |
| lib+b | 256.0 (248.0..272.0) | -56.0 | 6/0 | 1.004 | 0.39 | 0 |
| lib+r | 368.0 (368.0..384.0) | +56.0 | 0/6 | 1.001 | 0.11 | 0 |
| lib+bfsr | 300.0 (280.0..352.0) | -12.0 | 3/3 | 1.004 | 0.38 | 0 |
| lib+btfsr | 296.0 (280.0..328.0) | -16.0 | 5/1 | 1.004 | 0.39 | 0 |

#### N3 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 43.0 (40.0..43.0) | +0.0 | 0/0 | 1.001 | 0.12 | 0 |
| lib+b | 33.5 (32.0..35.0) | -8.0 | 6/0 | 1.001 | 0.10 | 0 |
| lib+r | 43.0 (40.0..43.0) | +0.0 | 0/0 | 1.001 | 0.12 | 0 |
| lib+bfsr | 35.0 (32.0..35.0) | -8.0 | 6/0 | 1.001 | 0.10 | 0 |
| lib+btfsr | 33.5 (32.0..35.0) | -8.0 | 6/0 | 1.024 | 2.30 | 0 |

#### N3 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 181.0 (179.0..192.0) | +0.0 | 0/0 | 1.001 | 0.10 | 0 |
| lib+b | 153.0 (150.0..163.0) | -28.0 | 6/0 | 1.001 | 0.11 | 0 |
| lib+r | 179.0 (179.0..183.0) | -2.0 | 3/2 | 1.001 | 0.11 | 0 |
| lib+bfsr | 151.0 (150.0..155.0) | -28.5 | 6/0 | 1.001 | 0.10 | 0 |
| lib+btfsr | 150.0 (148.0..151.0) | -32.0 | 6/0 | 1.004 | 0.38 | 0 |

#### N4 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 139.0 (135.0..167.0) | +0.0 | 0/0 | 1.044 | 4.21 | 0 |
| lib+b | 127.0 (119.0..167.0) | -8.0 | 5/1 | 1.038 | 3.62 | 0 |
| lib+r | 139.0 (135.0..167.0) | +0.0 | 0/0 | 1.044 | 4.21 | 0 |
| lib+bfsr | 139.0 (127.0..183.0) | -4.0 | 3/1 | 1.038 | 3.66 | 0 |
| lib+btfsr | 151.0 (127.0..167.0) | +0.0 | 2/2 | 1.058 | 5.46 | 0 |

#### N4 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 887.0 (879.0..903.0) | +0.0 | 0/0 | 1.046 | 4.42 | 0 |
| lib+b | 831.0 (823.0..839.0) | -56.0 | 6/0 | 1.045 | 4.29 | 0 |
| lib+r | 759.0 (751.0..815.0) | -124.0 | 6/0 | 1.046 | 4.44 | 0 |
| lib+bfsr | 695.0 (647.0..719.0) | -188.0 | 6/0 | 1.050 | 4.74 | 0 |
| lib+btfsr | 715.0 (663.0..807.0) | -168.0 | 6/0 | 1.052 | 4.92 | 0 |

#### P3 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 109.0 (109.0..117.0) | +0.0 | 0/0 | 1.010 | 0.97 | 0 |
| lib+b | 93.0 (93.0..101.0) | -16.0 | 6/0 | 1.009 | 0.89 | 0 |
| lib+r | 109.0 (109.0..117.0) | +0.0 | 0/0 | 1.010 | 0.97 | 0 |
| lib+bfsr | 93.0 (85.0..109.0) | -16.0 | 5/0 | 1.010 | 1.02 | 0 |
| lib+btfsr | 101.0 (93.0..101.0) | -12.0 | 6/0 | 1.032 | 3.12 | 0 |

#### P3 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 813.0 (813.0..821.0) | +0.0 | 0/0 | 1.013 | 1.28 | 0 |
| lib+b | 765.0 (749.0..789.0) | -48.0 | 6/0 | 1.014 | 1.35 | 0 |
| lib+r | 717.0 (693.0..749.0) | -96.0 | 6/0 | 1.019 | 1.90 | 0 |
| lib+bfsr | 681.0 (645.0..701.0) | -136.0 | 6/0 | 1.021 | 2.07 | 0 |
| lib+btfsr | 685.0 (613.0..709.0) | -132.0 | 6/0 | 1.023 | 2.21 | 0 |

#### P4 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 109.0 (109.0..109.0) | +0.0 | 0/0 | 1.010 | 0.95 | 0 |
| lib+b | 113.0 (85.0..165.0) | +4.0 | 3/3 | 1.011 | 1.12 | 0 |
| lib+r | 109.0 (109.0..109.0) | +0.0 | 0/0 | 1.010 | 0.95 | 0 |
| lib+bfsr | 117.0 (77.0..149.0) | +8.0 | 2/4 | 1.011 | 1.06 | 0 |
| lib+btfsr | 93.0 (77.0..141.0) | -16.0 | 4/2 | 1.032 | 3.13 | 0 |

#### P4 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 813.0 (813.0..813.0) | +0.0 | 0/0 | 1.011 | 1.04 | 0 |
| lib+b | 741.0 (733.0..757.0) | -72.0 | 6/0 | 1.011 | 1.06 | 0 |
| lib+r | 609.0 (565.0..645.0) | -204.0 | 6/0 | 1.012 | 1.19 | 0 |
| lib+bfsr | 537.0 (525.0..613.0) | -276.0 | 6/0 | 1.015 | 1.48 | 0 |
| lib+btfsr | 525.0 (509.0..541.0) | -288.0 | 6/0 | 1.017 | 1.68 | 0 |

#### P5a 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 117.0 (117.0..117.0) | +0.0 | 0/0 | 1.010 | 1.00 | 0 |
| lib+b | 105.0 (77.0..117.0) | -12.0 | 3/0 | 1.010 | 1.04 | 0 |
| lib+r | 117.0 (117.0..117.0) | +0.0 | 0/0 | 1.010 | 1.00 | 0 |
| lib+bfsr | 89.0 (69.0..117.0) | -28.0 | 5/0 | 1.011 | 1.05 | 0 |
| lib+btfsr | 117.0 (69.0..117.0) | +0.0 | 2/0 | 1.032 | 3.12 | 0 |

#### P5a 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 821.0 (821.0..821.0) | +0.0 | 0/0 | 1.013 | 1.30 | 0 |
| lib+b | 757.0 (741.0..773.0) | -64.0 | 6/0 | 1.024 | 2.38 | 0 |
| lib+r | 549.0 (533.0..573.0) | -272.0 | 6/0 | 1.014 | 1.33 | 0 |
| lib+bfsr | 465.0 (429.0..557.0) | -356.0 | 6/0 | 1.026 | 2.57 | 0 |
| lib+btfsr | 481.0 (437.0..509.0) | -340.0 | 6/0 | 1.025 | 2.43 | 0 |

#### P5b 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 117.0 (117.0..117.0) | +0.0 | 0/0 | 1.011 | 1.11 | 0 |
| lib+b | 117.0 (117.0..117.0) | +0.0 | 0/0 | 1.010 | 1.00 | 0 |
| lib+r | 117.0 (117.0..117.0) | +0.0 | 0/0 | 1.011 | 1.11 | 0 |
| lib+bfsr | 117.0 (85.0..117.0) | +0.0 | 2/0 | 1.010 | 1.02 | 0 |
| lib+btfsr | 117.0 (77.0..125.0) | +0.0 | 2/1 | 1.033 | 3.20 | 0 |

#### P5b 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 821.0 (813.0..837.0) | +0.0 | 0/0 | 1.014 | 1.33 | 0 |
| lib+b | 757.0 (749.0..781.0) | -60.0 | 6/0 | 1.014 | 1.42 | 0 |
| lib+r | 569.0 (517.0..821.0) | -248.0 | 6/0 | 1.014 | 1.37 | 0 |
| lib+bfsr | 533.0 (469.0..749.0) | -292.0 | 6/0 | 1.018 | 1.79 | 0 |
| lib+btfsr | 537.0 (501.0..749.0) | -280.0 | 6/0 | 1.023 | 2.25 | 0 |

#### P6 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 69.0 (61.0..69.0) | +0.0 | 0/0 | 1.011 | 1.09 | 0 |
| lib+b | 61.0 (53.0..69.0) | -4.0 | 3/0 | 1.010 | 1.02 | 0 |
| lib+r | 69.0 (61.0..69.0) | +0.0 | 0/0 | 1.011 | 1.09 | 0 |
| lib+bfsr | 61.0 (45.0..77.0) | -8.0 | 4/1 | 1.010 | 1.02 | 0 |
| lib+btfsr | 61.0 (45.0..69.0) | -4.0 | 3/0 | 1.032 | 3.12 | 0 |

#### P6 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 421.0 (413.0..437.0) | +0.0 | 0/0 | 1.018 | 1.78 | 0 |
| lib+b | 393.0 (389.0..405.0) | -24.0 | 6/0 | 1.019 | 1.89 | 0 |
| lib+r | 409.0 (381.0..421.0) | -20.0 | 6/0 | 1.019 | 1.84 | 0 |
| lib+bfsr | 361.0 (349.0..365.0) | -64.0 | 6/0 | 1.025 | 2.40 | 0 |
| lib+btfsr | 365.0 (349.0..381.0) | -64.0 | 6/0 | 1.028 | 2.72 | 0 |

#### P7 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 109.0 (109.0..109.0) | +0.0 | 0/0 | 1.010 | 1.04 | 0 |
| lib+b | 93.0 (85.0..125.0) | -16.0 | 5/1 | 1.010 | 1.02 | 0 |
| lib+r | 109.0 (109.0..109.0) | +0.0 | 0/0 | 1.010 | 1.04 | 0 |
| lib+bfsr | 85.0 (85.0..109.0) | -24.0 | 5/0 | 1.010 | 1.02 | 0 |
| lib+btfsr | 93.0 (77.0..133.0) | -16.0 | 5/1 | 1.033 | 3.22 | 0 |

#### P7 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 813.0 (805.0..813.0) | +0.0 | 0/0 | 1.010 | 1.04 | 0 |
| lib+b | 745.0 (741.0..765.0) | -68.0 | 6/0 | 1.012 | 1.19 | 0 |
| lib+r | 621.0 (613.0..645.0) | -192.0 | 6/0 | 1.013 | 1.30 | 0 |
| lib+bfsr | 573.0 (565.0..613.0) | -240.0 | 6/0 | 1.028 | 2.75 | 0 |
| lib+btfsr | 569.0 (557.0..605.0) | -240.0 | 6/0 | 1.024 | 2.33 | 0 |

#### M1 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 61.0 (61.0..69.0) | +0.0 | 0/0 | 1.011 | 1.04 | 0 |
| lib+b | 53.0 (45.0..61.0) | -12.0 | 5/0 | 1.010 | 0.98 | 0 |
| lib+r | 61.0 (61.0..69.0) | +0.0 | 0/0 | 1.011 | 1.04 | 0 |
| lib+bfsr | 49.0 (45.0..61.0) | -16.0 | 5/0 | 1.010 | 1.02 | 0 |
| lib+btfsr | 53.0 (45.0..61.0) | -12.0 | 5/0 | 1.032 | 3.09 | 0 |

#### M1 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 417.0 (413.0..429.0) | +0.0 | 0/0 | 1.015 | 1.50 | 0 |
| lib+b | 393.0 (389.0..445.0) | -24.0 | 5/1 | 1.017 | 1.65 | 0 |
| lib+r | 397.0 (381.0..413.0) | -16.0 | 6/0 | 1.016 | 1.62 | 0 |
| lib+bfsr | 361.0 (333.0..365.0) | -60.0 | 6/0 | 1.017 | 1.65 | 0 |
| lib+btfsr | 361.0 (341.0..373.0) | -60.0 | 6/0 | 1.019 | 1.90 | 0 |

#### M2 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 124.0 (100.0..132.0) | +0.0 | 0/0 | 1.029 | 2.86 | 0 |
| lib+b | 108.0 (84.0..180.0) | -8.0 | 4/1 | 1.026 | 2.52 | 0 |
| lib+r | 124.0 (100.0..132.0) | +0.0 | 0/0 | 1.029 | 2.86 | 0 |
| lib+bfsr | 116.0 (100.0..172.0) | -4.0 | 3/2 | 1.026 | 2.51 | 0 |
| lib+btfsr | 120.0 (100.0..132.0) | -8.0 | 3/2 | 1.050 | 4.75 | 0 |

#### M2 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 508.0 (468.0..548.0) | +0.0 | 0/0 | 1.029 | 2.79 | 0 |
| lib+b | 492.0 (468.0..572.0) | -16.0 | 4/2 | 1.029 | 2.79 | 0 |
| lib+r | 468.0 (452.0..516.0) | -36.0 | 5/1 | 1.029 | 2.81 | 0 |
| lib+bfsr | 428.0 (396.0..492.0) | -80.0 | 6/0 | 1.033 | 3.21 | 0 |
| lib+btfsr | 444.0 (420.0..508.0) | -64.0 | 5/1 | 1.038 | 3.65 | 0 |

#### S1 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 301.0 (301.0..301.0) | +0.0 | 0/0 | 1.010 | 0.96 | 0 |
| lib+b | 285.0 (285.0..285.0) | -16.0 | 6/0 | 1.033 | 3.21 | 0 |
| lib+r | 301.0 (301.0..301.0) | +0.0 | 0/0 | 1.010 | 0.96 | 0 |
| lib+bfsr | 285.0 (277.0..285.0) | -16.0 | 6/0 | 1.034 | 3.31 | 0 |
| lib+btfsr | 285.0 (277.0..285.0) | -16.0 | 6/0 | 1.055 | 5.18 | 0 |

#### S1 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 2421.0 (2413.0..2421.0) | +0.0 | 0/0 | 1.019 | 1.85 | 0 |
| lib+b | 2357.0 (2349.0..2365.0) | -60.0 | 6/0 | 1.015 | 1.50 | 0 |
| lib+r | 2381.0 (2373.0..2397.0) | -36.0 | 6/0 | 1.015 | 1.46 | 0 |
| lib+bfsr | 2289.0 (2277.0..2309.0) | -128.0 | 6/0 | 1.026 | 2.55 | 0 |
| lib+btfsr | 2289.0 (2277.0..2309.0) | -128.0 | 6/0 | 1.030 | 2.89 | 0 |

#### S2 128K

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 332.0 (332.0..364.0) | +0.0 | 0/0 | 1.058 | 5.44 | 0 |
| lib+b | 336.0 (300.0..340.0) | +0.0 | 2/2 | 1.074 | 6.92 | 0 |
| lib+r | 332.0 (332.0..364.0) | +0.0 | 0/0 | 1.058 | 5.44 | 0 |
| lib+bfsr | 308.0 (292.0..340.0) | -24.0 | 6/0 | 1.078 | 7.19 | 0 |
| lib+btfsr | 316.0 (308.0..340.0) | -20.0 | 5/1 | 1.109 | 9.87 | 0 |

#### S2 1M

| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |
|---|---|---|---|---|---|---|
| lib | 2560.0 (2532.0..2572.0) | +0.0 | 0/0 | 1.072 | 6.69 | 0 |
| lib+b | 2500.0 (2468.0..2508.0) | -60.0 | 6/0 | 1.088 | 8.06 | 0 |
| lib+r | 2444.0 (2420.0..2500.0) | -124.0 | 6/0 | 1.085 | 7.83 | 0 |
| lib+bfsr | 2348.0 (2332.0..2372.0) | -204.0 | 6/0 | 1.094 | 8.62 | 0 |
| lib+btfsr | 2360.0 (2316.0..2404.0) | -192.0 | 6/0 | 1.097 | 8.82 | 0 |

