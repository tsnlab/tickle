# Packet-train smoke, third build 9b4d0d0f: gate failed, 2 of 20 runs (2026-11-30)

**Setup:**
- `tc netem` on two Raspberry Pi 5s.
- Same 20-run smoke, same gate and same harness as the earlier rounds.
- Library: `ab/algo-impl` 9b4d0d0f, merged into `ab/wifi-adaptive-s1` as 925669a2.
- Raw data: `~/rig_results_safe/wtc_train3_20261130/`.
- The full run was **not** started.

## 1. Gate
**18 of 20 pass** (cfca6eeb: 17, 19535591: 14).

- **No blocks, no rejections:** in all 20 runs `train_block` is 0, `train_rejected` is 0 and `train_bad` is 0.
- **Clean:** N2 and P7 pass at both payloads and on both arms.

**Still failing:**

| run | delivered | final rate | queue trips | drop trips | notes |
|---|---|---|---|---|---|
| S1 1 MiB, forced MTU | **6/15** | 0.6 Mbit/s | 237 | 1 | |
| rate step 1 MiB, forced MTU | **14/15** | 14.5 Mbit/s | 64 | 19 | collapses to 0.8–1.4 Mbit/s between 25 and 36 s; back at 28.9 by 44 s, so it recovers now |

**AUTO on S1 1 MiB:**
- 15/15 delivered at 4.0 Mbit/s.
- No trains were sent: `train_samples` is 0, because the hybrid transport had not measured the reader yet.
- The gate allows that for AUTO.

## 2. The N2 floor check (1 MiB, one run each)

| build | delivered | final rate (Mbit/s) | drop trips | retransmitted |
|---|---|---|---|---|
| 448b685f | 15/15 | 28.4 | 35 | 893 |
| new, forced MTU | 15/15 | 198.0 | 43 | 1,126 |
| new, AUTO | 15/15 | 198.7 | 51 | 1,204 |

The new build retransmits 26–35 % more than 448b685f in this run. The 448b685f run in the previous round retransmitted 1,153, so with one run each this is within run-to-run spread. It is not conclusive either way.

## 3. S1 1 MiB, forced MTU: what the trace shows

**The first-round overrun is gone.** The first round now has 22 units in flight (`units_sent` 41, `held` 19), against 42 on cfca6eeb.

**But the measured round trip grows as the rate falls:**

| time (s) | rate (kbit/s) | rtt_last (ms) |
|---|---|---|
| 0.05 | 3,862 | 69 |
| 0.17 | 2,085 | 85 |
| 0.27 | 1,605 | 115 |
| 0.37 | 1,203 | 145 |
| 0.48 | 891 | 171 |
| 1.06 | 881 | 181 |

`rtprop` is 11.8 ms throughout. The rate stays at 0.5–2.1 Mbit/s for the whole run on a 4 Mbit/s link.

**The measured round trip equals the sender's own backlog, drained at the sender's paced rate:**

| build, S1 1 MiB | median rtt | median paced rate | median in flight | in flight / paced rate |
|---|---|---|---|---|
| **9b4d0d0f, forced MTU** | **174 ms** | 954 kbit/s | **13 units** | **175 ms** |
| 448b685f, forced MTU | 14 ms | 4,034 kbit/s | 4 units | 11 ms |
| 9b4d0d0f, AUTO | 19 ms | 4,037 kbit/s | 8 units | 19 ms |

On a 4 Mbit/s link, 13 datagrams paced at 0.95 Mbit/s would leave the netem queue in under 50 ms. So the 174 ms does not come from the link's queue.

**Why this collapses the rate:**
1. A fixed count of about 13 units outstanding, measured as a round trip, reads as 13 × datagram size ÷ paced rate.
2. The queue guard sees about 15× `rtprop` and cuts the rate.
3. The lower rate makes the reading longer still, and the loop repeats.

**Likely mechanism (inferred from the trace):** the acknowledgement arrives only after about 13–16 units, close to the new minimum train length K of 16.

**The guard still acts on an old reading:** in the longest stretch, `qover` stays on for 8 consecutive rounds (about 0.8 s) with an unchanged `rtt_last`.

**Not available:** `train_confirmed` is not printed on the RESULT line or in the RATETRACE, so it could not be read.

## 4. Proposal sent to the implementer
1. **Find what keeps about 13 units outstanding on forced MTU.** 448b685f keeps 4 on the same cell. Candidates: the acknowledgement cadence (a heartbeat or ACKNACK request per K or per 2K units), or the 2K-unit guard exclusion.
2. **Base the guard on queueing delay, not the raw round trip.** Use `rtt_last` minus the in-flight serialisation time at the paced rate, or take the round-trip sample from when the heartbeat that asks for the acknowledgement was sent.
3. **Expire `qover` on a stale sample** (point (c)). It is still visible here: 8 rounds.
4. **Then rerun the same smoke.**
