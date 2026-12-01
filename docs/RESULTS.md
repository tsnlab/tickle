# TickLE performance results

**TL;DR.** TickLE against FastDDS and CycloneDDS on two Raspberry Pi 5s; zenoh is reference only and never scored.
- Core, cross-host: WIN 139, DRAW 11, LOSE 0 of 150. Core, same host: WIN 18 of 18.
  (October campaign, `09a0437d` to `d58873cf`, The 2026-11-10 rerun, 3 reps: main `d2de7c3d` 136 / 14 / 0, `836665bb`
  137 / 13 / 0, also 150 cells, no LOSE; row `KS`.)
- ROS 2 (rmw), cross-host: WIN 21, DRAW 6, LOSE 1 of 28 (row 63c). Same host: WIN 52 of 52.
- Large messages (L4): WIN 58, DRAW 21, LOSE 1 of 80: subscriber CPU per MB against FastDDS at 4 MB, 15 Hz.
- Latency is measured from creation time, throughput is goodput, and nothing is pinned.
- Wireless-like links (2.2.0): emulation only (`tc`/netem), never Wi-Fi performance; no real wireless hardware was used. Wi-Fi comparison against the DDS stacks: fixed pacing at 95% of the carried rate WIN 65 / TIE 31 / LOSE 0 / VOID 16 of 112 verdicts, on the emulated links only. Table: [section 5](#5-wireless-like-links-220-emulation-only).

Full text before this shortening (per-run histories, traces, every rule's reading): `git show e6b23b63:docs/RESULTS.md`.
Older still (provenance prose, pinned figures, zenoh columns): `git show a89aefe2:docs/RESULTS.md`.

## At a glance

| headline | TickLE | FastDDS | CycloneDDS | row |
|---|---:|---:|---:|---|
| **Core, cross-host** ([section 2](#2-cross-host-two-pis-over-the-rigs-link)) | | | | |
| RTT p50 from creation, P1, ms | **0.211** | 0.346 | 0.312 | 1c |
| RELIABLE goodput, P1, Mbps | **111** | 24.0 | 50.7 | 7 |
| RELIABLE throughput kept at 5% loss, P1 / P4 | **84.9% / 94.9%** | 44.6% / ◊ | 4.9% / 1.5% | 16-17 |
| **Core, same host** ([section 1](#1-same-host-shared-memory)) | | | | |
| BEST_EFFORT goodput, P2, Mbps | **20,303** | 0.25 | 915 | S1 |
| RTT mean from creation, P3, 200/s, ms | **0.037** | 0.158 | ◊ (0.132) | S9c |
| **rmw, cross-host** ([rmw layer](#rmw-layer)) | | | | |
| RTT mean from creation, block wait, Bench 64 B, ms | **0.245** | 0.383 | 0.335 | 48c |
| delivered msg/s, RELIABLE KEEP_ALL, Array1k, 5% loss | **74,129** | does not run | 1,808 | 73 |
| **rmw, same host** ([rmw layer, same host](#rmw-layer-same-host)) | | | | |
| RTT mean from creation, block wait, Bench 64 B, us | **40.2** | 190.1 | 171.7 | R1c |
| **rmw, large messages** ([L4](#rmw-large-messages-l4-cross-host)); FastDDS as shipped / 1472 | | | | |
| delivered, Array1m RELIABLE 30 Hz, 5% loss | **100%** | 0% / 100% | 2.4-4.0% | I1L |
| latency median from creation, Array4m 30 Hz (saturating), ms | **55.8** | 2,026 / 7,599 | 1,900 | I4s |

Campaign `T` (FastDDS `maxMessageSize` 1472): WIN 18, DRAW 2, LOSE 0 of 20. QoS row 44 WIN.

**Corrected 2026-10-28:** this table showed rows 7, 16-17, S1 and S9c from older sessions (rows 7 and 16-17 from `A`
at `09a0437d`, S1 and S9c from `SF` / `SC`) while the section tables below had been re-measured (`D`, `SB`, `SB9`).
It now repeats the section tables.

### Every LOSE

- **L4 I4 best effort (Array4m 15 Hz), subscriber CPU per MB against FastDDS as shipped**, 2.20 against 2.11 ms/MB
  (+4.5%, `HP`): the 4 MB in-place buffer is larger than the Pi 5's 2 MB L3. THP, `nt`, `rev`, `ntrev` and no in-place
  read changed nothing (`i4be_cpu_gap.sh`).
- **rmw row 63c (Array1k RELIABLE, 100 us poll) against CycloneDDS**, 0.4006 against 0.3957 ms (interquartile rule;
  DRAW on range and on the stamp). CycloneDDS's `spin_some` sleeps ~42 us in a futex each call (zero timeout stretched
  by the 50 us default timer slack) and takes replies that arrive meanwhile; rmw_tickle's makes no syscall and returns
  in 8.5 us. At busy poll rmw_tickle is 13.6 us faster. Kept as measured (user, 2026-10-18).

### Every DRAW

- **Row 5c, +10 ms netem:** netem swamps a 0.2 ms RTT (one DRAW in `A`).
- **Loss TIEs** (10 in `A`, 2 in `T`): TickLE lost nothing; each vendor lost nothing or had a range touching zero.
- **rmw 59c, 61c, 65c-67c against CycloneDDS:** at 50-200 us poll sleeps the poll cycle dominates (see 63c).
- **rmw row 74, Array4k KEEP_ALL at 0% loss:** all three at the link ceiling.
- **L4, 21 letters:** delivered % where everyone delivered 100% (13); against FastDDS as shipped, CPU per MB at I1,
  I1 best effort, I4 RELIABLE and I4s (8).

**Behind inside a lead (not scored):**
- On the pong Pi rmw_tickle's receive (tap -> receive return) is **+2.4 / +1.7 us idle** and **+0.7 / +1.2 us warm**
  behind CycloneDDS / FastDDS (`KH2W`, 2026-11-01, `4df669cc`, libc build, 13 reps; idle = the ~100 ms-paced pong,
  warm = a datagram 50 ms before each ping). The idle part is `C12I`. The warm part is the cost of one thread waiting
  on many sources through io_uring's deferred completion; the vendors block in recvmsg on a dedicated thread. Fixed
  files and POLL_FIRST on the wait ring moved it by <= 0.06 us and made the RTT worse, so it stays a documented
  limit (the user, 2026-11-01). The whole tap -> callback is shorter: 24.9-26.4 against 38.8-39.7 / 49.4-53.6 us
  (`KH2`, `132548dd`). Was "+2.0 / +1.1 us" (`KH2B`, 2026-10-24), the idle cell alone; corrected 2026-10-21 (was
  "kernel wake ~6 us slower") and 2026-10-23 (`KH`'s ~4-5 us -> `KH2`'s +2.4 / +1.3).
- Hybrid AUTO's p99 is above forced MTU at 0.01% and 0.1% loss ([Hybrid](#hybrid-transport-large-samples-rig)).
- zenoh-pico 1.10.2 (reference) beats TickLE in no throughput or CPU cell; its RELIABLE latency p99 is just below TickLE's at P1 and P3, and its TCP session dies at max rate and under loss ([zenoh](#zenoh-pico-and-rmw_zenoh-reference-not-scored)).

## How to read these numbers

- **Throughput is goodput**: complete, unique samples the receiving application got in the measured window.
- **Latency is from creation time**: from when the sample or ping was due. The send-stamp figure is a diagnostic.
- **CPU, memory and wire bytes are per delivered sample** (or per MB, or per answered round trip). Nothing is pinned.
- **WIN** when every TickLE rep beats every rep of every scored vendor, **LOSE** when a vendor's reps all beat TickLE's.
- **◊ DELIVERY FAILED**: a vendor delivered less than it sent in a RELIABLE cell; in parentheses, not scored.
- ⚪ not scored; ✗ refused or transport died (never a figure); ‡ at the ~940 Mbps link ceiling (or iox-roudi
  included, section 1).
- **src** is a code from [Sources](#3-sources). Compare figures within one session. Rules: [TESTING.md](TESTING.md).

## 1. Same host (shared memory)

One rig Pi, each framework on its own shared memory (FastDDS data-sharing as shipped, CycloneDDS with iceoryx), 3
reps. Every scored row is a WIN.

| # | metric | TickLE | FastDDS | CycloneDDS | src |
|---|---|---:|---:|---:|---|
| | **Goodput, Mbps** | | | | |
| S1 | BEST_EFFORT KEEP_LAST 1, max rate, P2 1292 B | **20,303** | 0.25 | 915 | SB |
| S2 | BEST_EFFORT KEEP_LAST 1, max rate, P3 1424 B | **21,284** | 0.48 | 1,025 | SB |
| S3 | BEST_EFFORT KEEP_LAST 1, max rate, P4 2800 B | **24,773** | 1.20 | 1,876 | SB |
| S4 | RELIABLE, P2 | **13,949** | 977 | ◊ (2,248) | SB |
| S5 | RELIABLE, P3 | **14,957** | 1,086 | ◊ (2,385) | SB |
| S6 | RELIABLE, P4 | **15,247** | 1,879 | ◊ (4,552) | SB |
| | **RTT mean from creation, ms** (one ping in flight, 200/s unless noted) | | | | |
| S7c | P2 | **0.037** | 0.161 | 0.131 | SB |
| S8c | P2, 20/s | **0.034** | 0.179 | 0.141 | SB |
| S9c | P3 | **0.037** | 0.158 | ◊ (0.132) | SB9 |
| S10c | P4 | **0.041** | 0.156 | 0.126 | SB |
| | **CPU, us** | | | | |
| S11 | publisher per delivered sample, BEST_EFFORT P4 max rate | **0.907** | 17,311 | 12.04 ‡ | SB |
| S12 | client per round trip, P2 20/s | **22.8** | 85.1 | 52.1 | SB |
| S17 | client + server per delivered sample, RELIABLE P3 | **1.51** | 30.38 | ◊ (11.99) | SB |
| S18 | client + server per round trip, P3 200/s | **36.2** | 166.0 | 94.1 ‡ | SB |
| | **Memory, MB** | | | | |
| S13 | publisher peak RSS, BEST_EFFORT P4 | **3.3** | 15.4 | – | SB |
| S19 | client + server peak RSS, RELIABLE P3 | **8.5** | 46.9 | ◊ (239.2 ‡) | SB |
| | **Mixed: one publisher, a subscriber on its host and one across the link, k samples/s** | | | | |
| S15 | BEST_EFFORT, local / remote | **90.7 / 90.7**, loss 0 | 53.1 / 54.6, loss 4-22% | 49.7 / 70.6, loss 20-33% / 0.1% | MX |
| S16 | RELIABLE, local / remote | **90.7 / 90.7** | 30.8 / 30.8 | 71.7 / 71.7 | MX |
| S14 | wire bytes per sample, every cell (not scored) | 0 | 0 | 0 | |

- **`SB`, 2026-10-19, `60f49f6a`**, every framework in rotated order per rep; BE P4 (S3, S11, S13) 5 reps. Against
  TickLE's previous figures S1-S3 -1.2..-3.2% (CycloneDDS -2.0..+1.2% in the same session), S4-S6 +1.3..+2.2%.
  The QoS work did not cause the drop: A/B `QB2` (16 reps an arm) read P2-P4 goodput -0.21%, +0.24%, -0.19%.
- **S9c** re-run alone (`SB9`): `SB`'s R4 control missed by 0.2 us.
- **◊ CycloneDDS** lost 0.02-0.07% of RELIABLE throughput in every rep; 1 of 10,140 round trips in one S9c rep.
  **‡** CycloneDDS includes iox-roudi (212 MB RSS, 1.6 us CPU per round trip).
- **FastDDS delivers ~0% in S1-S3**, a rate-dependent overrun at BEST_EFFORT KEEP_LAST 1.
- **Corrected 2026-10-18:** S7c-S9c, S12, S18 replace `596e9c9c`'s (S7c-S9c 0.082 ms): the polling thread's 1 ns
  timer slack (`119d14bd`) cut TickLE's ping delay from ~60 us to 15 us. S10c 0.086 -> 0.041 ms in `SB` for the same reason.
- **Corrected 2026-10-17:** S1-S3 were send rates until goodput (FastDDS S1 6,370 -> 0.31 Mbps).

### rmw layer, same host

`rclcpp` on one Pi, each rmw on its shipped same-host transport; RTT by `rmw_perf_pingpong` at 1 ms, throughput by
apex `perf_test`; 3 reps. Every row is a WIN.

| # | metric, cell | rmw_tickle | FastDDS | CycloneDDS | src |
|---|---|---:|---:|---:|---|
| | **RTT mean from creation, us** | | | | |
| R1c | block wait, Bench 64 B, BEST_EFFORT | **40.2** | 190.1 | 171.7 | RS2 |
| R2c | block wait, Bench 64 B, RELIABLE | **41.4** | 211.3 | 166.7 | RS2 |
| R3c | block wait, Array1k, BEST_EFFORT | **41.8** | 193.7 | 169.7 | RS2 |
| R4c | block wait, Array1k, RELIABLE | **43.1** | 214.9 | 171.6 | RS2 |
| R5c | poll wait 100 us, Bench, BEST_EFFORT | **206.7** | 245.5 | 241.1 | RS2 |
| R6c | poll wait 100 us, Bench, RELIABLE | **209.4** | 256.4 | 243.0 | RS2 |
| R7c | poll wait 100 us, Array1k, BEST_EFFORT | **212.8** | 253.1 | 241.7 | RS2 |
| R8c | poll wait 100 us, Array1k, RELIABLE | **210.9** | 263.3 | 244.1 | RS2 |
| | **CPU, ping + pong, us per round trip** | | | | |
| R9 | block, Bench RELIABLE | **54.1** | 255.1 | 147.4 | RS2 |
| R10 | block, Array1k RELIABLE | **56.3** | 258.7 | 154.4 | RS2 |
| | **Peak RSS, larger process, kB** | | | | |
| R11 | RTT, Bench BEST_EFFORT block | **14,700** | 27,168 | 16,136 | RS2 |
| R12 | RTT, Bench RELIABLE block | **14,736** | 27,184 | 16,140 | RS2 |
| R13 | throughput, Array1k RELIABLE | **16,536** | 35,972 | 17,152 | RS2 |
| | **Delivered msg/s, max rate** | | | | |
| R14 | Array1k BEST_EFFORT KEEP_LAST 1 | **252,441** | 5,040 | 70,165 | RS2 |
| R15 | Array4k BEST_EFFORT KEEP_LAST 1 | **133,876** | 5,691 | 64,258 | RS2 |
| R16 | Array1k RELIABLE KEEP_ALL | **342,075** | 2,581 | 60,976 | RS2 |
| R17 | Array4k RELIABLE KEEP_ALL | **243,688** | 16,967 | 46,379 | RS2 |
| | **CPU, pub + sub, us per delivered sample** | | | | |
| R18 | Array1k BEST_EFFORT | **7.84** | 527.79 | 33.35 | RS2 |
| R19 | Array4k BEST_EFFORT | **14.62** | 464.87 | 36.20 | RS2 |
| R20 | Array1k RELIABLE | **3.98** | 568.39 | 35.82 | RS2 |
| R21 | Array4k RELIABLE | **6.52** | 85.42 | 40.07 | RS2 |

- **The 31 cells not shown** (RTT p50 and p99, CPU and RSS of the other RTT cells, three RSS cells) are WIN too.
- **`RS2`, 2026-10-21, `69f394cc`, slot loans off**, one run for every row; 0 VOID, all 8 controls PASS. Against
  rmw_tickle's own previous figures: block RTT -10..-12% (the executor hold-over `58bd6b1a`), msg/s +57..+82%. FastDDS
  BEST_EFFORT msg/s spans 3,383-17,457 across reps (R14 median 5,040). R13 +536 kB: no single commit (`ru_maxrss` at
  exit, +-200..400 kB).

### Loaned messages (PC)

PC, rmw level (`LN`): copy, loan and in-ring loan arms read **NO DIFFERENCE** in every comparison.

## 2. Cross-host (two Pis over the rig's link)

| # | metric | TickLE | FastDDS | CycloneDDS | verdict | src |
|---|---|---:|---:|---:|:-:|---|
| | **[Latency from creation time](#latency-from-creation-time-2026-10-17), RTT p50 ms** | | | | | |
| 1c | P1 76 B | **0.211** | 0.346 | 0.312 | WIN | C |
| 3c | P2 1292 B | **0.237** | 0.378 | 0.328 | WIN | C |
| 5c | P1, +10 ms netem | 10.445 | 10.239 | 10.257 | ⚪ | C |
| 6ac | P3 1424 B | **0.241** | 0.391 | 0.337 | WIN | C |
| 6bc | P4 2800 B | **0.259** | 0.403 | 0.347 | WIN | C |
| | **RTT max (tail), send stamp, ms** | | | | | |
| 2 | P1 | **0.252** | 0.342 | 0.296 | WIN | A |
| 4 | P2 | **0.266** | 0.348 | 0.317 | WIN | A |
| 6 | +10 ms netem | **12.20** | 12.26 | 12.24 | WIN | A |
| | **Goodput, Mbps** | | | | | |
| 7 | RELIABLE, P1 | **111** | 24.0 | 50.7 | WIN | D |
| 8 | RELIABLE, P2 | **937** | 579 | 864 | WIN | D |
| 9 | RELIABLE, P3 | **943** | 407 | 721 | WIN | D |
| 10 | RELIABLE, P4 | **943** | 540 | 891 | WIN | D |
| 11 | BEST_EFFORT, P1, max rate | **115** | 28.8 | 62.1 | WIN | A |
| 11a | BEST_EFFORT, P2 | **938** | 575 | 906 | WIN | A |
| 11b | BEST_EFFORT, P3 | **943** ‡ | 560 | 654 | WIN | A |
| 11c | BEST_EFFORT, P4 | **944** ‡ | 902 | 937 | WIN | A |
| 12 | RELIABLE KEEP_LAST 64, P1 | **114** | 36.4 | 76.3 | WIN | D |
| 13 | RELIABLE, P1, 5% loss | **94.2** | 10.7 | 2.47 | WIN | D |
| 14 | RELIABLE, P4, 5% loss | **895** | ◊ (212) | 13.5 | WIN | D |
| 15 | RELIABLE, P1, 5% reorder | **100** | 29.3 | 56.5 | WIN | D |
| 16 | kept at 5% loss / unshaped, P1 | **84.9%** | 44.6% | 4.9% | WIN | D |
| 17 | kept at 5% loss / unshaped, P4 | **94.9%** | ◊ | 1.5% | WIN | D |
| | **CPU, cpu_s per Msample** | | | | | |
| 18 | throughput client, P1 | **5.6** | 26.1 | 7.7 | WIN | D |
| 19 | throughput server, P1 | **2.4** | 30.5 | 13.1 | WIN | D |
| 20 | throughput client, P2 | **6.6** | 21.0 | 8.8 | WIN | D |
| 21 | throughput server, P2 | **3.5** | 21.2 | 14.6 | WIN | D |
| 22 | throughput client, P4 | **12.7** | 45.0 | 14.3 | WIN | D |
| 23 | throughput server, P4 | **7.1** | 35.6 | 20.0 | WIN | D |
| 24 | latency, P1 | **34.3** | 102 | 52.9 | WIN | A |
| 25 | latency, P2 | **35.0** | 103 | 54.9 | WIN | A |
| 26 | throughput client, P1, 5% loss | **6.6** | 28.7 | 13.5 | WIN | D |
| 27 | throughput client, P4, 5% loss | **14.4** | ◊ | 42.4 | WIN | D |
| | **Peak RSS, KB** | | | | | |
| 28 | throughput client, P1 | **2,116** | 15,952 | 5,386 | WIN | D |
| 29 | throughput client, P2 | **2,406** | 15,120 | 6,398 | WIN | D |
| 30 | throughput client, P4 | **2,460** | 14,029 | 5,586 | WIN | D |
| 31 | latency client, P1 | **1,813** | 14,379 | 4,916 | WIN | A |
| 32 | throughput server, P1 | **2,117** | 15,249 | 6,789 | WIN | D |
| 33 | throughput server, P4 | **2,008** | 14,259 | 4,955 | WIN | D |
| 34 | throughput server, P4, 5% loss | **2,562** | ◊ | 6,849 | WIN | D |
| | **Wire bytes per sample** | | | | | |
| 35 | P1 | **138** | 326 | 183 | WIN | D |
| 36 | P2 | **1,355** | 1,503 | 1,397 | WIN | D |
| 37 | P3 | **1,487** | 1,866 | 1,585 | WIN | D |
| 38 | P4 | **2,920** | 3,461 | 2,950 | WIN | D |
| 39 | P1, 5% loss | **143** | 292 | 194 | WIN | D |
| 40 | P4, 5% loss | **3,019** | ◊ | 3,218 | WIN | D |
| 41 | framing, one datagram (row 35 - 76 B) | **62.0** | 250.0 | 107.0 | WIN | D |
| | **QoS mechanics** | | | | | |
| 42 | DURABILITY late join, durable / volatile | 20/20, 0/20 | 20/20 | 20/20 | ⚪ | S |
| 43 | HISTORY within depth 8: age at take, round trip p50 (us) | **200-201** | 304-317 | 281-282 | WIN | X2 |
| 44 | HISTORY beyond depth 8: age at take, round trip p50 (us); taken of 160 | **199-200; 108** | 302-312; 108 | 278-283; 108 | WIN | X2 |
| 45 | DEADLINE 50 ms detection | works | works | works | ⚪ | S |
| 46 | LIVELINESS lease 2.0 s, detection | 2000.1 ms | 1999.1 ms | 2000.1 ms | ⚪ | L |
| 47 | LIFESPAN 100 ms expiry | works | works | works | ⚪ | S, LS |

Rows 48c-75 are in [rmw layer](#rmw-layer). Send-stamp means (rows 1, 3, 5, 6a, 6b, 48-67) are diagnostics, in the
older text.

- **`D`, 2026-10-20, `d58873cf`** (after the QoS work): rows 7-10, 12-23, 26-30, 32-41; 12 reps, rotated order,
  unpinned, 0 VOID. A sender on CPU 0 (eth0's interrupt) reads low (TickLE P1 93.8 against 114.8 Mbps, 2 of 12 reps);
  the medians include both. FastDDS DELIVERY FAILED in c6 (one rep missed 34%), so rows 14, 17, 27, 34, 40 score
  CycloneDDS only. c6's retransmitted / sent is 0.167-0.175.
- **Corrected 2026-10-20, row 47:** TickLE's "works" came from a harness that could not fail (its server joined late,
  so "lost" counted samples sent before the join). Reshaped to stall and drop at take as the DDS twins; on the rig
  (`LS`) 45 / 70 / 95 lost at pause 1.0 / 1.5 / 2.0, every one expired, equal to CycloneDDS in every rep.
- **Re-scored 2026-10-19, rows 43-44:** they counted delivered samples; KEEP_LAST promises the newest, so they now read
  a sample's age at take, by round trip on the sender's clock (an echo over a plain UDP socket; control: that socket's
  own RTT, 195-199 us for all three).
- **Corrected 2026-10-20, row 44's count:** "147-148 of 160" (`X`) was when TickLE's Subscriber joined, not the depth.
  Re-measured with the reshaped server (`X2`, `6ddcb066`): all three take 108 of 160 (a TIE); age p50 WIN.
- **Corrected 2026-10-17:** rows 11-12 were send rates (FastDDS row 11 44.7 -> 28.8 Mbps); rows 1c-6bc replace a
  `4fca013b` run where TickLE lost 1c, 3c and 6bc (its ping left 111 us late; `596e9c9c`'s `timerfd` wait made it 11 us).

### Latency from creation time (2026-10-17)

R4 control: where nothing waits at the sender, creation and stamp differ only by the sender's timer wake `g`; it passed
in every cell. `C`: 100 round trips per rep; TickLE's `g` 11-12 us, the DDS clients' 58-61 us. Tails 2, 4, 6 are not
yet from creation time.

### rmw layer

`rclcpp` with one ping/pong pair; `RMW_IMPLEMENTATION` alone picks the rmw (checked in `/proc/PID/maps`). Block wait is
`spin()`; poll wait loops on `spin_some()` with a sleep at a random phase, scored by interquartile overlap.

RTT mean from creation, ms, rmw_tickle / FastDDS / CycloneDDS; WIN unless marked (DRAW or LOSE against CycloneDDS;
every cell is a WIN against FastDDS):

| wait | Bench 64 B BEST_EFFORT | Bench RELIABLE | Array1k BEST_EFFORT | Array1k RELIABLE | src |
|---|---|---|---|---|---|
| block | 48c **0.245** / 0.383 / 0.335 | 49c **0.246** / 0.398 / 0.325 | 50c **0.266** / 0.401 / 0.350 | 51c **0.268** / 0.411 / 0.339 | WH |
| busy poll | 52c **0.299** / 0.377 / 0.331 | 53c **0.301** / 0.389 / 0.325 | 54c **0.320** / 0.398 / 0.350 | 55c **0.320** / 0.413 / 0.334 | Jc |
| poll 50 us | 56c **0.348** / 0.413 / 0.370 | 57c **0.353** / 0.421 / 0.368 | 58c **0.373** / 0.427 / 0.388 | 59c 0.376 / 0.438 / 0.377 DRAW | Jc |
| poll 100 us | 60c **0.370** / 0.431 / 0.389 | 61c 0.377 / 0.444 / 0.378 DRAW | 62c **0.394** / 0.452 / 0.410 | 63c 0.401 / 0.465 / 0.396 LOSE | Jc |
| poll 200 us | 64c **0.424** / 0.470 / 0.437 | 65c 0.423 / 0.486 / 0.428 DRAW | 66c 0.450 / 0.492 / 0.446 DRAW | 67c 0.442 / 0.509 / 0.433 DRAW | Jc |

| # | metric, cell | rmw_tickle | FastDDS | CycloneDDS | verdict | src |
|---|---|---:|---:|---:|:-:|---|
| 68 | peak RSS ping, KB, Bench block BEST_EFFORT | **12,544** | 23,748 | 14,592 | WIN | W |
| 69 | peak RSS pong, KB, same | **13,216** | 23,632 | 14,532 | WIN | W |
| 70 | pong CPU per run, ms, same | **37.4** | 57.7 | 43.5 | WIN | W |
| 71 | pong CPU per run, ms, Bench block RELIABLE | **37.2** | 60.4 | 48.5 | WIN | W |
| 72 | delivered msg/s, KEEP_ALL max rate, Array1k, 0% loss | **90,850** | 30,919 | 84,446 | WIN | K |
| 73 | the same, Array1k, 5% loss | **74,129** | ✗ refused | 1,808 | WIN | Ke |
| 74 | the same, Array4k, 0% loss | 27,434 ‡ | 27,917 ‡ | 27,204 ‡ | DRAW | K |
| 75 | the same, Array4k, 5% loss | **26,897** | ✗ refused | 347 | WIN | Ke |

- **Rows 73 and 75, "refused":** FastDDS's KEEP_ALL `write()` timed out at its 100 ms bound in every run.
- **48c-51c re-measured 2026-10-21** (`WH`, `430ae86d`, 3 reps x 100 round trips, CONTROL PASS): 4-9 us below `Wc`;
  two sessions, not an A/B, so not attributed. 52c-67c from `29826912` (`Jc`, 7 poll reps); the 1 ns timer slack
  (`119d14bd`) had cut block wait 0.302 -> 0.250 ms and moved 59c, 61c WIN -> DRAW, 63c DRAW -> LOSE.
- **VOID(loss):** none of 494 reps; `ping_node` warms up before seq 1 since `d0650110`.
- **Corrected 2026-10-18:** 48c-67c replace the send-stamp rows 48-67 (`934f90de`). rmw ping-pong control (`Ctl`, not
  scored): RTT median 0.32 / 0.42 / 0.35 ms.

### rmw large messages (L4, cross-host)

apex `perf_test` across the link, 5 reps of 60 s. Letters: FastDDS as shipped / FastDDS 1472 / CycloneDDS (– not scored).

| cell | QoS, rate | delivered % | RTT med / p99 ms | CPU sub / pub ms/MB | RSS kB | delivered | latency | CPU sub | CPU pub | RSS | src |
|---|---|---:|---:|---:|---:|:-:|:-:|:-:|:-:|:-:|---|
| I1 Array1m | RELIABLE KL10, 30 Hz | 100 | **9.50** / 9.65 | 2.29 / 3.94 | 18,684 | D–D–D | W–W–W | D–W–W | D–W–W | W–W–W | L16, LR |
| I1L Array1m, 5% loss | RELIABLE KL10, 30 Hz | 100 | **9.66** / 12.23 | 4.17 / 3.65 | 18,792 | –D– | –W– | –W– | –W– | –W– | L16, LR |
| I1 Array1m | BEST_EFFORT KL5, 30 Hz | 100 | **9.48** / 9.65 | 2.20 / 3.89 | 17,724 | D–D–D | W–W–W | D–W–W | D–W–W | W–W–W | L15, LR |
| I4s Array4m | BEST_EFFORT KL5, 30 Hz | 95.5 of offered | **55.30** / UNBOUND | 1.40 / 3.60 | 30,952 | W–W–W | W–W–W | D–W–W | D–W–W | W–W–W | L15, LC, LR |
| I4 Array4m | RELIABLE KL10, 15 Hz | 100 | **36.79** / 36.91 | 2.21 / 3.69 | 30,656 | D–D–D | W–W–W | D–W–W | D–W–W | W–W–W | L15, LC, LR |
| I4 Array4m | BEST_EFFORT KL5, 15 Hz | 100 | **36.78** / 36.94 | 2.20 / 3.55 ² | 30,580 | D–D–D | W–W–W | L–W–W | W–W–W | W–W–W | L15, LC, HP, LR |

² `HP`, perf task-clock at `e00c1ddd` (FastDDS 2.11 / 3.65).

- **RTT (`LR`, 2026-10-19):** a round trip on the sender's clock, 1 or 4 MB out and an 8-byte reply back through the
  same rmw; 5 reps x 900 samples, 0 VOID in 160 runs. I1L: FastDDS as shipped answered nothing, CycloneDDS 2.7-4.1%
  (DELIVERY FAILED); FastDDS 1472 9.66 against 59.5 ms.
- **I4s note.** I4s offers more than the link carries. A DDS `publish()` of 4 MB blocks, so its publisher falls behind
  every tick; the send stamp hides that wait and creation time counts it. rmw_tickle does not block and drops at the
  sender (~84 a run). Delivered % is per offered tick; p99 is UNBOUND for every arm and not scored.
- **Corrected 2026-10-16:** I1L was a LOSE on incomplete delivery (`f5fcda06`, 2 samples in 1 run); first-n3 fixed it.
- **Corrected 2026-10-17:** publisher CPU is per MB delivered; I4s CPU pub W–W–W -> D–W–W.
- **2026-10-18, I4 BE CPU pub L -> W against FastDDS** (`HP`): publisher huge pages (`e00c1ddd`) 3.712 -> 3.553 ms/MB
  (FastDDS 3.650).

### Large samples step B, same host (rig, `SB2`)

Step B (one copy into the publisher's large region, a descriptor to each reader) against step A (fragments through the
ring), one build, round trip on the sender's clock, 5 reps paired; control (8-byte Ack cells) held. Every B2 rule PASS:

| cell | CPU per sample, A -> B | RTT p50, A -> B |
|---|---:|---:|
| 1 MiB RELIABLE | 2,406 -> **752** us | 1.390 -> **0.615** ms |
| 1 MiB BEST_EFFORT | | 1.415 -> **0.569** ms |
| 4 MiB RELIABLE | 9,702 -> **2,779** us | 5.815 -> **2.558** ms |
| 4 MiB BEST_EFFORT | | 5.751 -> **2.395** ms |

Against FastDDS and CycloneDDS: RTT, CPU and RSS WIN in the RELIABLE cells; both DELIVERY FAILED in the BEST_EFFORT
cells (97.4-99.4% delivered).

### Hybrid transport (large samples), rig

AUTO against TickLE's own forced MTU mode, not counted (`HY`, Array1m RELIABLE): AUTO delivered 100% at 0.01-1% loss;
wire bytes WIN at 0.01% and 0.1%, LOSE at 1% (+0.46%); p99 LOSE at 0.01% and 0.1% (9.54 against 9.42 ms), DRAW at 1%.

### Measurement debt closed 2026-10-20 (`D2`)

- **DATA_FRAG at 4 fragments, 5% loss** (TickLE only): 620 Mbps, 8 reps (604-631), against 527-536 at `3d1ffeeb`;
  4.06 datagrams per sample.
- **Discovery join (M3)**, PC netns, N=8: median 2.2 ms at E=4, 2.0 ms at E=32. PASS (bound: parent + 5 ms).

### No matched reader sends nothing (rig, `NS`)

With no matched reader nothing goes on the wire: writer CPU per sample -69% (p1 1 kHz), -94% (1 MiB 30 Hz). Cost: a
new reader's first sample arrives ~2 ms later at p1.

### zenoh-pico and rmw_zenoh (reference, not scored)

**zenoh-pico 1.10.2** (release tag, commit 6a881c21, pinned in `examples/perf_hil/zenohpico/build.sh` since `fdfc065e`) on the rig,
2026-10-28, in the same campaign and the same rotated order as the scored columns (`ZF`). Never scored: no WIN/DRAW/LOSE,
no count. Transport: BEST_EFFORT over **UDP** (zenoh-pico's multicast session), RELIABLE over **TCP** (†), the only
configuration where its reliability is real; its UDP RELIABLE has no retransmission (a `@TODO` in 1.10.2's
`_z_unicast_handle_frame`). Median of 3 reps; a cell with fewer than 3 usable reps is `VOID`. Goodput is complete
samples a second at the subscriber; BEST_EFFORT throughput runs at max rate, RELIABLE at 10 kHz offered (`-i 0.0001`) unless marked max. Drift control (c1
repeated last) moved every framework less than its rep spread. Array1m is not run: zenoh-pico's default
`FRAG_MAX_SIZE` is 4096. rmw_zenoh is not in this round.

Throughput, samples/s (delivered %):

| cell | TickLE | CycloneDDS | Fast DDS | zenoh-pico |
|---|---:|---:|---:|---:|
| BEST_EFFORT P1 N0 | 198,696 (100.0) | 100,095 (89.2) | 62,452 (83.0) | 87,370 (100.0) |
| BEST_EFFORT P2 N0 | 90,720 (100.0) | 87,421 (99.2) | 53,761 (82.9) | 83,396 (100.0) |
| BEST_EFFORT P3 N0 | 82,791 (100.0) | 57,280 (79.1) | 42,895 (96.6) | 71,756 (100.0) |
| BEST_EFFORT P4 N0 | 42,131 (100.0) | 41,799 (99.8) | 40,119 (98.2) | 36,942 (100.0) |
| RELIABLE P1 N0 | 9,389 (100.0) | 6,001 (100.0) | 5,522 (100.0) | 6,001 (100.0) † |
| RELIABLE P2 N0 | 9,400 (100.0) | 6,000 (100.0) | 5,500 (100.0) | 6,000 (100.0) † |
| RELIABLE P3 N0 | 9,400 (100.0) | 5,999 (100.0) | 5,440 (100.0) | 6,000 (100.0) † |
| RELIABLE P4 N0 | 9,403 (100.0) | 5,997 (100.0) | 5,252 (100.0) | 5,809 (100.0) † |
| RELIABLE P1 N0 max | 191,319 (100.0) | 81,094 (100.0) | 24,608 (100.0) | died 3/3 † |
| RELIABLE P4 N0 max | 42,118 (100.0) | 39,770 (100.0) | 33,029 (100.0) | died 3/3 † |
| BEST_EFFORT P1 0.1% | 163,115 (99.9) | 102,140 (95.6) | 53,633 (76.1) | 84,117 (99.9) |
| BEST_EFFORT P4 0.1% | 42,087 (99.8) | 41,528 (99.0) | 40,344 (98.7) | 39,378 (99.7) |
| RELIABLE P1 0.1% | 9,388 (100.0) | 6,002 (100.0) | 5,511 (100.0) | 6,000 (100.0) † |
| RELIABLE P4 0.1% | 9,403 (100.0) | 5,904 (100.0) | 5,228 (100.0) | 5,672 (100.0) † |
| BEST_EFFORT P1 1% | 192,318 (99.0) | 101,831 (97.3) | 51,648 (71.2) | 84,609 (99.0) |
| BEST_EFFORT P4 1% | 41,711 (98.0) | 41,331 (97.7) | 39,804 (96.5) | 39,107 (97.0) |
| RELIABLE P1 1% | 9,398 (100.0) | 5,575 (100.0) | 5,497 (100.0) | 6,028 (100.0) † |
| RELIABLE P4 1% | 9,401 (100.0) | 3,848 (100.0) | VOID | died 2/3 † |
| BEST_EFFORT P1 5% | 186,900 (95.0) | 102,317 (93.9) | 47,629 (73.7) | 81,284 (95.0) |
| BEST_EFFORT P4 5% | 40,021 (90.2) | VOID | VOID | 32,211 (86.1) |
| RELIABLE P1 5% | 9,385 (100.0) | 2,247 (100.0) | 5,499 (100.0) | died 2/3 † |
| RELIABLE P4 5% | 9,393 (100.0) | 560 (100.0) | VOID | died 3/3 † |

Latency, round trip from creation, p50 / p99 ms (all delivered 100% unless noted; the BEST_EFFORT rows are a follow-up run,
2026-10-29, `16614bda`, all 24 reps ok and every one reporting `reliability=best_effort`):

| cell | TickLE | CycloneDDS | Fast DDS | zenoh-pico |
|---|---:|---:|---:|---:|
| RELIABLE P1 N0 | 0.200 / 0.241 | 0.253 / 0.279 | 0.282 / 0.316 | 0.218 / 0.235 † |
| RELIABLE P2 N0 | 0.225 / 0.266 | 0.268 / 0.302 | 0.307 / 0.359 | 0.246 / 0.269 † |
| RELIABLE P3 N0 | 0.229 / 0.274 | 0.282 / 0.321 | 0.333 / 0.377 | 0.249 / 0.266 † |
| RELIABLE P4 N0 | 0.244 / 0.281 | 0.292 / 0.339 | 0.348 / 0.392 | 0.410 / 0.426 † |
| BEST_EFFORT P1 N0 | 0.200 / 0.234 | 0.239 / 0.277 | 0.271 / 0.307 | 0.218 / 0.244 |
| BEST_EFFORT P4 N0 | 0.242 / 0.285 | 0.287 / 0.318 | 0.315 / 0.385 | 0.266 / 0.299 |
| RELIABLE P1 0.1% | 0.201 / 0.240 | 0.251 / 0.290 | VOID | 0.218 / 0.235 † |
| RELIABLE P4 0.1% | 0.251 / 0.290 | 0.293 / 0.363 | VOID | 0.415 / 0.435 † |
| RELIABLE P1 1% | 0.201 / 250.4 | 0.250 / 0.284 | VOID | 0.220 / 203.9 † |
| RELIABLE P4 1% | 0.243 / 250.4 | 0.291 / 100.9 | VOID | 0.411 / 4.2 † |
| RELIABLE P1 5% | 0.203 / 250.4 | 0.253 / 100.6 | VOID | 0.220 / 208.9 † |
| RELIABLE P4 5% | 0.249 / 250.5 | 0.293 / 200.8 | 0.347 / 258.3 (50%) | 0.410 / 208.8 † |

CPU, client + server per delivered sample (throughput) or round trip (latency), us, N0:

| cell | TickLE | CycloneDDS | Fast DDS | zenoh-pico |
|---|---:|---:|---:|---:|
| T BEST_EFFORT P1 | 7.31 | 30.20 | 38.06 | 20.02 |
| T BEST_EFFORT P2 | 9.38 | 30.07 | 41.09 | 20.93 |
| T BEST_EFFORT P3 | 9.67 | 46.46 | 46.71 | 23.04 |
| T BEST_EFFORT P4 | 18.22 | 40.88 | 44.22 | 45.75 |
| T RELIABLE P1 | 23.72 | 43.35 | 74.86 | 37.00 |
| T RELIABLE P2 | 24.41 | 45.66 | 76.30 | 34.69 |
| T RELIABLE P3 | 24.51 | 51.31 | 81.15 | 34.19 |
| T RELIABLE P4 | 34.47 | 52.32 | 88.68 | 54.60 |
| L RELIABLE P1 | 29.1 | 52.2 | 103.1 | 88.9 |
| L RELIABLE P2 | 31.1 | 54.4 | 104.7 | 97.6 |
| L RELIABLE P3 | 31.2 | 60.8 | 111.3 | 97.2 |
| L RELIABLE P4 | 41.6 | 62.0 | 118.8 | 154.4 |
| T RELIABLE P1 max | 7.58 | 21.47 | 61.46 | - |
| T RELIABLE P4 max | 19.70 | 34.24 | 57.45 | - |
| L BEST_EFFORT P1 | 29.3 | 49.0 | 64.4 | 90.6 |
| L BEST_EFFORT P4 | 40.6 | 58.0 | 73.6 | 152.9 |

- **zenoh-pico's TCP session drops.** RELIABLE at max rate died in every rep at P1 (3/3, after about 2.1 million
  samples each) and P4 (3/3), and under loss at P4 1% (2/3), P1 5% (2/3) and P4 5% (3/3): the subscriber stops
  receiving while the publisher keeps reporting successful puts. At 10 kHz with no loss it survived every rep. The same
  shape reproduces off the rig on a PC veth (`zenoh_tcp_disconnect_repro.sh`: 15/15 survived at 1-10 kHz with no loss;
  died 5/9 at max rate, 4/4 at max rate with 1% loss, 2/2 at 10 kHz with 5% loss), with the subscriber logging
  `Dropping peer due to processing error`. The cause is not investigated; it is expected from zenoh-pico's internal
  structure.
- Where it completes, zenoh-pico delivers every BEST_EFFORT sample at N0 (the DDS pair lose 0.2-21%), at 44-92% of
  TickLE's goodput. Its RELIABLE latency p50 at P1-P3 is within 0.025 ms of TickLE's, with a p99 just below TickLE's at
  P1 and P3; at P4 it is 0.41 ms against TickLE's 0.24. Its CPU per sample or round trip is 1.4-3.8 times TickLE's.
- Under 1-5% loss the RELIABLE latency p99 is a repair wait: TickLE 250 ms in every cell, zenoh-pico about 200 ms (4.2
  ms at P4 1%), CycloneDDS 0.28-201 ms.
- The September figures (1.10.1, pinned, from zenoh-pico's own sessions) are at `git show 88e73b56:docs/RESULTS.md`.
- **rmw_zenoh** (`rmw_zenoh_cpp` 0.2.9 over TCP through its router, jazzy; reference, older): RTT mean from creation, block
  wait, 48c-51c 0.449 / 0.445 / 0.686 / 0.682 ms (`Wc`, `29826912`); rows 68-71 70,072 / 70,484 KB and 91.8 / 94.1 ms
  (`W`, `934f90de`). It accepts DEADLINE and LIVELINESS but refuses their events (`UnsupportedEventTypeError`, rows
  45-46).

## 3. Sources

Raw files in `~/rig_results_safe/`, or `examples/perf_hil/results/` for `results/`; harnesses in
`examples/perf_hil/experiments/`. All frameworks of a row come from one session.

| code | harness | build | date | raw file |
|---|---|---|---|---|
| A | `fair_crosshost_remeasure.sh`, `goodput_rescore.py` | `09a0437d` | 2026-10-08 | `fair_crosshost_09a0437d_20261008-112506.A_free.txt` |
| T | the same, FastDDS 1472 (rows 14, 17, 27, 34, 40: `3ae721aa`) | `09a0437d` | 2026-10-08 | `...112506.T_free.txt`, `fair_crosshost_3ae721aa_T6.T_free.txt` |
| C | `campaign_sweep.sh`, `creation_latency_summary.py --rtt` | `596e9c9c` | 2026-10-17 | `creation_latency_core_20261017-204550.txt` |
| D | `debt_crosshost_remeasure.sh` (12 reps, rotated, unpinned) | `d58873cf` | 2026-10-20 | `debt_crosshost_d58873cf_20261020-011033.{A,T}.txt` |
| D2 | `debt2_remeasure.sh`, `debt2_read.py` | `df6fbc2c` | 2026-10-20 | `debt2_df6fbc2c_20261020-030104.*` |
| S | `comparison_resweep.sh` | `659013e9` | 2026-09-24 | |
| L | `liveliness_l2.sh` | `0f220ba0` | 2026-09-27 | `results/liveliness_l2e_2026-09-27.txt` |
| LS | `rig_lifespan_reshaped.sh` | `3ae5f34f` | 2026-10-20 | `lifespan_reshaped_3ae5f34f_20261020-035439.txt` |
| X, X2 | `rig_queue_keep_last_freshness_rt.sh`, `freshness_rt_summary.py` (X2: reshaped server) | `92059567`, `6ddcb066` | 2026-10-19, -20 | `keep_last_freshness_rt_{92059567_20261019-132519,6ddcb066_20261020-082304}.*` |
| W | rmw block wait | `934f90de` | 2026-09-30 | `results/rmw_4way_block_934f90de_2026-09-30.txt` |
| Wc, Jc | `rmw_crosshost_rtt.sh`, `rmw_crosshost_creation.py` | `29826912` | 2026-10-18 | `creation_rtt_rmw{W,J}_29826912_20261018-111338.*` |
| WH, KH | `rmw_holdover_rig.sh` (KH: `rmw_pcap_split.py`, capture + `sysstamp`) | `430ae86d` | 2026-10-21 | `holdover_rmw{W,K}_430ae86d_20261021-185529.*` |
| KH2 | `rig_queue_s1_kh.sh` part KH, `s1_kh_rig_read.py --kh` | `132548dd` | 2026-10-23 | `s1kh/132548dd_20261022-230208/kh_reading.txt` |
| KH2B | `kh2_rig_ab.sh`, `kh2_pong_calls.py` | `e9efea98` (P), `b72eab0c` (B) | 2026-10-24 | `kh2ab_20261024-055604.*` |
| K, Ke | `rmw_keepall_rig.sh` (Ke: equal bounds) | `ae724688`, `29dff630` | 2026-10-06, -08 | `rmw_keepall_rig_O2_20261006-123017.txt`, `rmw_keepall_equal_main_29dff630_20261008-134901.*` |
| Ctl | perf_test ping-pong | `4fca013b` | 2026-10-17 | `creation_latency_ctl_20261017-094944.*` |
| SB, SB9 | `samehost_bundle_rig.sh` (SB9: S9c alone) | `60f49f6a`, `0117126a` | 2026-10-19 | `samehost_bundle_{60f49f6a_20261019-190222,0117126a_20261019-222752}.*` |
| SF, SP, SC, SC0 | `fair_samehost_remeasure.sh` and readers (older same-host figures) | `e521bbba`, `228da18d`, `2579e822`, `596e9c9c` | 2026-10-09 .. -18 | `fair_samehost_*`, `creation_rtt_samehost_*` |
| QB, QB2 | `qos_be_ab.sh`, `qos_be_ab.py` (TickLE only) | `93ec2b3b`, `d6a007dd` | 2026-10-19 | `ab_samehost_qosbe_20261019-{210053,223805}.*` |
| SE | `s6_transport_cells.sh` | `e17b4e6f` | 2026-10-04 | `p4_shm_headtohead_e17b4e6f.txt` |
| MX | `mixed_delivery.sh`; CycloneDDS `mixed_delivery_campaign.sh` (`e4e090cd`) | `7f127d56` | 2026-10-05, -17 | `mixed_4e49ed43_20261017-152135.*` |
| RS, RSc, RS2 | `rmw_samehost.sh`, `rmw_samehost_summary.py` (RS2: rotated) | `06dd78d8`, `29826912`, `69f394cc` | 2026-10-09 .. -21 | `rmw_samehost_69f394cc_20261021-134220.*` |
| LN | `rmw_loan_bench.sh` (PC) | `ab/lending` + `f837ae82` | 2026-10-08 | `~/rmw_loans_ws/bench3/` |
| L15, L16 | `rmw_keepall_rig.sh`, `largemsg_rig_summary.py` | `f5fcda06`, `dde87857` | 2026-10-15, -16 | `l4main2_*_20261015-094605.txt`, `l4main3_i1rel_20261016-065517.*` |
| LR | `l4_rtt_rig.sh`, `l4_rtt_read.py` | `3583f0d1` | 2026-10-19 | `l4_rtt_3583f0d1_20261019-161849.*` |
| LC | the same, `CREATION_TRACE=1` | `4fca013b` | 2026-10-17 | `creation_latency_{i4s,i4be,i4rel}_20261017-094944.*` |
| HP | `pub_hugepage_ab.sh` | `e00c1ddd` | 2026-10-18 | `pub_hugepage_rig_20261018-150541.read.txt` |
| SB2 | `stepb_rtt_rig.sh`, `stepb_rtt_read.py` | `28fd075e` | 2026-10-20 | `stepb_rtt_28fd075e_20261020-181744.*` |
| HY | hybrid arms | d8980f9b (ab/hybrid-land) | 2026-10-12 | `hybridLand_s2_loss_20261012-021743.*` |
| NS | `nosend_benefit_rig.sh` | `b265e86f` vs branch | 2026-10-16 | `nosend_benefit/20261016-020518/reading.txt` |
| ZF | `zenoh_fair_queue.sh`, `zenoh_fair_be_latency_queue.sh`, `zenoh_fair_read.py` (reference column; zenoh-pico 1.10.2) | `1998d6fc` / `16614bda` | 2026-10-28 | `~/zenoh_fair_results/zenoh_fair_20261028-203558.txt.zenoh_fair`, `zenoh_fair_be_latency_20261028-235332.*` |

**Versions:** CycloneDDS 11.0.1 (iceoryx 2.0.5) and Fast DDS 2.14.6 native; jazzy's rmws (CycloneDDS 0.10.5, Fast DDS
2.14.6). Vendors are distribution packages (`-O2`); TickLE `-O2 -DNDEBUG`. Open work: [ROADMAP.md](ROADMAP.md).

## 4. Investigations (PC netns and rig A/Bs)

TickLE against itself: no vendor, not scored. PC netns runs use the WB harness (`wifi_burst_loss_netns.sh`, three
namespaces on a bridge, netem with Gilbert-Elliott loss `geL bB` = L% average, mean burst B; `tv` = a time-varying
schedule; `bc` = broadcast loss). A rig check is core gate v2 (88 rows) plus `rmw_keepall_rig.sh` Array1m 0/0.1/1% and
Array4m 0%, arms pre / head / aa (aa = head's own library again). Every reading rule was committed before its run;
each code's full reading is in the pre-shortening text (top of this file).

| code | finding | build | date | data |
|---|---|---|---|---|
| WB | Wi-Fi-like loss baseline, ETHERNET profile. RELIABLE 100 B delivered 98.3-100%, one-way p99 6-94 ms; R2, R5 (false peer deaths only in pairs with no data), R6, R7 FAIL. **Corrected 2026-10-23 (`WBS`):** the 1 MiB repair storm was not netem's queue but a reliable HEARTBEAT riding a batched summary broadcast; fixed in core (`heartbeat_unicast_count()`), pinned control parent 7 of 20 stormed, fix 0 of 20 | `9c503bc1`, `25dd0fb0` | 2026-10-22, -23 | `wifi_baseline/`, `large_storm/` |
| WW | WIFI profile's discovery: false peer deaths 81 -> **0**, joins PASS on both, wire bytes 169 -> 171 a sample | `ca540c2c` | 2026-10-23 | `wifi_live/` |
| WR | WIFI repair timing (Karn's rule after a first timed recovery): resends per lost datagram 2.2-2.9 -> 0.93-1.07; `tv` copies after delivery 12.7% -> 2.5%; false peer deaths 77 -> 0. R4 FAIL on both at ge10b4 (reverse bytes 0.25%: a timer value, no wire lift). Instructions per sample equal | ab/wifi-repair | 2026-10-23 | `wifi_repair/final2_04be_*` |
| R4K | Not landed. R4's excess at ge10b4 is the reader's retry interval (37 ms on a 6.9 ms RTT). Karn's rule for large writers too (K) cut p50 100.8-104.1 -> 74.2-74.7 ms, only at the limit; K's ge5b2 reps at ~2x resends recur | `b434f649`, `1a7b5376` | 2026-10-25 | `~/r4_results/` |
| K5 | Not landed. K's 2x reps: a seed probe faster than any repair (its unit named before), so the interval locks low. Floor fixes stop it (clamp 0/80 against 5/80, p 0.03) but lose K's ge5b2 tail (p99 247 against 177-193 ms). Real fix: the repair echoes its request's serial, a wire change, parked | `06d23f21` | 2026-10-26 | `~/k5_results/` |
| WB2 | Wi-Fi baseline again on main before the wireless stage's wire changes, ETHERNET and WIFI profiles, 3 reps (rel_large with `TT_UDP_OFFLOAD=0`). WIFI: R1, R3, R6 PASS; R4 ge10b4 rel_large p50 57.79 ms against its 74.24 bound (FAILED in `WR` / `R4K`), reverse bytes 0.24% -> no range NACK lift; R2 ge5b2 43.03 against 42.95 ms, then 5 repetitions of that cell all PASS (39.20-42.26 against 43.10-43.20; pre-registered NO_LIFT) -> no FEC lift; R5 one false death (an idle node: netem counts a burst in its few packets, seconds of silence); R7 3.7%. ETHERNET as before (R4 ge10b4 121.3 ms, R5, R7 FAIL) | `200eefc6` | 2026-11-02 | `~/rig_results_safe/wifi_baseline/m1_200eefc6_20261101-2345/*_merged/`, `m2a_200eefc6_20261102-0206/` |
| KR | K re-checked on main before the wireless stage's wire changes (the repair echoing its request serial, which only K's 2x-resend reps needed): WIFI rel_large, 20 reps, main / main again (A/A) / main+K. `NO_GAIN`: no lossy arm has K beyond 2 SE of both main trees (p50 differences < 1 ms; K's p99 lowest but inside the A/A's own spread, which reaches 35 ms at ge5b4); 2x-resend reps 0/20 in every tree; R4 PASS on all three. K and W1 are dropped: the wireless stage lands no wire change on netem evidence (the user, 2026-11-02) | `200eefc6`; K and its harness on branch `ab/k-recheck` (local) | 2026-11-02 | `~/rig_results_safe/k_recheck/k_recheck_20261102-153727/` |
| LRF | HEARTBEAT fix's follow-ups. (b) not shown. (c) `request_ack` sent batched broadcast-only content to its peers: real, rare; fixed, landed 2026-10-24 (rig gate PASS 0/88). (a) large-sample repair storm on ETHERNET at 1%: one rep of 3 resent 251,028 units; fixed by `LRO` | ab/large-repair-followups(-c) | 2026-10-23, -24 | `large_repair/` |
| LRO | Large-sample resend order: a resent unit goes again only once shown lost or a repair timeout passed. Sim queued path 259,042 -> 9,541 resent; netns 0.1% storms 3 of 11 -> 0 of 12. Cost: ge1b1 median rep p99 11.0 -> 17.2 ms (see `LRT`) | P `896d4a29` | 2026-10-24 | `large_repair/ab_order_*` |
| LRT | RACK's time rule for the order's tail: ge1b1 p99 19.6 -> 14.1 ms (0.66 of the cost back). Rig, 12 reps (`LRTR`): tail against main +0.4-0.8 ms at 1%; landed on the user's call | `53ed4e1f` (base), `d6231dd4` (tail), main `36700555` | 2026-10-24 | `large_repair/ab_tail_ed46*`, `hmr_1m_20261024-192010.txt` |
| TVS | Wi-Fi `tv` storms (2 of 80 reps, up to 845,268 resent) came from the order's timeout timing units an ACKNACK left out (srtt ~40 ms -> under 128 us). Fix: never time them. Collapsed-timeout reps 25/60 -> 0/30 (p 4.5e-6); rig PASS 0/88, p99 equal. Landed | core `8d0d2eed`; rig A `b434f649`, B `5b7c09e7` | 2026-10-26 | `~/storm_results/` |
| RLC | The reader's retry estimate collapses on main ~1 rep in 60 (Wi-Fi 1 MiB) and ~1 in 12 (ETHERNET amp): an ambiguous seed of 3-90 us locks the interval for 2-9 s. No loss; 2-3x resends and duplicates | main `81daa880` | 2026-10-26 | `~/rlc_results/` |
| RLF | Least-transit floor on the reader's path samples: COLLAPSE 22/840 -> **0/840** (p 2e-7), resends -1..-15%, duplicates -9..-46%. One WORSE row: `tv` median rep p50 68.5 -> 74.3 ms (ge5b4 p99 256 -> 274, within band). Rig PASS. Landed 2026-10-27 on the user's call | main `a5b52eee`; rig `fc5fb79b` / `dc4fa180` | 2026-10-26, -27 | `~/rlf_results/` |
| EWS | ETHERNET amp writer storm, 30 of 2,400 traced reps, load-driven: one ACKNACK folds ~250 Karn samples into srtt, the timeout is a bare 2 x srtt, and a whole lost sample (722 units, a 9.5 ms batch) outlasts it; then every ACKNACK re-releases every unit. Forced: timeout pinned 1.5 ms stormed 10/20, with a per-unit back-off 0/20 (p 0.0002) | census `2b482592`, force `231f10bd` | 2026-10-26 | `~/ews_results/` |
| EWF | The repair timeout runs from the later of the resend and the reader's last progress (G): forced loop 10/20 -> 0/20, no row WORSE. Partial: a stall with no progress still storms. Rig PASS; its Array1m 1% p99 +0.54 ms on head-built arms was noise: a 12-rep recheck (B5, 2026-10-28) gave median p99 pre 10.23, G 10.12, A/A 9.99 ms, no cost by the registered rule (G - pre <= 0.2 ms). Landed 2026-10-27 | `3bd2acec`; rig `b61e2302` / `45129b71` | 2026-10-27, -28 | `~/ewf_results/`, `~/rig_results_safe/gcost_1m_20261028-195231.txt` |
| EWB | The timeout doubles per resend with no progress between (at most x64). Stall cell storms 14/20 -> 2/20 (none through the timeout), delivery 92.6 -> 99.8%, p99 195 -> 137 ms; natural amp 7/1,440 -> 0/720 (UNDECIDED). One WORSE row (R4 ge10b4 delivered 98.25%, one rep of 8); 32-rep follow-up UNDECIDED. Corrected 2026-10-29: that rep (129/150) had a 14,527-datagram send deficit from the emulator's ARP outage (C8), not EWB's back-off. PC 1% p99 add-on VOID. Rig PASS; landed on the user's call | `102ec895`; rig pre `3e353df1` | 2026-10-27 | `~/ews_stall_results/` |
| HMA | Hybrid IP-run mode at 1% was a latched p (re-announced only on a factor of 2, and the n = 1 / 2 boundary 0.886% is inside 1%'s band). Fix: re-announce when n* moves. Rig (`HMAR`): IP-run reps 5/12 -> 0/24 (p 0.002); median p99 +0.22 ms | pre `7694bc87`, fix `3f0cf05e` | 2026-10-25 | `haa_1m_20261025-002405.txt` |
| HFN | Runs of 45 at 1%: a stale forget announced "none seen", the runs filled the reader's IP reassembly memory, and the writer's rule (e) went to MTU for 60 s (4 of 16 reps) | `0f33a562` | 2026-10-25 | `hyb_forget/mech1/` |
| HSF | No estimate after a stale forget (options (a) + (e)): chain 14/79 -> 0/79. Registered FAIL on CPU at 1% (sub +7.6-8.9%, pub +15.7-18.1%), mostly main's chain itself; rig CPU equal, PASS. Landed 2026-10-27 on the overall judgement | M `fc5fb79b`, F `4244d84e` | 2026-10-27 | `~/hsf_results/` |
| SRS | Reassembly slots per Subscriber. Run 3 (`911c7c3c`) INCONCLUSIVE, nothing WORSE; beside 8 no-buffer RELIABLE streams at 5% loss, RELIABLE delivery 80.4 -> 100%, p99 182 -> 36 ms, CPU -10%. Runs 1-2 FAILED on a sample ahead left in a spent own slot; fixed by the oldest unpinned pool slot. Rig PASS (8/88 listed, +0.08-0.45% user instructions a sample). Landed 2026-10-28 `d57eb469`. BEST_EFFORT re-measured with a fresh netns per run (`srs_be_ab`, 8 reps, M = landed SRS reverted): UNDECIDED in all 6 cells, point estimates +1.2..+5.7 points in 5 of 6 inside A/A floors of 7-13 (deciding ~5 points needs 3-7x the reps); RELIABLE n12_l5 delivery 33.6 -> 100%, p99 -89%, CPU -40% | M `149a281f`; B6 M ab/b6-no-srs, F `e6b23b63` | 2026-10-27, -28 | `~/sub_reasm_results/`, `/home/semih/b46_results/srs_be/` |
| HRW | The hybrid reader's writer table: 8 entries recycled every sample with 9+ fragmenting writers. 16 entries, least-recent replaced: run 2 INCONCLUSIVE, nothing WORSE; BEST_EFFORT delivery 8 streams 5% 9.1 -> 12.5%, 12 streams 1% 38.4 -> 55.3%. Rig PASS (2/88 listed, +0.23%). Landed | M `2ae7b83d`, F `96a2b507` (after the rebase) | 2026-10-28 | `~/hybrid_rx_results/` |
| B4F | A no-buffer RELIABLE reader went silent: a datagram placed or dropped past its watermark without being recorded raised no gap, and the writer's steady publishing held its idle HEARTBEAT back, so the stream stalled until the next announce (startup: seq 1 refused before the writer was tracked; mid-run: runs lost to IP reassembly memory). Probe on main: 6 stalls in 600 streams. Fix: such a datagram counts as announced and arms the retry, as a declined DATA does. PC probe n8_l5 stalls 3/20 -> 0/20, streams with loss 8/160 -> 0/160. Rig PASS (2/88 listed: server user insn c4 +0.05%, c15 +0.36%); Array1m 1% p99 pre 9.79, head 10.02 ms; Array4m 36.67 / 36.68 ms; delivery 100% everywhere. Landed | `391f8360`; rig `088f88c3` | 2026-10-28, -29 | `/home/semih/b46_results/`, `~/rig_results_safe/b4_{1m,4m}_20261029-020332.txt` |
| RLC2 | The reader's retry estimate after RLF, census as `RLC` on main `088f88c3`: COLLAPSE 0 and SEVERE 0 in all five cells (60 / 150 reps each; `RLC` had 5, 1, 5, 2, 2); the estimate fell under SHORT in 0 of 480 traced reps (`RLC`: 111 of 473). The PC was quieter than in `RLC` (load median 0.45). Closed | `088f88c3` | 2026-10-29 | `~/rlc_results/rlc2*` |
| C8 | A reader the writer first heard after its 8th publish lost the samples the writer still held: the match HEARTBEAT counted down per publish whether or not the reader had acknowledged. Fix: the last match HEARTBEAT stays until the reader's ack passes the match point. Wi-Fi outage A/B: recovered within KEEP_LAST 16/16 vs 0/16. Rig PASS 0/88 (2 listed: c17 p4 user insn client +0.84%, server +0.79%); Array1m delivery 100%, p99 0/0.1/1% head 9.38/9.44/9.92 vs pre 9.37/9.46/10.15 ms; Array4m 36.62 vs 36.69 ms. Landed on the user's call | core `f8200f15`; rig A `27789ad4`, B branch `ab/c8-fix` | 2026-10-29 | `/home/semih/c8_results/`, `~/rig_results_safe/c8_{1m,4m}_20261029-083434.txt` |
| C12 | The ping side received 100 of 101 echoes by epoll + `recvfrom()`, not the ring: the ring owner's idle waits reset the streak that moves the ring. Fix: the streak counts datagrams read from the data socket. KH2 rig A/B (`experiments/c12/c12ring_read.py`, rules before the run), ring receives 1 -> 99 a rep: TickLE ping tap -> receive p50 15.45 -> 12.37 us (-3.08; every B rep below every P), controls Cyclone +0.31, Fast DDS +0.26 us; PASS. First run 15.63 -> 12.35 us, NOT COMPARABLE (Fast DDS moved -0.57). Pong +0.72 / -1.13 / +0.28 us. Core gate v2 PASS (13/88 listed: user insn +0.12..+0.33%). Landed on the user's call | B `b9439f3d`, P `4a7a4beb` | 2026-10-29 | `~/rig_results_safe/kh2ab_*_20261029-{151908,174403}*` |
| C12I | The idle receive cost, not fixed: after ~100 ms with no datagram, TickLE's pong pays ~1.4 us more tap -> receive than CycloneDDS, E = d50(TickLE) - d50(CycloneDDS) +1.35..+1.54 us over six unpinned 13-rep Pi runs (d50 = no wake - a wake 50 ms ahead; a recent datagram removes it). Ruled out: io_uring ring, timer slack, the timed wait, UDP checksum 0, the GRO probe, the deadline timerfd, migration, simple core coldness; a sampler spreads it over the whole kernel receive path (DIFFUSE, no group 25%). The poll thread receiving (`RMW_TICKLE_EXECUTOR_POLL=0`) takes E to +0.11 us but costs the hand-off: pong turnaround 37.5 -> 43.7 us, RTT p50 251.4 -> 264.1 us in the same idle cell. Executor receive stays the default (the user, 2026-11-01) | `b6f0c635`, `224911cf` | 2026-10-31 | `~/rig_results_safe/c12s{3,4,5,6}_*`, `c12rx_*` |
| C7SL | Slow-reader repair bursts (C7): a pending large repair's slot was freed only by an ACKNACK the resend order read; one naming nothing moved the watermark unread, so passed repairs stayed live (unit test 15 stale slots -> 0). Fix: each reader keeps the last watermark the order read. Rig PASS 0/88; Array1m delivery 100%, p99 0/0.1/1% head 9.39/9.48/9.87 vs pre 9.39/9.45/10.03 ms; Array4m 36.71 vs 36.70 ms (branch CI overlapped the first core blocks). The repair window itself (C7 candidate A) was WORSE in netns twice and is not landed. Landed on the user's call | core `b2bd8a16`; rig A `73e7a38c`, B branch `ab/c7-slot-leak` | 2026-10-30 | `~/rig_results_safe/c7sl_{1m,4m}_20261030-013907.txt`, `queue_core_ab_c7sl.log` |
| KH2W | The rmw receive gap on the Pi split idle / warm (release 2.1 item (i)): TickLE minus CycloneDDS / FastDDS, tap -> receive return, paired by rep, idle +2.39 [+2.01, +2.76] / +1.73 [+1.32, +2.14] us, warm (50 ms) +0.72 [+0.55, +0.90] / +1.24 [+1.05, +1.42] us; warm levels TickLE 13.09, CycloneDDS 12.36, FastDDS 11.85 us. Step B tried two wait-ring changes against it: registered fixed file (`IORING_REGISTER_FILES`, `IOSQE_FIXED_FILE`) and `IORING_RECVSEND_POLL_FIRST`. Warm receive gain +0.06 / +0.03 us, RTT p50 +0.5..+1.4 us worse: both FAIL by the pre-registered reader. The remainder is io_uring's deferred completion (task_work) against the vendors' blocking recvmsg; a documented limit (the user, 2026-11-01) | `4df669cc`; readers on branch `ab/rmw-rx-thread` (local) | 2026-11-01 | `~/rig_results_safe/kh2warm_4df669cc_20261101-181856.*`, `kh2b_4df669cc_20261101-194630.*` |
| C7W | Slow-reader flow control (C7 wire experiment, not landed): the reader puts its free data-socket room in the ACKNACK's reserved 16 bits and the writer answers no more. Sim lossless slow cells: repair waste 46-94% -> 0.2%, 100/200-datagram readers 13-18/30 -> 30/30, 48 us/100 slowest 2,983 -> 81 ms. Every contract tried left a cell WORSE: room only (12 of 20 slow + 1% loss cells), the reader naming no more than its room (400-datagram readers 18/30), a reader-inferred grant (48 us/400 slowest 186 -> 428 ms; netns VOID on control resends), a writer GRANT naming its cut (40 us/400 + 1% seed 10 slowest 105.3 -> 116.4 ms; netns PASS, 2 of 6 slow reps duplicate storms, cause not traced). Wire rule not met; stopped on the user's call | branch `c7-wire-room` (local) | 2026-10-30, -31 | `~/rig_results_safe/large_repair/c7_wire_*` |
| RVL | The reveal re-ask as a link parameter (`repair_reveal`, DESIGN.md "Repair reveal"), PC netns PROFILE=wifi, 6 reps, M = main `75495519`. ALL_MISSING: R4 ge10b4 p50 111.6 -> **56.1 ms** (limit 74.2; A/A 126.2), p99 498 -> 259; `tv` p50 66 -> 52, p99 539 -> 396; delivery 100%, CPU equal; resends +15-34%, duplicates 3-9x (8 NO WORSE rows, all resends/duplicates). The prototype (full ACKNACK, `c11ab`) read 56.5 ms. REVEALED (prototype `c11o2`): ge10b4 116.0 ms, not fixed; ge5b2 76.6 -> 55.6, `tv` 68.7 -> 55.1. OFF: wire-identical to main in sim; netns within A/A (4 off-floor rows against A's 3). 100 B at 100 Hz, ALL_MISSING: 12-14 reveals a rep, ge5b4 p99 69.9 against 72.4 ms (A/A 65.7), resends 418 against 327. Landed OFF on every profile on the user's call (a parameter, documented). Rig cost of OFF: core v2 PASS, 0 CPU/latency rows WORSE (2/88 listed: server user insn +0.11/+0.12% at c2/c3); Array1m delivery 100%, p99 0/0.1/1% head 9.40/9.48/9.93 vs pre 9.38/9.47/9.96 ms; Array4m 36.67 vs 36.68 ms. WIFI's default became ALL_MISSING on the user's call (2026-10-31): the resend/duplicate rows are the accepted cost | core `4fb89c4d`; rig A `75495519`, B `445f9b29` | 2026-10-31 | `~/rig_results_safe/c11/c11p.read.txt`, `c11ab.read.txt`, `c11o2.read.txt`; rig `queue_core_ab_rvl.log`, `rvl_{1m,4m}_20261030-232436.txt` |
| RXIP | Not landed. Datagrams 2..N of a `recvmmsg()` batch are copied from the HAL's rows; handing core the row cut server user cycles 8.4% at BE p2 max rate, nothing paced. Not worth a rig A/B; kept on `experiment/rx-rows-in-place` | core `1a2ef53d` | 2026-10-25 | `rx_rows_inplace_pc.sh` |
| S1R | Shared-memory module on but unused, cross-host: no client cell WORSE (-0.2..+1.7%); server +0.98% at p4 only (a candidate); publisher +330-530 user instructions a sample | `132548dd` | 2026-10-22 | `s1kh/132548dd_20261022-230208/` |
| ESD | ETHERNET repair-request storm on long paths: the reader's recovery estimate timed from the profile's seed by Karn's rule on every link. 6-rep A/B, `s_d20` rel_small: copies after delivery 24.1-37.2% -> **0.70-0.91%**, timer requests per gap 15.1 -> 0.4; round trips completed PASS. One registered FAIL of 48: `wbe_small` ge5b4 rel_small one-way p99 57.6 (A) / 57.7 (A2) -> 65.7 ms, a steady-state trade (B's recoveries 8-32 ms where A re-asked every 1 ms), not warm-up. Landed 2026-11-03 on the overall judgement | `b88fb5a9` | 2026-11-03 | `~/rig_results_safe/ethernet_seed/karn6_20261103-082236/` |
| DSE | Discovery-seeded first retry interval (the announce round trip from a tag and its echo, `tt_AnnounceHeader.marks`): ETHERNET netns, 8 treatment points (50 and 100 ms each way x 1/2/5/10% loss) + 6 controls (1, 5, 20 ms), rel_small and rel_large, `dseed_ab.sh` 3 rounds of A / B / A2 (A/A noise control), EST_TRACE. Four registered runs: v2 (3 round trips) P1 PASS / P2 FAIL on tail latency (OWD p99 150 -> 295..390 ms at 50 ms); v3 (one round trip + a flush tick) P1 8/8, P2 FAIL at two 20 ms controls (the seeded first timer delayed a lost fragment's second ask 40 ms); v4 (first timer unseeded) P1 8/8, P2 FAIL on large-sample retry pacing reading the seed (+87 ms rel_large OWD p99 at 20 ms/1%, +37 ms at 1 ms/10%); **v5** P1 8/8 (timer requests per gap 25-58 -> **0.51-1.00**), P2 70 comparisons, 1 WORSE, 10 noise VOID: 50 ms/2% rel_small DELIVERY A 98.31 / B 97.41 / A2 97.76 (-0.90 point, tolerance 0.55). That cell re-run, registered first: 15 reps per arm, A 98.00 / B 98.00 / A2 98.03 median, PASS (the v5 verdict stays FAIL as registered). Delivery at 50 and 100 ms and 20 ms/10% stays history-limited, alike in A and B: a repair outliving the writer's KEEP_LAST 10 history (100 ms at 100 Hz) is lost whatever the retry interval (50 ms/10% rel_small A 90.03 / B 90.17). Landed 2026-11-06 on the overall judgement | `e42185f1` | 2026-11-06 | `~/rig_results_safe/dseed_ab/20261105-223239/`, `~/rig_results_safe/dseed_conf50/` |
| KS | Karn deadlock after a delay step, rig (two Pis), ethernet profile, X2 step harness (`x2_step_rig.sh`), 8 reps, A = `d2de7c3d` (before), B = `933da69a` (after). `rel_small` (family D): copies after delivery over the worst static phase 6.45% -> **0.63%** (V1 FAIL -> PASS), NOFALSE FAIL -> PASS, V2, DOWNGOOD, V3 PASS in both; `rel_large` (1 MiB, 5 Hz, `TT_UDP_OFFLOAD=0`): V1 0.48% -> 0.64% (limit 1.00%, A/A spread 0.45-0.90%), V3 100%, control 0 resends; CONV (report only) outside its band by phase end in both arms. Down-step: A never follows the 20 ms step (srtt stuck at 2.2 ms), B peaks 34-38 ms and reads 4.0-14.2 ms 12.5 s after the step back to 1 ms (gain 1/8; kept, the user 2026-11-11). Core gate: c4 server instructions per sample +0.10%, c15 gone (the user's accepted scope). Against DDS (rig, 3 reps, `campaign_summary.py` totals over comparable metric-cells, 2026-11-10): campaign A main `d2de7c3d` WIN 136, TIE 14, LOSE 0 of 150 and `836665bb` (the branch file; `933da69a` itself was not run against DDS) WIN 137, TIE 13, LOSE 0 of 150; campaign T (FastDDS 1472) 25 / 5 / 0 and 27 / 3 / 0 of 30 (an earlier text of this row gave 136 / 14 for the branch: that is the main arm); rmw cross-host RTT (`V` rows) tickle fastest in all 8 combinations (e.g. bench BEST_EFFORT avg 0.238 vs CycloneDDS 0.275 vs FastDDS 0.318 ms). Landed 2026-11-10 | `933da69a` | 2026-11-10 | `~/rig_results_safe/time_varying/x2rigR_{A,B}/`, `x2rigL2_{A,B}/`, `~/rig_results_safe/cmp_dds_20261110/` |
| BF | Batching publisher's room-making flush, found by the small-sample batching stage 0 (rig, `perf_client -B` and a paced copy, best effort, 1000 B, 5 reps): delivery 98.6% (flood), 90.0% (10 kHz), 50.0% (1 kHz) with `batch` on, clean with it off; the server received every datagram (`rx_udp` 20,028 for 20,001 sent) but discarded the older sample of each broadcast/unicast pair (delivered 3002, `out_of_order_discarded` 2995). Cause and fix: CHANGELOG Fixed. Rig diagnostic after the fix (one 6 s run, not an A/B): 5,997 of 6,001 delivered at 1 kHz. Core gate v2 (`campaign_ab_chain.sh`, A `019e36d7`, B = this fix before its rebase, source-identical, 3 reps, 158 comparisons): **PASS**; the first version, which computed a flag on every encode, read 13 WORSE, +0.09% to +0.34% user instructions a sample, and was reworked. The stage 0 verdict (small-sample batching FAIL, 2 of 6 cells) was measured on the buggy path; its flood delivery (90.4% at 16 B, 95.9% at 100 B) and 1000 B cells are not re-measured. Open, separate: a 1 s server stall still discards about 877 samples with every datagram unicast | `d66a60e4` | 2026-11-13 | `~/rig_results_safe/batchfix_v1/`, `~/rig_results_safe/batchfix2_chain.log`, `~/rig_results_safe/batch_stage0_20261112/` |

## 5. Wireless-like links, 2.2.0 (emulation only)

**Read this first.** No real wireless hardware was used, now or later (the user, 2026-11-08). Every figure here comes from a link
emulated with `tc`/netem (delay, loss, rate, queue limit) in a network namespace or on the two-Pi rig. They are relative A/B figures:
absolute delivery and latency describe the emulation, **not Wi-Fi performance**, and none may be quoted as such. Netem has no airtime
contention, no MAC retries and no congestion control.

### Wi-Fi comparison against CycloneDDS and Fast DDS (netem emulation, one link family, not Wi-Fi)

**Emulation only.** Every figure below is from `tc`/netem on two Raspberry Pi 5 (a network namespace and a GRE tap over the rig's Ethernet; the Pis' real
`eth0` and `wlan0` untouched). Not Wi-Fi performance; no real wireless hardware was used. Netem has no airtime contention, no MAC retries and no rate
adaptation. Fast DDS 2.14.6 and CycloneDDS 0.10.5, default settings, the same binaries and command lines as TickLE's. Raw data and per-run scorers are
on the rig PC (`~/rig_results_safe/wtc_20261117/`, `wtc_ratestep_exact_20261124/`, `wtc_adaptive_reval2_20261125/`, `wtc_varybw_20261126/`), the reports in `~/claude_reports/WIFI_TC_PACING_SWEEP_2026-11-19.md`,
`WIFI_ADAPTIVE_S1_RESULTS_v8_2026-11-22.md`, `..._quick10_...`, `..._quick11_...`, `WIFI_ADAPTIVE_RATESTEP_EXACT_2026-11-25.md`, `WIFI_ADAPTIVE_NEXT_REVAL2_2026-11-25.md`, `WIFI_ADAPTIVE_VARYING_BW_2026-11-26.md`
(`WIFI_ADAPTIVE_RATESTEP_2026-11-23.md` is superseded: its DDS phase attribution was wrong).

Links (delay is one way; round trip is twice it): **M1** 30 Mbit/s (carried 29.73), 5 ms, 1% independent loss; **M2** 30 Mbit/s, 20 ms, bursty loss;
**S1** 4 Mbit/s (carried 3.97), 5 ms, 1% loss; **S2** 4 Mbit/s, 20 ms, bursty loss; queue 100 packets. 1 MiB and 128 KiB RELIABLE samples
(15 per run), plus small samples. Verdict rule: WIN only if every TickLE run strictly beats every DDS run; TIE otherwise; VOID when a stack's own copies disagree by more than 10%.

#### Stage C: fixed pacing at 95% of the carried rate (`pacing_rate`) against both DDS stacks

**WIN 65, TIE 31, LOSE 0, VOID 16 of 112 verdicts** (metric x profile x {CycloneDDS, Fast DDS}); the shipped unpaced default had 7 LOSE in the earlier stage.

| cell (verdicts) | WIN | TIE | LOSE | VOID |
|---|---:|---:|---:|---:|
| 1 MiB (24) | 15 | 6 | 0 | 3 |
| 128 KiB (24) | 10 | 12 | 0 | 2 |
| be_small + rel_small (64, 4 DDS runs each) | 40 | 13 | 0 | 11 |
| total (112) | 65 | 31 | 0 | 16 |

p50 / p99 in ms, median of 10 runs (DDS: 8 at 128 KiB), `tickle-p95` against the DDS stacks:

| cell | TickLE, 95% fixed | CycloneDDS | Fast DDS | p50 verdicts (v Cyclone / v Fast DDS) |
|---|---|---|---|---|
| 1 MiB M1 | 323 / 334 | 818 / 919 | 1082 / 1101 | WIN / WIN |
| 1 MiB M2 | 367 / 488 | 866 / 1313 | 1220 / 1272 | WIN / WIN |
| 1 MiB S1 | 2374 / 2402 | 2514 / 2662 | 31069 / 32906 (8-9 of 15 delivered) | WIN / WIN |
| 1 MiB S2 | 2497 / 2660 | 3803 / 4658 | 29326 / 31829 (8-9 of 15) | VOID / WIN |
| 128 KiB M1 | 43.8 / 54.7 | 55.2 / 126 | 91.2 / 91.9 | TIE / WIN |
| 128 KiB M2 | 78.9 / 135 | 99.7 / 257 | 106 / 119 | TIE / WIN |
| 128 KiB S1 | 292 / 304 | 307 / 439 | 3562 / 3848 | WIN / WIN |
| 128 KiB S2 | 325 / 570 | 439 / 944 | 2327 / 2749 | WIN / WIN |

Unpaced TickLE (the default), 1 MiB p50: M1 1127, M2 3255, S1 5907, S2 14108 ms. With 95% pacing the 1 MiB runs send 1.0-1.08x the datagrams they need
(unpaced: 4x-23x). The rate was chosen by a sweep of 75/85/90/95% (8 runs per arm); latency fell monotonically with the rate, so **95% is the top of the
tested range, not a found optimum** (97-100% was not tested). The TIEs and VOIDs are delivery at 100% on both sides, p99 outliers (one run in ten has a
lost tail waiting a repair round) and 128 KiB p50 where CycloneDDS's fastest runs already sit at the link's serialization floor.

#### ADAPTIVE in 2.2.0: packet-train capacity estimation (library `519fd93f`, 180 runs)

What 2.2.0 ships as `rate_control = tt_RATE_CONTROL_ADAPTIVE` (opt-in, **experimental**, default OFF; no wire version change, DESIGN section 3): the
estimator of `448b685f` (the subsections below) plus a **packet train** - the first K (16-40) datagrams of each large sample go back to back, a HEARTBEAT
with the TRAIN flag follows, the reader answers with their arrival span in the ACKNACK's reserved field, and the rate is set to the capacity that span
says (`examples/perf_hil/experiments/adaptive_pacing/DESIGN.md` sections 27-28: the selection, the design, the three smoke rounds that shaped it, and the tuning round).
Rig: the two Pi 5, `tc netem` in two namespaces joined by a GRE tap; 15 workloads - the rate step (RS), the 5G-like N1-N4, the varying-bandwidth P3-P7,
the static M1, M2, S1, S2 - at 128 KiB and 1 MiB, 0.25 Hz, one publisher and one reader, 3 runs per cell and arm; two arms: `large_fragmentation`
AUTO, and forced MTU ("fmtu"). The comparison columns (ADAPTIVE `448b685f`, the fixed rate at 95% of the schedule's mean, CycloneDDS 0.10.5, Fast DDS
2.14.6 with `maxMessageSize` 1472) are the earlier runs of the same cells (‡ = the `7c6e4fe3` build); "86e92d39" is the build before the tuning round
(the rate at 95% of the train's estimate, against 100% in `519fd93f`). **0 of 180 runs left a sample undelivered.** Reports
`WIFI_5G_TRAIN_ADAPTIVE_R2_2026-12-01.md` (this build) and `WIFI_5G_TRAIN_ADAPTIVE_2026-11-30.md` (86e92d39); data `~/rig_results_safe/wtc_train5_20261130`
and `~/rig_results_safe/wtc_train4_20261130`.

Strict per-run p50 verdicts, WIN / TIE / LOSE over the 15 workloads (the last column: the same arm of 86e92d39):

| payload | arm | vs CycloneDDS | vs Fast DDS | vs fixed 95 % | vs ADAPTIVE 448b685f | vs the same arm of the previous run |
|---|---|---|---|---|---|---|
| 128 KiB | AUTO | 8/5/2 | 9/6/0 | 3/6/6 | 5/10/0 | 3/11/1 |
| 128 KiB | fmtu | 8/5/2 | 9/6/0 | 6/6/3 | 6/9/0 | 5/10/0 |
| 1 MiB | AUTO | 14/1/0 | 15/0/0 | 5/7/3 | 10/4/1 | 5/10/0 |
| 1 MiB | fmtu | 13/2/0 | 15/0/0 | 7/5/3 | 8/6/1 | 7/8/0 |

##### 128 KiB: p50 ms (pooled) and verdicts

| workload | AUTO | fmtu | 448b685f | fixed 95 % | CycloneDDS | Fast DDS | AUTO / fmtu at 86e92d39 | AUTO vs C/F/X/448/prev | fmtu vs C/F/X/448/prev |
|---|---|---|---|---|---|---|---|---|---|
| RS | 53 | 52 | 84 | 60 | 59 | 91 | 53 / 54 | T/W/W/T/T | T/W/W/T/T |
| N1 | 42 | 41 | 37 | 35 | 38 | 42 | 39 / 40 | T/T/L/T/T | T/T/T/T/T |
| N2 | 15 | 14 | 55 | 15 | 14 | 14 | 16 / 19 | L/T/W/W/W | L/T/W/W/W |
| N3 | 26 | 27 | 73 | 24 | 27 | 27 | 29 / 26 | T/T/L/W/T | T/T/L/W/T |
| N4 | 125 | 121 | 147 | 109 | 123 | 116 | 118 / 122 | T/T/L/T/T | T/T/T/W/T |
| P7 | 78 | 84 | 85 | 71 | 74 | 131 | 83 / 77 | L/W/L/W/T | L/W/L/T/T |
| S1 | 281 | 281 | 281 ‡ | 292 | 307 | 3,574 | 291 / 287 | W/W/W/T/W | W/W/W/T/W |
| M2 | 82 | 82 | 92 | 76 | 99 | 106 | 84 / 98 | T/W/T/T/T | T/W/T/T/T |
| P3 | 89 | 84 | 95 | 89 | 101 | 162 | 85 / 81 | W/W/T/T/T | W/W/T/T/T |
| P4 | 66 | 64 | 76 | 70 | 82 | 131 | 69 / 68 | W/W/T/T/T | W/W/W/W/W |
| P5a | 94 | 83 | 105 | 71 | 114 | 91 | 88 / 87 | W/T/L/T/T | W/T/T/W/T |
| P5b | 93 | 84 | 104 | 72 | 113 | 92 | 87 / 87 | W/T/L/W/L | W/T/L/T/T |
| P6 | 42 | 42 | 44 | 45 | 55 | 91 | 44 / 43 | W/W/T/T/T | W/W/W/T/W |
| M1 | 42 | 42 | 46 | 44 | 55 | 89 | 43 / 43 | W/W/T/T/T | W/W/W/W/W |
| S2 | 321 | 310 | 350 ‡ | 321 | 438 | 2,319 | 328 / 338 | W/W/T/W/W | W/W/T/T/T |

##### 128 KiB: undelivered, retransmissions per run, rate tracking (within +-30 % / >1.3x / <0.7x), start-up settle

| workload | undeliv. AUTO / fmtu / 448 | retx AUTO / fmtu / 448 / fixed / AUTO@86e / fmtu@86e | AUTO tracking | fmtu tracking | 448 tracking | settle AUTO / fmtu / 448 |
|---|---|---|---|---|---|---|
| RS | 0/102 / 0/102 / 0/170 | 43 / 37 / 46 / 43 / 41 / 38 | 88 % / 1 % / 11 % | 69 % / 19 % / 12 % | 55 % / 23 % / 21 % | 4.0 s / 0.0 s / 4.0 s |
| N1 | 0/135 / 0/135 / 0/135 | 27 / 21 / 40 / 37 / 30 / 19 | 35 % / 11 % / 54 % | 32 % / 17 % / 52 % | 27 % / 14 % / 59 % | 8.0 s / 4.0 s / 32.0 s |
| N2 | 0/135 / 0/135 / 0/135 | 45 / 6 / 47 / 55 / 95 / 98 | 69 % / 0 % / 31 % | 66 % / 34 % / 1 % | 0 % / 16 % / 84 % | 8.0 s / 4.0 s / never |
| N3 | 0/135 / 0/135 / 0/135 | 10 / 4 / 50 / 55 / 55 / 3 | 73 % / 0 % / 27 % | 82 % / 0 % / 18 % | 0 % / 0 % / 100 % | 24.1 s / 8.0 s / never |
| N4 | 0/135 / 0/135 / 0/135 | 200 / 126 / 180 / 151 / 177 / 165 | 41 % / 7 % / 52 % | 47 % / 8 % / 45 % | 33 % / 10 % / 57 % | 20.0 s / 4.0 s / 16.0 s |
| P7 | 0/135 / 0/135 / 0/135 | 58 / 46 / 52 / 48 / 51 / 50 | 52 % / 25 % / 24 % | 40 % / 31 % / 29 % | 50 % / 27 % / 23 % | 4.0 s / 0.0 s / 8.0 s |
| S1 | 0/45 / 0/45 / 0/75 | 23 / 17 / 42 / 15 / 30 / 15 | 74 % / 26 % / 0 % | 92 % / 8 % / 0 % | 80 % / 13 % / 7 % | 4.1 s / 0.1 s / 16.1 s |
| M2 | 0/45 / 0/45 / 0/45 | 43 / 50 / 42 / 44 / 35 / 58 | 30 % / 0 % / 70 % | 57 % / 0 % / 43 % | 2 % / 0 % / 98 % | 8.1 s / 12.0 s / never |
| P3 | 0/135 / 0/135 / 0/135 | 48 / 36 / 49 / 47 / 47 / 38 | 92 % / 2 % / 6 % | 96 % / 0 % / 4 % | 76 % / 9 % / 15 % | 4.0 s / 0.0 s / 4.0 s |
| P4 | 0/135 / 0/135 / 0/135 | 42 / 48 / 58 / 51 / 50 / 41 | 84 % / 12 % / 4 % | 100 % / 0 % / 0 % | 72 % / 9 % / 19 % | 4.1 s / 0.1 s / 8.2 s |
| P5a | 0/135 / 0/135 / 0/135 | 56 / 43 / 59 / 50 / 49 / 46 | 64 % / 16 % / 19 % | 64 % / 23 % / 14 % | 31 % / 44 % / 25 % | 4.2 s / 0.0 s / 4.0 s |
| P5b | 0/135 / 0/135 / 0/135 | 54 / 46 / 53 / 50 / 55 / 43 | 84 % / 7 % / 9 % | 79 % / 7 % / 14 % | 58 % / 24 % / 18 % | 4.0 s / 4.0 s / 4.0 s |
| P6 | 0/114 / 0/114 / 0/114 | 49 / 28 / 46 / 46 / 41 / 40 | 81 % / 3 % / 16 % | 95 % / 5 % / 0 % | 65 % / 13 % / 22 % | 4.0 s / 4.0 s / 4.0 s |
| M1 | 0/46 / 0/45 / 0/45 | 17 / 13 / 17 / 18 / 18 / 13 | 70 % / 9 % / 22 % | 73 % / 24 % / 2 % | 64 % / 21 % / 15 % | 4.0 s / 0.0 s / 4.0 s |
| S2 | 0/45 / 0/45 / 0/75 | 91 / 75 / 107 / 80 / 105 / 76 | 90 % / 10 % / 0 % | 54 % / 22 % / 24 % | 49 % / 13 % / 38 % | 4.2 s / 8.2 s / 8.4 s |

##### 1 MiB: p50 ms (pooled) and verdicts

| workload | AUTO | fmtu | 448b685f | fixed 95 % | CycloneDDS | Fast DDS | AUTO / fmtu at 86e92d39 | AUTO vs C/F/X/448/prev | fmtu vs C/F/X/448/prev |
|---|---|---|---|---|---|---|---|---|---|
| RS | 314 | 323 | 388 | 450 | 821 | 2,874 | 341 / 323 | W/W/W/W/T | W/W/W/T/T |
| N1 | 161 | 160 | 243 | 149 | 232 | 391 | 186 / 177 | W/W/L/W/W | W/W/T/W/T |
| N2 | 73 | 66 | 221 | 67 | 160 | 146 | 66 / 64 | W/W/T/W/T | W/W/T/W/T |
| N3 | 112 | 104 | 193 | 114 | 214 | 341 | 117 / 112 | W/W/T/W/T | W/W/W/W/W |
| N4 | 741 | 822 | 891 | 656 | 848 | 3,731 | 764 / 749 | W/W/L/W/T | T/W/L/T/T |
| P7 | 562 | 568 | 557 | 522 | 819 | 2,220 | 579 / 590 | W/W/L/T/T | W/W/L/T/T |
| S1 | 2,281 | 2,284 | 2,258 | 2,374 | 2,527 | 30,211 | 2,401 / 2,404 | W/W/W/L/W | W/W/W/L/W |
| M2 | 371 | 353 | 506 | 371 | 865 | 1,219 | 373 / 381 | W/W/T/W/T | W/W/T/W/W |
| P3 | 628 | 629 | 634 | 633 | 822 | 2,095 | 631 / 632 | W/W/T/T/T | W/W/W/T/W |
| P4 | 476 | 468 | 521 | 513 | 820 | 3,921 | 494 / 495 | W/W/W/W/W | W/W/W/W/W |
| P5a | 886 | 884 | 890 | 833 | 873 | 1,304 | 904 / 932 | T/W/T/T/T | T/W/L/T/T |
| P5b | 884 | 884 | 884 | 830 | 918 | 3,946 | 880 / 888 | W/W/T/T/T | W/W/T/T/T |
| P6 | 305 | 303 | 328 | 330 | 818 | 1,088 | 316 / 317 | W/W/W/W/W | W/W/W/W/W |
| M1 | 305 | 301 | 348 | 323 | 818 | 1,069 | 320 / 316 | W/W/W/W/W | W/W/W/W/W |
| S2 | 2,390 | 2,391 | 2,641 | 2,499 | 3,785 | 28,977 | 2,504 / 2,504 | W/W/T/W/T | W/W/T/W/T |

##### 1 MiB: undelivered, retransmissions per run, rate tracking (within +-30 % / >1.3x / <0.7x), start-up settle

| workload | undeliv. AUTO / fmtu / 448 | retx AUTO / fmtu / 448 / fixed / AUTO@86e / fmtu@86e | AUTO tracking | fmtu tracking | 448 tracking | settle AUTO / fmtu / 448 |
|---|---|---|---|---|---|---|
| RS | 0/102 / 0/102 / 5/408 | 726 / 885 / 3,314 / 13,507 / 539 / 469 | 81 % / 1 % / 18 % | 74 % / 1 % / 25 % | 62 % / 12 % / 26 % | 0.3 s / 0.0 s / 0.2 s |
| N1 | 0/135 / 0/135 / 0/135 | 321 / 173 / 433 / 453 / 331 / 176 | 43 % / 26 % / 31 % | 46 % / 24 % / 30 % | 27 % / 15 % / 59 % | 4.1 s / 0.0 s / 4.1 s |
| N2 | 0/135 / 0/135 / 0/135 | 1,906 / 1,897 / 1,773 / 2,033 / 2,408 / 2,216 | 23 % / 29 % / 48 % | 48 % / 23 % / 28 % | 9 % / 24 % / 68 % | 4.0 s / 0.0 s / 4.1 s |
| N3 | 0/135 / 0/135 / 1/135 | 115 / 29 / 357 / 138 / 185 / 36 | 18 % / 0 % / 82 % | 99 % / 0 % / 1 % | 29 % / 2 % / 68 % | 4.0 s / 0.0 s / 8.0 s |
| N4 | 0/135 / 0/135 / 0/135 | 1,483 / 2,160 / 2,578 / 2,783 / 1,624 / 1,640 | 63 % / 8 % / 29 % | 48 % / 7 % / 45 % | 42 % / 15 % / 43 % | 0.3 s / 0.1 s / 0.5 s |
| P7 | 0/135 / 0/135 / 2/135 | 1,873 / 2,077 / 4,465 / 6,135 / 1,636 / 1,469 | 61 % / 9 % / 30 % | 63 % / 9 % / 28 % | 52 % / 16 % / 32 % | 0.2 s / 0.0 s / 0.2 s |
| S1 | 0/45 / 0/45 / 0/45 | 339 / 311 / 432 / 124 / 430 / 114 | 89 % / 8 % / 3 % | 94 % / 5 % / 1 % | 90 % / 7 % / 2 % | 3.1 s / 2.3 s / 1.9 s |
| M2 | 0/45 / 0/45 / 0/45 | 344 / 282 / 988 / 282 / 333 / 339 | 56 % / 0 % / 44 % | 75 % / 0 % / 25 % | 32 % / 5 % / 63 % | 4.1 s / 0.1 s / 12.1 s |
| P3 | 0/135 / 0/135 / 0/135 | 353 / 320 / 940 / 16,819 / 348 / 445 | 96 % / 0 % / 3 % | 89 % / 1 % / 10 % | 77 % / 5 % / 18 % | 0.2 s / 0.3 s / 0.2 s |
| P4 | 0/135 / 0/135 / 2/135 | 958 / 340 / 1,280 / 9,447 / 363 / 529 | 80 % / 7 % / 13 % | 94 % / 0 % / 5 % | 72 % / 7 % / 21 % | 0.3 s / 0.1 s / 0.4 s |
| P5a | 0/135 / 0/135 / 0/135 | 3,725 / 4,195 / 4,446 / 11,518 / 4,411 / 3,869 | 49 % / 12 % / 39 % | 79 % / 8 % / 12 % | 49 % / 8 % / 43 % | 0.2 s / 0.0 s / 0.3 s |
| P5b | 0/135 / 0/135 / 0/135 | 1,762 / 1,678 / 1,916 / 11,137 / 1,608 / 1,679 | 74 % / 6 % / 20 % | 81 % / 5 % / 14 % | 67 % / 6 % / 27 % | 0.2 s / 0.0 s / 0.2 s |
| P6 | 0/114 / 0/114 / 0/114 | 614 / 1,173 / 2,597 / 2,236 / 781 / 1,105 | 60 % / 7 % / 32 % | 69 % / 7 % / 24 % | 57 % / 15 % / 28 % | 0.2 s / 0.0 s / 0.2 s |
| M1 | 0/45 / 0/45 / 0/45 | 158 / 116 / 1,016 / 124 / 161 / 253 | 71 % / 1 % / 28 % | 80 % / 0 % / 20 % | 47 % / 12 % / 41 % | 0.3 s / 0.0 s / 0.2 s |
| S2 | 0/45 / 0/45 / 0/45 | 1,150 / 2,176 / 2,160 / 567 / 1,289 / 781 | 79 % / 10 % / 11 % | 62 % / 18 % / 20 % | 52 % / 24 % / 25 % | 2.6 s / 1.5 s / 1.6 s |

**What it does not do, stated plainly.**
- **It does not win in all cases against the DDS stacks, and that is not claimed.** At 128 KiB it loses two cells to CycloneDDS in each arm: N2
  (15 / 14 ms against 14) and P7 (78 / 84 against 74). At 1 MiB it loses none to either.
- **The fixed rate at 95% of the known bandwidth is still the best choice when the bandwidth is known**: it beats ADAPTIVE in 3-6 cells per arm and
  size (and it was told the schedule's mean, which a real user does not have).
- Against the previous estimator (`448b685f`): S1 1 MiB 2,281 / 2,284 against 2,258 ms (+1%, a strict LOSE); no other LOSE.
- **More repair traffic in some cells** than the 95% build: 1 MiB retransmissions per run S2 fmtu 2,176 (86e92d39: 781), N4 fmtu 2,160 (1,640), RS
  726-885 (469-539; `448b685f` 3,314), P4 AUTO 958 (363); N2 1 MiB 1,897-1,906 (`448b685f` 1,773, the fixed rate 2,033). Pacing at the full
  estimate leaves no margin on a lossy, slow link.
- **Under AUTO fragmentation the first train comes with the second sample** (the hybrid transport first measures the reader's loss one datagram a call,
  never with a train): about 4 s to settle at 0.25 Hz; with forced MTU the first sample has a train. P5b 128 KiB AUTO is the one cell slower than the
  95% build (93 against 87 ms).
- Limits: a `tc`/netem emulation, **not real Wi-Fi or 5G**; symmetric links; **one reader**; 3 runs per cell; the comparison columns come from earlier
  runs of the same cells, not interleaved with these.

The subsections that follow are the record of the estimator before the packet train (`448b685f`); its numbers are the "448b685f" column above.

#### A link whose rate changes: 30 -> 4 -> 30 Mbit/s (rate-step stage)

One link (M1 delay, 1% loss), the rate stepped to 4 Mbit/s at 45 s and back to 30 Mbit/s at 90 s, 135 s runs, 0.25 Hz (11-12 samples per phase), one
RELIABLE KEEP_LAST 10 flow. **Every sample of every arm is placed in a phase by its send time** (an earlier scorer attributed the DDS samples by the order of a sorted latency
file, which was wrong: the DDS rows of that scorer are replaced by the rows below, and what was concluded from them is withdrawn). ADAPTIVE (no prior): library `448b685f`, **12 runs at 1 MiB, 5 at 128 KiB**;
fixed 95% of 30 (28.2 Mbit/s), CycloneDDS 0.10.5 and Fast DDS 2.14.6: 5 runs per size (`wtc_ratestep_exact_20261124`). The sample in flight at a step lands in the earlier phase with the later
link's latency, so a phase max carries that boundary effect. Recovery = seconds from the step to the first sample after it whose latency is within 1.5x of the new phase's steady value (and the next two too).

1 MiB, delivered / p50 / p90 / max (ms):

| arm | 30 Mbit/s (before) | 4 Mbit/s | 30 Mbit/s (after) | recovery after the step down / up (s, median) | failed runs |
|---|---|---|---|---|---|
| ADAPTIVE, no prior (12 runs) | 132/132 / 338 / 461 / 727 | 139/144 / 2,269 / 7,727 / 16,033 | 132/132 / 327 / 440 / 1,263 | 17 / 4 | 0 of 12 |
| fixed 95% of 30 | 55/55 / 324 / 333 / 533 | 60/60 / 6,062 / 10,477 / 15,718 | 55/55 / 324 / 332 / 354 | 1 / 4 | 0 of 5 |
| CycloneDDS | 60/60 / 818 / 855 / 1,018 | 55/55 / 2,541 / 3,462 / 4,637 | 50/50 / 818 / 918 / 1,018 | 3 / 2 | - |
| Fast DDS | 60/60 / 1,086 / 1,107 / 5,595 | 55/55 / 23,727 / 34,436 / 38,322 | 50/50 / 1,948 / 3,954 / 3,979 | 3 of 5 runs not within 1.5x (stays about 1.8x slower) | - |

128 KiB, delivered / p50 / p90 / max (ms):

| arm | 30 Mbit/s (before) | 4 Mbit/s | 30 Mbit/s (after) | recovery after the step down / up (s, median; per run) |
|---|---|---|---|---|
| ADAPTIVE, no prior (5 runs) | 55/55 / 44 / 98 / 114 | 60/60 / 281 / 293 / 333 | 55/55 / 47 / 161 / 202 | 1 / **24** (36, 28, 24, 4, 8) |
| fixed 95% of 30 | 55/55 / 44 / 47 / 54 | 60/60 / 279 / 282 / 299 | 55/55 / 43 / 51 / 55 | 1 / 4 |
| CycloneDDS | 60/60 / 56 / 73 / 127 | 55/55 / 301 / 339 / 407 | 50/50 / 55 / 69 / 218 | 3 / 2 |
| Fast DDS | 60/60 / 89 / 92 / 93 | 55/55 / 618 / 621 / 621 | 50/50 / 90 / 93 / 93 | 3 / 2 |

p50 in ms before / at 4 Mbit/s / after the step up (the corrected DDS rows): CycloneDDS 1 MiB 818 / 2,541 / 818, 128 KiB 56 / 301 / 55; Fast DDS 1 MiB 1,086 / 23,727 / 1,948, 128 KiB 89 / 618 / 90.

Strict per-phase verdicts of ADAPTIVE (every ADAPTIVE run's phase p50 against every run of the other arm; before / at 4 Mbit/s / after): 1 MiB against CycloneDDS WIN / TIE / WIN, against Fast DDS
WIN / WIN / WIN, against fixed 95% TIE / WIN / TIE; 128 KiB against CycloneDDS TIE / TIE / TIE, against Fast DDS WIN / WIN / TIE, against fixed 95% TIE / TIE / TIE.

Reading. At 1 MiB ADAPTIVE without a prior followed the link: 338 and 327 ms in the fast phases (CycloneDDS 818, Fast DDS 1,086 and 1,948), 2,269 ms in the slow phase (CycloneDDS 2,541, the fixed rate set
for the fast link 6,062, Fast DDS 23,727); no single fixed rate does that. **It reacts slowly to the step down: 17 s to recover (CycloneDDS 3 s), phase p90 7.7 s and max 16.0 s**, and 5 of the 144
samples of the slow phase were not delivered in the run window (1, 2 and 2 in three runs); no run failed (three or more samples undelivered, or a latency over 20 s). At 128 KiB the p50 after the step up
(47 ms) is level with the fixed rate (43) and CycloneDDS (55) and ahead of Fast DDS (90), but **the recovery takes 24 s (median of 5: 36, 28, 24, 4, 8 s) against 2 s for both DDS stacks and 4 s for the fixed
rate**, and the p90 is 161 ms. The DDS stacks do recover after the step up, in about 2-3 s (CycloneDDS; Fast DDS at 128 KiB); Fast DDS at 1 MiB stays about 1.8x slower than before the step in 3 of the 5 runs.
(The earlier statement that they "had not recovered by the end of the run" came from the wrong attribution and is withdrawn, as is the CycloneDDS 820 ms "unexplained" in the slow phase: it was the scorer.)
A prior that becomes wrong does not help (earlier 3-run stage, library `ae5c192a`): ADAPTIVE with a 30 Mbit/s prior delivered 27 of 33 in the slow phase (p50 8.8 s, p90 20 s).

Limits, stated plainly: one flow, one loss pattern (1% independent), one step pair; 12 runs (1 MiB) and 5 (128 KiB) of ADAPTIVE; the ADAPTIVE rate swings widely (the earlier build: median 88x, max 144x at 1 MiB);
an emulation, not Wi-Fi.

#### ADAPTIVE under time-varying bandwidth (six patterns, 144 runs)

Library `448b685f`, M1 link (5 ms one way, 1% loss, queue 100 packets), the netem rate following a schedule; 3 runs per cell, 6 patterns x 2 sizes x 4 arms (ADAPTIVE without a prior, fixed 95% of 30, CycloneDDS,
Fast DDS), one flow and one reader, 0.25 Hz, per-sample traces placed by send time; report `WIFI_ADAPTIVE_VARYING_BW_2026-11-26.md`, data `~/rig_results_safe/wtc_varybw_20261126`. Patterns: **P7** random walk (integer
Mbit/s uniform 5-30 every 5 s, seed 20261126, 180 s); **P5a / P5b** square wave 30 <-> 10 Mbit/s with a 20 s / 60 s period; **P6** 30 Mbit/s with a 5 s dip to 4; **P3** 30 -> 4 linearly over 150 s; **P4** 4 -> 30 linearly over
150 s. Verdicts: strict rule on per-run p50, 12 cells per rival (6 patterns x 2 sizes), no VOID (one copy per arm).

| ADAPTIVE against | WIN | TIE | LOSE |
|---|---|---|---|
| CycloneDDS | 8 | 3 | 1 |
| Fast DDS | 10 | 0 | 2 |
| both DDS stacks together | **18** | **3** | **3** (of 24) |
| fixed 95% of 30 | 1 | 2 | **9** (of 12) |

**ADAPTIVE does not win in all cases against the DDS stacks, and that is not claimed.** Its three LOSEs: 128 KiB P7 against CycloneDDS (85 against 74 ms), 128 KiB P5a and P5b against Fast DDS (105 against 91 and 104 against 92 ms).
**The fixed 95% rate is the best choice when the bandwidth is known** (it beats or ties ADAPTIVE in 11 of 12 cells; its price is repair traffic: 2,257-49,294 retransmissions a run against ADAPTIVE's 940-4,465).

1 MiB, delivered / p50 / p90 / max (ms), 3 runs pooled:

| pattern | ADAPTIVE | fixed 95% | CycloneDDS | Fast DDS |
|---|---|---|---|---|
| P7 random walk | 133/135; 557 / 1,311 / **12,503** | 135/135; 520 / 1,303 / 3,034 | 135/135; 819 / 1,122 / 1,707 | 135/135; 2,220 / 4,192 / 5,817 |
| P5a sawtooth 20 s | 135/135; 890 / 1,227 / 1,603 | 135/135; 790 / 884 / 1,311 | 135/135; 873 / 1,030 / 1,222 | 132/135; 1,304 / 4,369 / 8,088 |
| P5b sawtooth 60 s | 135/135; 884 / 1,005 / 1,638 | 135/135; 787 / 882 / 1,864 | 135/135; 918 / 1,032 / 1,199 | 132/135; 3,946 / 8,358 / 9,376 |
| P6 5 s dip | 114/114; 328 / 473 / 3,686 | 114/114; 324 / 334 / 5,606 | 111/111; 818 / 917 / 2,385 | 111/111; 1,088 / 1,117 / 6,074 |
| P3 gradual fall | 135/135; 634 / 2,258 / 2,355 | 135/135; 680 / 3,432 / 5,995 | 135/135; 822 / 2,540 / 3,557 | 117/135; 2,095 / 22,439 / 30,768 |
| P4 gradual rise | 133/135; 521 / 1,440 / **21,769** | 135/135; 448 / 1,692 / 6,469 | 135/135; 820 / 1,516 / 2,673 | 135/135; 3,921 / 14,838 / 18,458 |

(The P7 and P4 ADAPTIVE tails, 12.5 s and 21.8 s, are single runs with undelivered samples: 133 of 135 delivered in both.) 128 KiB, p50 / p90 / max (ms), all 135 of 135 delivered except P6 (114):

| pattern | ADAPTIVE | fixed 95% | CycloneDDS | Fast DDS |
|---|---|---|---|---|
| P7 | 85 / 162 / 211 | 66 / 142 / 239 | 74 / 161 / 271 | 131 / 252 / 414 |
| P5a | 105 / 116 / 149 | 47 / 116 / 230 | 114 / 153 / 234 | 91 / 252 / 1,192 |
| P5b | 104 / 120 / 236 | 50 / 116 / 125 | 113 / 143 / 246 | 92 / 252 / 253 |
| P6 | 44 / 78 / 282 | 44 / 53 / 281 | 55 / 119 / 313 | 91 / 92 / 621 |
| P3 | 95 / 282 / 306 | 80 / 281 / 288 | 101 / 278 / 362 | 162 / 618 / 721 |
| P4 | 76 / 201 / 349 | 63 / 166 / 292 | 82 / 183 / 316 | 131 / 355 / 618 |

How well the estimate follows the capacity (the RATETRACE rate against the netem rate x 0.991, time-weighted): **within +-30% of the capacity 72-77% of the time for the slow changes (P3, P4), 31-49% on the 20 s
sawtooth (P5a: 49% at 1 MiB, 31% at 128 KiB), 50-67% on P7, P5b and P6; over the capacity 33-66% of the time in every pattern** (P5a at 128 KiB: over 1.3x for 44% of the time; at 1 MiB under 0.7x for 43% of the time, median
rate / capacity 0.77). Worst tails at 1 MiB: 12.5 s (P7) and 21.8 s (P4), single runs, each with 2 of 135 samples undelivered. After a step up at 128 KiB the recovery takes 24 s (above).
Cause, from the traces (experiments/adaptive_pacing/DESIGN.md section 26, a draft): at 128 KiB the BtlBw estimate is not brought down after a step down (a correct reading is discarded as application-limited, the queue guard gets one
round trip sample per sample period), and a step up is followed by one probe every two or three samples; at 1 MiB a guard over-cuts after a step down (28.8 -> 2.9 Mbit/s in one second on a 10 Mbit/s link) and waits for the next
sample to probe. **Faster tracking is deferred** (candidates and an offline model comparison are in that draft; none is in 2.2.0).

Limits, stated plainly: a `tc`/netem emulation on two Raspberry Pi 5, **not Wi-Fi and not 5G**; one flow and one reader; one link and loss pattern (1% independent); 3 runs per cell (verdicts over 3 against 3 runs;
the 1 MiB differences of 5-10% are not always outside the run-to-run spread); a sample's latency includes the sample in flight at each change.

#### The estimator before the packet train on 5G-like links (N1-N4, `448b685f`)

On the 5G-like links N1-N4 the `448b685f` estimator without a prior was not competitive (against CycloneDDS 0 WIN / 4 TIE / 4 LOSE, against Fast DDS
3 / 1 / 4 over both sizes; at 128 KiB on N2 and N3 its rate sat at 16-19% of the capacity; report `WIFI_ADAPTIVE_5G_2026-11-27.md`, data
`~/rig_results_safe/wtc_5g_20261126`). That finding is about that estimator: 2.2.0's ADAPTIVE is the packet-train one above, whose N2 1 MiB p50 is
66-73 ms against 221 (128 KiB 14-15 against 55).

#### ADAPTIVE on the static links: right prior, no prior, wrong prior

`rate_control = ADAPTIVE` (experimental, opt-in, default OFF; no wire change). A prior is `pacing_rate` set under ADAPTIVE (the rate starts at 95% of it). Static links M1, M2, S1, S2.

| arm | result |
|---|---|
| no prior (v8, 10 runs per cell, scored with Stage C's DDS runs) | WIN 54 / TIE 32 / LOSE 1 / VOID 25 of 112 (fixed 95%: 65 / 31 / 0 / 16); the one LOSE is 128 KiB M1 p99 against Fast DDS, 101 against 91.9 ms; 15/15 delivery in 78 of 80 large-sample runs; p50 within 10% of the fixed 95% rate in 3 of 8 cells, tails worse (1 MiB M2 p99 x2.3, S2 x2.2) |
| right prior (quick11: 1 MiB S2 x10, S1 x5, M1 and M2 x2) | equal to the fixed 95% rate: 1 MiB S2 15/15 in all 10 runs, p50 2,474-2,534 ms (fixed 2,497), swing 1.0x; 1 MiB S1 p50 2,384-2,396 (fixed 2,374); M1 321-328 ms (323). An earlier build collapsed once in two 1 MiB S2 runs (quick10); not seen in the 10 of quick11 |
| wrong prior, 30 Mbit/s on a 4 Mbit/s link (quick11, 5 runs per cell; v8 10 runs) | **harmful**: 1 MiB S1 delivered 4-15 of 15, p99 13-27 s; 1 MiB S2 delivered 1-11 of 15, p99 12-25 s, final rate 0.1-0.2 Mbit/s in four runs, swing 148-266x. v8: 3 of 10 runs short at S1 and 3 of 10 at S2 (down to 4 of 15, p99 55 s). Without a prior the same cells deliver 15/15 (14 twice). 128 KiB: no worse than no prior |

On a static link ADAPTIVE did not beat the fixed 95% rate in any cell; a prior-anchored ADAPTIVE can at best equal it. What it adds is following a link whose rate changes (above).
**No result here is a statement about real Wi-Fi.**

### Wi-Fi-like loss and the time-varying stage (netem)

| id | what | result | raw directory / row |
|---|---|---|---|
| N6 | Wi-Fi-like loss, netem (T0), ETHERNET and WIFI profiles, 3 reps, main `200eefc6` | WIFI: R1, R3, R6 PASS; R4 ge10b4 `rel_large` p50 57.79 ms against its 74.24 ms bound; R7 3.7%; ETHERNET R4 ge10b4 121.3 ms, R5 and R7 FAIL | row `WB2` (2026-11-02) |
| N7 | Wi-Fi-like loss, netem (T0): repair timing and discovery | WIFI discovery false peer deaths 81 -> 0 (`WW`); resends per lost datagram 2.2-2.9 -> 0.93-1.07, `tv` copies after delivery 12.7% -> 2.5% (`WR`) | rows `WW`, `WR` |
| N8 | Time-varying, netem netns harness `time_varying_netns.sh` at `dc45d3d9`, ETHERNET, 270 runs, 5 reps (thresholds a DRAFT then) | V3 (goodput in the first 2 s after each loss step) PASS: `LB` rel_small 100.00% and rel_large 100.00%; `LD` p2 rel_small 98.36%, rel_large 100.00%; V4 `J` rel_small PASS; V2 VOID in 3 of 4 (too few samples after a step); two `LG_p10` V3 VOID | `time_varying/t1_dc45d3d9_20261102-1906` (netns run) |

### Rig (two Raspberry Pi 5, wired 1 GbE, ethernet profile): kept separate, not wireless

| id | what | result | row / directory |
|---|---|---|---|
| R1 | Karn deadlock after a delay step, `rel_small`, 8 reps, A `d2de7c3d` -> B `933da69a` | copies after delivery over the worst static phase 6.45% -> 0.63% (V1 FAIL -> PASS), NOFALSE FAIL -> PASS | `KS` |
| R2 | same, `rel_large` (1 MiB, 5 Hz, `TT_UDP_OFFLOAD=0`) | V1 0.48% -> 0.64% (limit 1.00%, A/A 0.45-0.90%), V3 100% | `KS` |
| R3 | down-step estimate (20 ms -> 1 ms) | A never follows the up-step (srtt stuck 2.2 ms); B reads 4.0-14.2 ms 12.5 s after the step back (gain 1/8, kept) | `KS` |
| R4 | repair-request storm on long paths, netns (ETHERNET) | copies after delivery 24.1-37.2% -> 0.70-0.91%; one registered FAIL: `wbe_small` ge5b4 one-way p99 57.6 -> 65.7 ms, shipped on the user's judgement | `ESD` |
| R5 | discovery-seeded first retry (50 and 100 ms each way), netns | timer requests per gap 25-58 -> 0.51-1.00; registered verdict FAIL (1 of 70 cells: 50 ms / 2% delivery 98.31 -> 97.41%); the 15-rep rerun is equal | `DSE` |
| R6 | Wi-Fi `tv` storms, rig | collapsed-timeout reps 25/60 -> 0/30; core gate v2 PASS 0/88 | `TVS` |

All R rows are TickLE against TickLE or against its own earlier build; nothing in this section is scored against DDS.
