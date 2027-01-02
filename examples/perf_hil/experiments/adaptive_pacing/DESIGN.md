# Adaptive send pacing - design and acceptance criteria (draft, 2026-11-19)

Status: DRAFT, 2026-11-19. Branch `ab/adaptive-pacing`, off `ab/release-2.2.0`. The estimator and its model test exist
(section 10); the library integration is being written on this branch (section 11). Nothing is measured on a real link.
The option is opt-in and **off by default everywhere**; making it the WIFI profile's default is a separate decision for
the user, taken after the validation below.

User decisions of 2026-11-19, applied below: the option is `tt_LinkOptions.rate_control` (not `pacing_mode`); the
adaptive code is always compiled in and behaves exactly as before when `rate_control` is off or fixed (the wired gates
and the core gate prove that; no byte-identical-objects requirement); rate control is per link, with link-level
information pooled over all readers on the link (section 4.2 item 5).

Numbers written `[X]` or `[N]` are placeholders to be filled from the tc runs (Stage C oracle rates, rate-step test);
constants written `(initial)` are starting choices to be fixed by the userspace model and the tc runs, not results.

## 1. Problem

A large reliable sample (1 MiB = 723 units) leaves as one back-to-back burst, then its repairs leave as further bursts.
A link that carries less than the burst (a small queue behind a rate limit) drops most of it; the retransmissions drop
too. tc/netem, S1 (4 Mbit/s, queue 40), 1 MiB: 263,602 datagrams sent, 251,915 of them retransmissions, p50 5907 ms
against CycloneDDS 2514 ms. A fixed `pacing_rate` at 75 % of the carried rate fixes it (11,187 datagrams) - but only
when the user knows the rate, and on a real wireless link the rate moves. The aim is a pacer that finds the rate by
itself, keeps the queue short (TickLE is real-time: a standing queue is latency), and leaves everything that is not a
large unicast reliable sample alone.

## 2. What the code gives today (read 2026-11-19, `src/tickle.c`, `include/tickle/tickle.h`)

**The pacer** (`struct tt_Pacer`, "Send pacing"): one token bucket per link, kept as `until_ns`, the time its sends so
far finish at the pacing rate; `pace_charge()` adds every UDP datagram the context sends on the link (any kind, at the
seam); `pace_units()` lets a large sample's units go while backlog + cost stays within `burst_ns`, else the send cursor
stops and the scheduler resumes it at `pace_at_ns`; `pace_repair_allowed()` lets a retransmission go while the backlog
is within two bursts, else it is dropped and counted (`pacing_repairs_deferred`) - the reader asks again. Callers test
`node->pacing` first: a context with no paced link pays one branch. Small samples, discovery, summary, HEARTBEAT are
charged but never wait. Rate and burst are fixed at init (`tt_LinkOptions.pacing_rate`, `pacing_burst`, validated in
`validate_link_pacing()`).

**What comes back from the reader** (no field is missing for the signals below):
- `tt_AckNackHeader`: `seq_no` = cumulative ack (every unit below it received) and `bitmap` of the units still missing
  above it. For a large sample each *unit* (fragment) has its own `seq_no` (the repair code speaks of "every unit below
  its seq_no, the watermark"), so the watermark advance between two ACKNACKs of one reader is a count of delivered
  units, computed by `process_acknack()` / `large_order_begin()` already (`prev_ack` .. `seq_no`).
- Writer-side use of ACKNACKs already has a precedent: `record_peer_ack()`, `hybrid_note_nacks()` (loss windows),
  `large_order_begin()` (what the reader shows received).
- A reader sends an ACKNACK on a gap (immediately on a new gap, then on the retry timer) and **not at all on a clean
  stream** ("a healthy stream needs no ACKNACK at all"). The writer can ask for one: `tt_Publisher_request_ack()` /
  `solicit_ack_throttled()` send a HEARTBEAT with `tt_HEARTBEAT_FLAG_FINAL` clear, and the reader must answer with an
  ACKNACK whatever its gap state. No wire change.
- RTT: the *reader* times recoveries (`recovery_srtt_ns`, RFC 6298 fold, Karn); a Publisher has no estimate of its own
  (comment at `reliable_retry_interval_publisher()`). `tt_Context.announce_rtt_ns[peer]` is a first round trip to a
  context (announce to answer), usable as the RTprop seed.

**What does NOT exist, and is local state only (no wire change):**
- a writer-side send timestamp per unit (`struct tt_LargeRepair` keeps `resent_at`/`serial` for repairs only);
- a delivery-rate sample and its filters;
- a writer-side RTT sample (a solicited HEARTBEAT's send time against the ACKNACK that answers it).

**Verdict for step 1: delivery rate and RTprop can both be derived at the writer with NO wire change**, from (a) the
ACKNACK watermark, (b) writer-local send stamps, (c) a solicited HEARTBEAT where the stream is clean. The same facts
mean the design needs a positive-feedback source on a clean stream (section 4.2), which BBR gets for free from TCP's
per-packet ACKs and TickLE does not.

## 3. Idea (BBR-inspired, not BBR)

Do not read loss as congestion (on Wi-Fi most loss is radio, not queue), and do not fill the queue to find the rate.
Estimate two things and operate at the knee between them:

- `BtlBw`: the bottleneck's delivery rate, the **windowed maximum** of delivery-rate samples.
- `RTprop`: the propagation round trip, the **windowed minimum** of RTT samples (the RTT with an empty queue).

Pacing rate = `gain x BtlBw`, bounded by `[pacing_min_rate, cap]`; data in flight (units sent, not yet under the
watermark) bounded by `inflight_gain x BtlBw x RTprop` (the BDP). That holds the link at its delivery rate with an
almost empty queue. The difference from TCP: TCP buys throughput with a full queue; TickLE buys latency with an empty
one, and gives up the last few percent of throughput to keep it.

## 4. Mechanism

### 4.1 Where it applies
- Only on a link with `pacing_mode == tt_PACING_ADAPTIVE`, only for **unicast reliable large-sample units and their
  repairs** (the traffic `pace_units()` and `pace_repair_allowed()` gate today). `tt_LARGE_SAMPLES` builds only.
- **Bypass (never waits, still charged):** small samples, discovery announce/summary, HEARTBEAT, ACKNACK, calls,
  BEST_EFFORT data, broadcast/multicast. Charging them keeps the bucket honest; making them wait would put a large
  sample's queue in front of a small sample's latency, which is exactly what this design exists to prevent.
- Broadcast and BEST_EFFORT get no feedback, so they are not adapted.

### 4.2 Feedback (writer-local, no wire change)
1. **Send stamps:** every `K`-th unit of a paced send (K `(initial)` 8) records `{seq_no, send_ns, delivered_at_send}`
   in a small ring per link (`(initial)` 64 entries; sparse so that RAM stays small on embedded builds).
2. **Positive feedback:** while a paced large send has data in flight and no ACKNACK has arrived for one `RTprop` (or
   `(initial)` 10 ms before the first sample), the pacer sends one throttled solicited HEARTBEAT (`FINAL` clear) via
   `solicit_ack_throttled()`. At most one outstanding per reader; one small datagram per RTprop at most.
3. **Delivery-rate sample:** one per *round*. A round ends at the first feedback at which at least one RTprop has
   passed **and** at least `AP_MIN_SAMPLE_BYTES` (24 kB, `(initial)`) were delivered, or 8 RTprop have passed. The
   byte floor matters: on a few-frame BDP (4 Mbit/s x 20 ms = 7 frames) a sample over one RTprop is quantised by a
   frame to 15 % of the rate, and a max filter over such samples overshoots the link by that much for good (found in
   the model, section 10). The sample is `delivered / round time`; `delivered` is the watermark advance (plus what the
   bitmap shows received) x unit bytes. A round in which the pacer sent less than 80 % of its allowance
   (application-limited) only counts if it raises BtlBw.
4. **RTT sample:** a solicited HEARTBEAT's send time against the next ACKNACK from that reader. It can only be too
   long (the reader's poll delay, an unrelated gap ACKNACK arriving first), never too short, which the windowed
   *minimum* tolerates; the max filter tolerates the matching under-estimate of the delivery rate. Both errors are in
   the safe direction (rate a little low, BDP a little high); the probe recovers the former.
5. **Several readers on one link (link-level state, user decision 2026-11-19):** the bucket, the estimator and the
   rate are per **link**, not per reader. Every ACKNACK from any reader on the link feeds the one estimator:
   - *delivered* is pooled: each reader's ACKNACK advances that reader's own delivered count (watermark plus the
     received units its bitmap shows), the increment is converted to bytes and added to one link-wide cumulative
     delivered counter; a round's delivery-rate sample is the pooled bytes over the round, i.e. the **sum of the
     readers' delivery rates**. Unicast reliable sends of one sample to N readers cross the link N times, and the pooled
     sample counts all N copies, which is what the bottleneck carries;
   - *RTprop* is the **minimum over all readers' RTT samples** (the filter already is a min filter; a reader whose
     poll loop is slow only adds larger samples that it ignores);
   - the solicit: one solicited HEARTBEAT per RTprop goes to all matched readers (as `tt_Publisher_request_ack()` does),
     so every reader answers and every answer is a sample; the first answer gives the RTT sample;
   - the queue guard, drain and drop guards are link-level for the same reason: a queue is shared by all readers.
   Remaining limit (stated, not hidden): readers' feedback arrives at different instants, so a round can end between
   two readers' answers and its sample covers a partial set. The byte floor per round (24 kB) and the max filter keep
   that bounded; the model test (section 10) runs 1, 2 and 3 readers to check it.

### 4.3 State machine (per link)
- **START** (no rate remembered): rate = floor `(initial)`; RTprop seeded from `announce_rtt_ns` of the peer. Each
  round the rate doubles while delivery-rate samples still grow by 25 %.
- **PLATEAU:** three rounds without 25 % growth: BtlBw is found; go to CRUISE. Repairs seen in START (lost units
  during doubling) are expected and count as budget, not as a signal.
- **After idle** (the pacer sent nothing for 1 s, as between samples at 0.25 Hz): the send starts in CRUISE at the
  remembered BtlBw and probes after its first round, instead of starting over in START. The BtlBw filter ages in
  *active rounds*, so idle time does not empty it; a link that got slower meanwhile is caught by the queue guard.
- **CRUISE:** rate = BtlBw (the max over the last 8 active rounds). Every 8 rounds a probe round at 1.25 x BtlBw;
  a probe that raised the delivery rate by 10 % is followed at once by another at 2 x (the link got faster), else by
  a drain round at 0.75 x for the queue it made. RTprop is the min over 10 s of wall time (a property of the path).
- **Queue guard:** if `RTT - RTprop > queue_target` on two consecutive samples: stop probing, take the delivery
  rate of the round so far as BtlBw if it is lower, and **drain** at 0.75 x until RTT is back under half the target;
  queue_target = max(2 ms, RTprop / 4) `(initial)`. This is the real-time term: bound the queueing delay, not just
  the loss.
- **Rate-drop guard (fast down):** repairs > 50 % of the bytes sent in a round, or delivery rate below half of BtlBw
  for two rounds: set BtlBw to the latest sample at once instead of waiting for the max filter to age out.
- **In-flight cap (`ap_inflight_limit()`, 2 x BDP): specified, not used by the model.** Lost units would have to leave
  the in-flight count when the reader names them missing, which needs a per-unit state the model does not have. The
  model holds the queue with rate pacing and the guards alone; whether the cap is needed is decided on the Pis.
- **Floor and cap:** `pacing_min_rate` (default `tt_LINK_RATE_MIN`) and the cap `pacing_rate` (default `link_rate`),
  so an adaptive link can still be told "never above this".

### 4.4 Repairs and completion
- Repairs are charged to the same bucket and go **ahead of new units** within it (today's order); the deferral
  threshold scales with the adaptive burst. A sample's completion time is bounded below by `size / BtlBw`; sending
  faster only converts the excess into loss, so the target is that bound plus a few RTprop.

## 5. API (opt-in, zero = today)

```c
#define tt_RATE_CONTROL_OFF      0U  // the default: see "compatibility" below
#define tt_RATE_CONTROL_FIXED    1U  // send pacing at pacing_rate, as today
#define tt_RATE_CONTROL_ADAPTIVE 2U  // find the rate: this document
struct tt_LinkOptions {
    ...                          // existing fields unchanged, in place
    uint8_t  rate_control;       // tt_RATE_CONTROL_*; 0 = see below
    uint64_t rate_min_rate;      // ADAPTIVE only: the floor, bits/s; 0 = tt_RATE_MIN_DEFAULT (100 kbit/s) or the cap
    uint32_t rate_queue_ns;      // ADAPTIVE only: queue-delay target; 0 = max(2 ms, RTprop / 4)
};
```
Names: the user's `rate_control`; the two tunables are named `rate_min_rate` and `rate_queue_ns` (not `pacing_*`), so
that every adaptive-only field reads as belonging to `rate_control`; `pacing_rate` and `pacing_burst` keep their names
and meaning.
- **Compatibility (the zero value).** `rate_control == tt_RATE_CONTROL_OFF` (0) does not mean "no pacing"; it means
  "what the existing fields say", so every existing program is unchanged: `pacing_rate` set (neither 0 nor
  `tt_PACING_OFF`) is FIXED at that rate; `pacing_rate == 0` is the profile's (T1S: FIXED at 75 % of `link_rate`; the
  other profiles: not paced, as now); `pacing_rate == tt_PACING_OFF` is not paced. An explicit `FIXED` requires a
  `pacing_rate` (0 = the profile's, which must then exist, else rejected). After resolution `rate_control` holds the
  concrete mode (OFF, FIXED or ADAPTIVE), as `pacing_rate` already holds the concrete rate.
- Under `ADAPTIVE`, `pacing_rate` is the **cap**; 0 = `link_rate`. `tt_PACING_OFF` with ADAPTIVE is rejected.
  `pacing_burst` keeps its meaning (the bucket depth in bytes on the wire, 0 = 4 frames); the bucket's rate follows the
  estimator.
- `validate_link_pacing()`: `rate_control` is in {0, 1, 2}; `rate_min_rate` and `rate_queue_ns` only with ADAPTIVE;
  floor >= `tt_LINK_RATE_MIN` and <= the cap; `rate_queue_ns` at least 100 us; ADAPTIVE only in a build with
  `tt_LARGE_SAMPLES` (the feedback it reads is the large-sample send's), else `tt_RET_INVALID_ARGUMENT`.
- The WIFI profile's default stays off. The user guide says "on Wi-Fi set `rate_control = tt_RATE_CONTROL_ADAPTIVE`"
  only as a plan until the Pi results exist (section 8); no result is claimed before then.
- The code is always compiled in (user decision); with OFF or FIXED the send path takes the branches it takes today.
- Counters (`tt_Context`): rate samples taken, solicitations sent, queue-guard trips, rate-drop trips, current BtlBw
  and RTprop (read-only), so a run can be diagnosed.

## 6. Failure modes (what can go wrong, and what covers it)

| Mode | Effect | Cover |
|---|---|---|
| Rate drops (Wi-Fi rate step down) | the max filter holds the old BtlBw for its window; queue builds, loss | queue guard and rate-drop guard (section 4.3); acceptance step test |
| ACK compression / reader poll jitter | delivery samples spike high | interval >= RTprop; solicited replies only; max filter fed only by samples over a full interval |
| Reader slow (CPU), not the link | looks like a low rate | accepted: sending faster would not help; the rate recovers by probing |
| Clean stream, no ACKNACK | no feedback, rate cannot rise | solicited HEARTBEAT (4.2 item 2); cost one small datagram per RTprop |
| Several readers on one link | per-reader samples mix | v1 one reader; sum rule stated, to be validated |
| Several TickLE writers on one link | each probes; bandwidth shared roughly | not addressed in v1; documented |
| RTT inflated by reader | BDP too big | min filter; error is in the safe direction |
| First sample late (RTprop unknown) | START too slow or too fast | seed from `announce_rtt_ns`; START cap |
| Probing causes a drop | one extra loss burst per probe | probe is 1.25 x for one RTprop only; queue guard |

## 7. Acceptance criteria

Nothing is claimed until each row is measured. `[X]`, `[N]` come from the Stage C runs and the rate-step run.

| # | Criterion | How |
|---|---|---|
| A1 | `rate_control` off or fixed (every profile by default): wire identical, bytes and times, to the parent; ETHERNET/T1S/TSN/WIFI unchanged | `tests/wire_identity_send_pacing.sh` against the parent, plus the wired gates |
| A2 | Core gate v2 (158 deciding comparisons): 0 WORSE, adaptive off | rig core gate |
| A3 | Wired DDS comparison: no LOSE that the parent did not have | the 136/14/0 campaign, adaptive off (unchanged path) |
| A4 | Rate-step 30 -> 4 -> 30 Mbit/s (tc, 1 reader): BtlBw within 25 % of the carried rate within `[N]` s after each step; queue delay bounded; no run lost | tc time-varying schedule, Pis |
| A5 | Within `[X]` % of the Stage C **oracle** (best fixed pacing_rate per profile class) on 1 MiB / 128 KiB p50 and p99, same cells | tc cells, >= 10 reps each, A/A noise rule |
| A6 | No LOSE against Fast DDS or CycloneDDS in any tc cell (M1, M2, S1, S2; be_small, rel_small, rel_large 128 KiB, 1 MiB) | the Stage A/B/C scoring |
| A7 | Small samples and be_small: no regression (they bypass the pacer) | same cells, adaptive on vs off |
| A8 | Datagram count at 1 MiB / S1 within `[X]` x the oracle's (no retransmission storm) | counters |
| A9 | Unit tests: estimator converges on synthetic rate steps, queue bounded, floor/cap honoured; every `validate_link_pacing()` bound refused and accepted | `tests/test_adaptive_pacing.c`, mutants as for `test_send_pacing.c` |
| A10 | Context size delta and send-path size delta reported for the three builds (the adaptive code is always compiled in; no byte-identity requirement) | `size`, `sizeof(struct tt_Context)` |
| A11 | 2 and 3 readers on one link (link-level pooled estimate): the aggregate rate follows the link, the queue stays bounded, no reader starves | model test (section 10), then Pis with 2 and 3 reader processes in one namespace |

## 8. Validation the Pis need once Stage C is done

1. **Rate-step test** (A4): a tc schedule 30 -> 4 -> 30 Mbit/s inside the netns pair, 1 MiB at 0.25 Hz, 60 s, adaptive
   vs oracle vs default, >= 10 runs; the existing wifitc harness plus a netem-schedule driver.
2. **Cell sweep** (A5-A8): M1, M2, S1, S2 x {be_small, rel_small, rel_large 128 KiB, 1 MiB}, adaptive on, against the
   Stage A/B/C data (same link, same DDS arms), 10 pooled runs per deciding cell.
3. Core gate v2 and the wired DDS comparison with adaptive off (A2, A3) - the ordinary release checks.
4. Estimator-trace run: one 1 MiB per profile with the counters dumped, to compare the estimator's BtlBw/RTprop with
   the calibrated carried rate and ping RTT.

## 9. Open for the user
- Whether adaptive rate control becomes the WIFI default (only after A1-A8 and A11).
- Decided 2026-11-19: option name `rate_control`; always compiled in; per-link pooled multi-reader state.

## 10. Userspace model (step 3, 2026-11-19)

`src/pacing_adaptive.h` is the estimator as plain C (nothing in the library includes it yet);
`tests/test_adaptive_pacing.c` drives it with a synthetic link (FIFO queue with a byte limit behind a rate schedule,
10 ms each way, a reader that reports what arrived and, through the solicit's last-sent unit, what is missing, a writer
that repairs what is named missing). It is a MODEL: the thresholds in it are what the design needs of the estimator on
an idealised link, not a performance claim; real numbers come from the Pis (section 8). What it showed, and what it
changed in the design:

- First version: BtlBw overshot the link by the frame quantisation of its samples and kept a full queue (mean 102 ms at
  4 Mbit/s with 186 repairs). Fixed by the byte floor per round and the drain rounds (section 4.2 item 3, 4.3).
- A step 30 -> 4 Mbit/s collapsed BtlBw to a tenth of the link and never came back: probing 1.25 x every 8 rounds could
  not climb out. Fixed by chaining probes while they succeed (2 x) and a success threshold of 10 %.
- Restarting in START after every idle period overshot on every sample (11 % repairs at 30 Mbit/s); remembered-rate
  restart removed it.
- The model also lost a sample whose tail was lost, until the solicit carried the writer's last sent unit: in TickLE
  that is the HEARTBEAT's `last_seq_no`, so the reader names the tail missing. The solicited HEARTBEAT is therefore
  not only a feedback source but how a lost tail is found.

Result on the final model (4 Mbit/s queue 40: 1 MiB every 4 s; 30 -> 4 -> 30 Mbit/s bulk): mean queue delay 2.4 ms and
no repair on the 4 Mbit/s link; BtlBw within 25 % of the link after the start in 1.0 s, after the drop in 0.24 s, after
the rise in 0.24 s; the unpaced control, same link, resends 87 % of what it sends. The model's unpaced control
completes a sample faster than the oracle fixed rate (2445 ms against 3042 ms at 4 Mbit/s) and no slower than the
adaptive pacer's 2367 ms: unlike the real tc runs (5907 ms), the model's writer has no retry-interval slowness, so the
model says nothing about the size of the real gain. Mutants: removing the queue guard or the probing fails a check;
removing the drain rounds (gain 100 %) does **not**, so the drain is not shown to matter in this model.

## 11. Implementation (2026-11-19, branch `ab/adaptive-pacing`)

What is in the library, all behind `tt_LinkOptions.rate_control == tt_RATE_CONTROL_ADAPTIVE` and always compiled in:

- `include/tickle/pacing_adaptive.h`: the estimator (`struct ap_pacer`), plain C.
- `struct tt_RateControl rate[tt_MAX_LINK_COUNT]` at the end of `tt_Context`: the estimator, the link's pooled delivered
  bytes, the unit size, and the solicitation bookkeeping. `struct tt_PeerAck` gains `rate_units` (what a reader's last
  ACKNACK showed it holds).
- `pace_charge()` (the seam: every datagram on the link) counts into the estimator; `pace_repair_allowed()` counts a
  repair that goes; `rate_acknack()` (from `process_acknack()`) turns a reader's ACKNACK into delivered bytes and an RTT
  sample; `large_paced_count()` keeps one solicitation in flight while a paced large send runs;
  `solicit_ack_throttled()` records where the next answer falls; `rate_sync()` gives the bucket the estimator's rate.
- Options and validation: `resolve_link_rate_control()`, `validate_link_pacing()`; the zero value is what `pacing_rate`
  says, so existing programs are unchanged (`tests/test_rate_control.c`).

Two defects the real stack showed that the synthetic model had hidden, both fixed and kept as tests: a loopback run
(2 readers, `TT_RATE_CONTROL=adaptive`, 1 MiB) delivered nothing because the rate collapsed to a few kbit/s - (1) a
unit was counted as the average datagram on the link, which the solicitations and ACKNACKs (90 bytes each) pulled
down to a fraction of a frame, so every delivery read as a fraction of what it was (now only datagrams of at least half
a frame count: `test_control_datagrams_are_not_units`); (2) a round's length followed the round trip alone, 7 us on a
loopback, so a round held a frame or two (now at least `AP_MIN_ROUND_NS`, 1 ms). After the fix the same loopback run
delivers 5 of 5 samples to both readers; the ramp from the 1 Mbit/s start costs about 10-20 ms of latency per sample
there (baseline about 1 ms), which a real link at 4-30 Mbit/s does not show this way. This is a functional check on one
host, not a measurement.

Known limits: the first ACKNACK read after a solicitation is taken as its answer even when it was sent for another
reason, a round trip that can only be too short (a low RTprop; the queue guard then holds the rate down, not up); the
delivered count reads the watermark plus the received units the bitmap names, so units received above the reader's
highest missing unit show up one ACKNACK later; `btlbw_bps` can read above the cap on a loopback (the rate itself is
clamped to the cap).

## 12. Validating on the Pis (commands; nothing here has been run on a Pi)

Harness: `examples/perf_hil/experiments/wifitc/` (this branch has `ab/wifi-tc` merged). New in it: the arm `tickle-ad`
(`tickle-ad-c<Mbit/s>` capped) which sets `TT_RATE_CONTROL=adaptive` for the `large` and `node_d100` programs,
`RATE_STEP`, `READERS`. See `wifitc/ADAPTIVE_PLAN.md` for the plan and `wifitc/wtc_chainD.sh` for the chains. Build and
ship the binaries of this branch first: `examples/perf_hil/experiments/t1pi/t1pi_build.sh`.

1. **S1 stage (ADAPTIVE vs the DDS stacks, one reader):**
   `OUT_BASE=$HOME/rig_results_safe/wtc_adaptive_$(date +%Y%m%d) examples/perf_hil/experiments/wifitc/wtc_chainD.sh s1`
2. **All four profiles, 1 MiB and 128 KiB, and the small cells (no regression):** `... wtc_chainD.sh all`
3. **Rate step 30 -> 4 -> 30 Mbit/s:** `... wtc_chainD.sh step`
4. **2 and 3 readers on the link:** `... wtc_chainD.sh readers`

Each run writes `<run>.near`, `.far` (and `.far2`, `.far3`), `.steps` for the rate step; the RESULT lines carry
`rate_control`, `rate_bps`, `btlbw_bps`, `rtprop_ns`, `rate_rounds`, `rate_queue_trips`, `rate_drop_trips` for the
estimator. Score as the earlier tc stages did (WIN/TIE/LOSE against each DDS stack, A/A noise rule, state the exact link
settings in every row).

## 13. The S1 failure of b9587eaa on the Pis, and what was found (2026-11-20)

Symptom (`wifitc/results/ADAPTIVE_S1.md`): at 1 MiB the estimate ended at the 100 kbit/s floor with `btlbw_bps` 0 in every run,
0-2 of 15 samples delivered; `rtprop_ns` read 0.01-4.5 ms on 10 and 40 ms paths.

Reproduced in the model before the fix (`tests/test_adaptive_pacing.c`, scenarios "S1-like, 1 % loss" and "M2-like, 3 % loss":
1 MiB every 6 s for 60 s, the reader reporting a watermark and a bitmap and by itself at its retry timer, the first report after
a solicitation read as its answer): old estimator, M2-like: **1 of 10 samples, the rate at the 100 kbit/s floor, 1407 queue
trips**; S1-like: 10 samples but a queue of 90 ms on average and 135 drop trips. The same scenarios with the fix: 10 of 10 and
10 of 10, mean queue 1.0 ms and 1.3 ms, no run at the floor.

Causes, in the order the evidence showed them, each fixed and tested:

1. **Round trip from the solicitation.** A report sent for another reason before the answer read as the answer, a round trip
   shorter than the path; the minimum filter kept it, and the queue guard (round trip over that minimum) then saw a queue on every
   sample. Now the round trip is the time from a unit's send to a report that shows that unit (or a later one) received -
   never shorter than the path (`ap_note_delivered_units()`, `test_the_round_trip_is_from_unit_send_times`), the guard reads the
   least of the last two samples against a target that is at least two units of send time, and `top_units` counts the units
   missing in front of a held one so that losses do not make every sample longer.
2. **A solicitation storm** (found on a loopback, not in the model): a large send asked for a report as soon as the last was
   answered, thousands a second, each 156 bytes on the wire, which the bucket charged. At a slow start (1 Mbit/s) or at the floor
   that is more than the rate: the data starved (a loopback run delivered 0 of 5 with 29,072 datagrams sent, 907 after the
   fix and 4 of 4 delivered in three runs), and on the Pis a rate that fell to the floor stayed there. Solicitations are now
   at least `max(round trip, 1 ms, two units of send time)` apart (`ap_solicit_gap_ns()`), about 5 % of the rate.
3. **Rounds with nothing delivered were samples of 0.** A round now needs delivery to end; sending a second with none restarts
   the search from the start rate; a guard trip lowers BtlBw to at most a quarter in one step; BtlBw 0 in CRUISE restarts the search
   (`test_adaptive_pacing`: "floor" and "outage" cases).
4. **A counter of "repairs the bucket let go" leaked** (a repair allowed and not sent was never consumed) and swallowed the
   stamps of the units that followed; it is now a flag consumed by the next data datagram.

Not verified: the Pis. The model, the unit tests and a one-host loopback pass; `wifitc/wtc_chainD.sh s1` on the tc links is
the check, the quick test being 15 of 15 delivered at 1 MiB in every cell.

## 14. The quick test of 7f9aff89 on the Pis, and the second round (2026-11-20)

Quick test (1 MiB, 1 rep, tc links): delivered of 15 - M1 15 and 6, M2 8 and 5, S1 6 and 11, S2 9 and 7; `rtprop` 0.02-0.07 ms on 10 and
40 ms paths in half the runs; `btlbw` 0 with the rate at the cap or at the 1 Mbit/s start; 33-50 thousand retransmissions in four runs.
The model of section 13 did not show it. A trace on a loopback did (`tt_RATE_TRACE`, one line a round: per-round delivered, round trip,
rate, counts), and the model now has what it lacked: a tail-dropping netem queue at 10 and 40 ms, independent and Gilbert-Elliott
bursty loss at the M1/M2/S1/S2 settings, readers that report by their retry timer and **leave out of their bitmaps what they named
within a round trip and a half**, and a **watermark that jumps over units nobody held**. What was found:

1. **A watermark jump read as delivery.** When a sample is evicted or given up, the reader's watermark passes its units at once; the
   count advanced by hundreds of units, a megabyte "delivered" in one ACKNACK, the estimate ran to its cap, the cap lost most of it, and the
   guards then took BtlBw to 0 - the pattern of the Pi runs (rate at the cap, BtlBw 0, retransmissions in the tens of thousands). The
   model with a jump every 5 s: the old estimator runs to the 100 Mbit/s cap on a 4 Mbit/s link with 75 % repairs. A count past what was sent
   cannot be delivery: the excess is a jump and is left out for good (`ap_on_feedback()`, `test_a_watermark_jump_is_not_delivery`).
   A jump smaller than the data in flight cannot be told apart; one such costs a short spike, not a collapse.
2. **Reports were as late as the send cursor.** The solicitations were sent from the send cursor, which wakes once per datagram; with a
   run of 44 units (68 kB) at a few Mbit/s that is once every few hundred ms. A report that late reads as a round trip of the interval,
   the queue guard drained, the send slowed, the next report was later: a spiral to the floor, seen in the trace (the round trip sample equal
   to the round's length, the rate falling by a quarter a round). Solicitations now go out on a timer while a large send runs
   (`rate_solicit_timer()`), and the queue target and the solicitation spacing are set by what a report can resolve - four units or one
   data datagram of send time at the pacing rate (`ap_report_resolution_ns()`), whichever is more.
3. **Units per datagram.** A run of n units is one datagram of n frames: the units are now counted from the wire size
   (`wire / unit_wire`), not one per datagram; delivered bytes are held units x the unit size (an average of datagram sizes was ten to
   forty times too large with runs).
4. A try without the queue guard (the round trip no longer steering the rate) failed in the model - queue 55-110 ms, 20-26 % repairs, the rate
   at the floor on S1/S2 - and was dropped; the guard stays, with the larger target.

Model checks that are looser than before, as a consequence of the larger target: the mean queue delay of a single reader on 4 Mbit/s is
below 20 ms (was 10), the 2 and 3 reader runs below 20 ms (was 15), the rate on a 4 Mbit/s link with watermark jumps below 50 Mbit/s.

**Reading a Pi run from one run.** The `large` build of `t1_build_node.sh` now sets `tt_RATE_TRACE`: the near and far files hold one
`RATETRACE` line per round (`t_ms`, round length, delivered bytes and rate, bytes sent and allowed, BtlBw, rate, state, phase, RTprop, the
last round trip sample, held/top/sent unit counts, jump units), and the RESULT line carries `rate_stall_restarts`, `rate_rtt_samples`,
`rate_units_sent`, `rate_held_units`, `rate_top_units`, `rate_jump_units`, `rate_delivered_bytes`. A healthy run: `held` follows
`units_sent` within the data in flight, `jump` stays small, `rtprop_us` is above the path's round trip.

**Is the estimator the right design?** See the answer given with the hand-back of this round: it has four estimates (delivery, round
trip, queue, loss) that all read one noisy feedback (an ACKNACK that counts samples, units and repairs in ways that change with loss,
eviction and runs), and each of the two failures found since the first Pi run was one of them misreading that feedback. A smaller design
- the delivery rate from the watermark alone, a loss-based AIMD on the share of repairs, no round trip steering - has fewer ways to be wrong
but, as the try in item 4 showed in the model, needs something to bound the queue on a link that tail-drops late.

## 15. Pi quick test 3 (a4db29f4) and the third round (2026-11-20)

Quick test 3 (1 MiB, traced): delivered 15, 14, 15, 15, 15, 15, 12, 14 of 15 (M1, M1, M2, M2, S1, S1, S2, S2); no run at the floor; S1 p50
2.3 s against the oracle's 2.37 s. Left: (1) `rtprop` microseconds in 5 of 8 runs; (2) the jump counter non-zero in nearly every trace line;
(3) the rate swinging from 250 kbit/s to the cap a round, 2000-5000 retransmissions a run.

1. **`rtprop` of microseconds.** The trace of S1 shows it: the sample was taken when `top == units_sent` - the newest sent unit - 562 us
   after its send on a 10 ms path. `top` was held plus the units the bitmap names missing; a solicitation's HEARTBEAT carries the
   writer's last sequence number, so the reader names every unit up to it that it has not received, **including units still in flight**, and the unit
   at `top` was one sent a moment ago. Now the round trip is read from the watermark alone (every unit below it is received, for
   certain; `test_the_round_trip_reads_the_watermark_only`), only where the watermark moved by at most four units or two data
   datagrams (a repair that closes a gap moves it over units sent long before: Karn's rule;
   `test_a_repair_is_no_round_trip_and_one_bad_sample_is_outvoted`), and the estimate is the median of the filter's bucket minima, so
   one early bad sample is outvoted by the others. Delivery still reads the count with the bitmap window (the watermark alone moves in jumps at
   each repair's arrival and the estimate followed them: in the model the M1 retransmissions went from 150 to 5600).
2. **The jump counter** is cumulative: it was non-zero in every line after the first. What it counts is real and small: the last short
   fragment of a sample is a sequence number and not a stamped unit, so the watermark runs about one unit per sample ahead of the
   stamped units (8-19 units in 15 samples, as seen). `jump_events` (new) counts the reports that did it. It is not a defect of the rule, which
   fires for a jump of hundreds of units and costs a unit or two here.
3. **Swings.** (a) START doubled three rounds past a link before it saw it: it now holds at 1.25 times its best round on the first round that
   does not grow (`test_start_does_not_run_past_the_link_and_a_spike_is_capped`: on a 4 Mbit/s link it peaks at 16 Mbit/s, 4 times the
   link). (b) A round's delivery is read at most 1.5 times the rate it was sent at, so a watermark that moves at a repair's arrival is not read
   as four times the link. (c) A drain lasts at most four rounds: the round trip that ends it is now rarer. The cap on the rate is still the user's
   `pacing_rate` (the WIFI profile's `link_rate`, 1 Gbit/s, if unset): **on a link with a small queue set the cap near the link**.

**Regressions, stated.** Reading the round trip from the watermark alone and only from small advances gives the queue guard fewer
samples, so a standing queue is longer-lived and the round trip estimate can follow it up: in the model the single-reader step test (4 to 30 Mbit/s)
now follows the rise in 3.0 s (0.25 s before), and **with three readers it does not follow the rise within 16 s** (1.7 s before; recorded as
`KNOWN LIMIT` in `tests/test_adaptive_pacing.c`, not as a check). The mean queue delay of the single-reader 4 Mbit/s case is 25.7 ms (12.6 before); the
checks are loosened to 30 ms. On the model's tc links (M1/M2/S1/S2: 1 MiB every 4 s for 68 s) all four deliver 14-17 of 17 samples with
repairs of 116-989 against the 95 % oracle's 113-727 and datagrams within 1.04-1.1 of it, a result the previous round also had (the model did not
reproduce the Pi's failures in either round).

**An honest read.** Three rounds on the Pis each removed a failure and the model has not predicted the next one; every one of them was one of the
estimator's signals misreading the ACKNACK. See the recommendation with the hand-back.

## 17. Root cause of the rate variation (Pi quick test 4 of 04cd1473) and the fixes (2026-11-20)

Quick test 4: 15 of 15 in six of eight runs, S2 12 and 13; per-round rate swings between 0.7-1 Mbit/s and the 1 Gbit/s cap (max/min rate: M1 1453 and
1000, M2 1000 and 1000, S1 20 and 18, S2 429 and 6536); 13.8-32.9 thousand datagrams against about 10.8 thousand needed; final `rtprop` 248-263 ms on 10 and 40 ms paths.
Analysis of the traces of the eight runs (`RATETRACE` lines of the `.near` files; the scripts are the `a2.py`-`a4.py` quoted in the hand-back):

| cause | count | runs |
|---|---|---|
| START doubles the rate in rounds where the sender had nothing to send (the pacer sent under 80 % of its allowance: control traffic between samples) | 96 doublings; 81 of the 84 rounds at more than 8 x the link were app-limited | 8 of 8 (the three profiles M1, M2, S2 reach the 1 Gbit/s cap; S1 does not) |
| repairs at the cap: at 1 Gbit/s the next gap's repairs go out at that rate (3.5 MB in 350 ms in M2r2, 8 Mbit/s of it delivered) | follows from the row above (retransmissions 490-21500) | 6 of 8 |
| stall restart: a second of "sent, nothing delivered" (the sent bytes included repairs and control) resets BtlBw to 0 and the rate to 1 Mbit/s | 35 | 8 of 8 |
| drop-guard resets to a noisy sample (down to a quarter of BtlBw) | 13 | 6 of 8 |
| queue-guard drains on a contaminated sample (2.1 s in M2r2: rtprop 42 -> 209 ms) | 6 | 3 of 8 |
| START doublings in delivery-limited rounds (the ramp, entered again after each restart) | 133 | 8 of 8 |

The first row is the root cause: a link that carries a 1 MiB sample every 4 s is idle most of the time, an idle round has nothing delivered and
little sent, and START read "no verdict" as "double". The rate ran to the cap during every idle stretch; the next sample and its repairs went out at 1 Gbit/s
into a 4-30 Mbit/s link, rounds delivered nothing, and the stall restart (which forgot BtlBw) started the ramp over: the 0.7-1 Mbit/s lows.

Fixes (`include/tickle/pacing_adaptive.h`): (1) a round that was application-limited holds the rate in START (no doubling, no stall count); START never doubles past twice the
best delivery rate it has seen (`AP_START_CEIL_PCT`). (2) A stall needs at least eight data units sent in the round (`AP_STALL_MIN_UNITS`): repairs and control
traffic are not data; and a restart keeps a quarter of what was known instead of forgetting it. (3) A guard trip lowers BtlBw to at most half of it in one step (was a
quarter). (4) A round trip sample above 1 s, or above 16 times the estimate once there are three, is dropped (`AP_RTT_MAX_NS`, `AP_RTT_OUTLIER_X`);
a factor of 4 was tried and blinded the queue guard (a queue of a few times the path is the signal: the multi-reader model went to 70-80 ms of queue).

Tests that fail on `04cd1473` and pass now (`tests/test_adaptive_pacing.c`): the replay of the Pi trace of M2r2 (round lengths, delivered bytes and app-limited flags of its first
64 rounds, fed to the estimator at the rate it chose: before, the rate runs to the 1 Gbit/s cap, 6.1 times twice the best delivery seen, and swings 16 times after START; now
peak 112 Mbit/s, never more than twice the best delivery, 6 times after START); idle rounds do not raise the rate (before: 1 Mbit/s to 1 Gbit/s in 40 idle rounds); control traffic for 2 s is no
stall; and the 3-reader rise is followed (before: never; now 2.0 s). The replay uses the recorded inputs, not a simulated link, and takes the rate it feeds the round from the estimator's
own choice, so it cannot reproduce what the real sender then did; the S2r2 replay of its first 120 rounds shows no violation before or after (its variation of 6536 x comes later in the run).

Variation metric (max/min rate after START): replay M2r2 16 -> 6, S2r2 5 -> 5; model tc links (M1/M2/S1/S2) deliver 17/17/17/15 of 17 with repairs 477/966/129/746. The target
of at most about 5 x after START is met on S2r2's first 120 rounds and not on M2r2 (6 x).

## 18. Pi S1 v5 (68d4174a): the fall-back to 1 Mbit/s was a false stall restart (2026-11-21)

Classified from the RATETRACE lines of `wtc_adaptive_20261120_v5`. M2 128 KiB fell to exactly 1000 kbit/s in 10/10 runs
(S2 10/10); `stall_restarts` was 2-9 per run on M1, M2 and S2 (5-10 at 1 MiB). State START, rate 1000, bw 1500 (150 % of
1000) is `ap_restart_search`, not a guard.

Cause: the stall test measured `now - round_start`, and the round starts at the previous round's end, so the idle gap
between two samples (3.4 s in the traces) counted as time sent with nothing delivered. The first feedback after the next
sample's first 8 units (nothing delivered yet) satisfied "1 s, 8 units, 0 bytes" and the restart forgot the rate.

Fixes: the stall clock runs from the last delivery news or the first data send into an empty pipe (`stall_start_ns`);
START begins at cap/16 (1..8 Mbit/s) when a cap or link_rate is set; a probe that raised delivery by 5 % (was 10 %) is
followed by another. Without the false restarts, the 3-reader rise after a link step no longer got rescued by a restart,
which the probe change fixes. Test: the idle-gap check in test_adaptive_pacing (fails on 68d4174a, passes now).
Cause table (v5 traces, 128 KiB unless noted):

| Observation | Evidence | Cause |
|---|---|---|
| M2 falls to 1 Mbit/s, 10/10 runs (S2 10/10, M1 and S1 none by the fall-back test) | rate exactly 1000, state START, bw 1500 = 150 % of 1000 | stall restart (`ap_restart_search`), not a guard |
| `stall_restarts` 2-9 per run (M1, M2, S2), 5-10 at 1 MiB | RESULT counters | the stall fired at about every sample |
| round 5 ends 3572 ms after round 4 | RATETRACE t_ms | an idle gap lies inside one round |
| why it fired | stall test used `now - round_start` | the gap counted as time with nothing delivered; the first feedback after the next sample's first 8 units (none delivered yet) met "1 s, 8 units, 0 bytes" |
| new run or sample did not use the remembered BtlBw | `ap_restart_search` keeps 1/4, START begins at 1 Mbit/s and doubles once per round of at least 24 kB (about 200 ms at 1 Mbit/s) | slow START from a low start rate |
| per-round changes of 3x or more after reaching half the link: 17-74 per cell, all of them in START after a restart, none in CRUISE (max 8x, p95 2-5x; a few 19x) | v5 traces, c3 analysis | the same restarts (8x down, doubling up) |
| rate 50-370 Mbit/s on the 29.7 Mbit/s links at 1 MiB (M1, M2), state START throughout | rounds of 12-14 ms read 52-76 Mbit/s; every restart re-ran START and overshot | repeated START overshoot after restarts; the delivery reading of short rounds on a link with a queue is above the link until the queue is full (not fixed, to be read from quick6) |

Damping: the model run now checks that the pacing rate never changes by more than 8x from one step to the next after 5 s
(`max_step_x100`); in the traces every change of 3x or more came from a restart. Not measured on the Pis.

## 19. Pi quick test 6 (5de6f40b): what was left (2026-11-21)

quick6 (stall fix of 5de6f40b): 128 KiB stall_restarts 0, no fall-back to the floor, M1 p50 42 / p99 98 ms (DDS 55-91 /
92-126), M2 p50 75-92 ms (DDS 100-106), 15/15 in all 16 runs. Three things left, read from `wtc_adaptive_quick6` (RATETRACE
in the .near files, RSTATS in the .far files):

| # | Observation | Evidence | Cause |
|---|---|---|---|
| 1 | 1 MiB M2 r2: 180.8 Mbit/s on a 30 Mbit/s netem link (limit 100), 47,623 datagrams, 36,353 retransmissions, p99 2.4 s; `drop_trips` 0, `queue_trips` 0 | reader: `rx_loss` 7321/10842, `repair_duplicate` 7234; rounds 12-17 read 41-90 Mbit/s (520 kB in 46 ms) while the sample as a whole went at 19 Mbit/s | (a) the delivery reading of a round is bursty (the watermark passes the units a reader held in jumps) and the max filter takes the burst for the link: START doubled to 91, then 180 Mbit/s; (b) it then stayed there for 48 s: the 1 MiB sample leaves in 46 ms, so every later round is application-limited, START holds in those, and the drop guard ran in CRUISE only |
| 2 | stall restarts at 1 MiB: S2 r2 round 27 (1); none found in S1 r1 | rate 7.8 -> 4.9 -> 2.9 -> 1.5 -> 0.7 Mbit/s in four rounds, RTT 389 ms against rtprop 128 ms | not a false stall: a real collapse after a START overshoot (queue of 390 ms, loss storm), the drop guard halving BtlBw until 700 kbit/s; the same causes as 1 and 3 |
| 3 | 128 KiB S1 r1: final BtlBw 0, rtprop 152 ms against a 10 ms path | rtprop and `rtt_last` unchanged for 10 rounds; BtlBw 0 after the quiet rounds | (a) the first round trip sample was taken in the queue that the START rate (8 Mbit/s since 5de6f40b, on a 4 Mbit/s link) built, and Karn's rule (watermark advance of more than 4 units) rejects every later one, so RTprop never recovered; (b) the quiet round between two samples aged the BtlBw filter (8 rounds), emptying it |

Fixes: START ends on a loss storm (repairs above 50 % of a round's bytes while the rate is more than twice what the round
delivered: BtlBw comes down and CRUISE starts - in application-limited rounds too); the watermark reaching the last unit
sent is a round trip sample whatever its advance (the path is empty then); the quiet round between samples (more than 8
RTprop, application-limited, no higher reading) does not age the BtlBw filter. Tests: `check_quick6_causes()` in
test_adaptive_pacing.c (each of the three fails on 7bd44e2b).

Tried and dropped: a delivery sample capped by the average over a window of 8 RTprop. In the model it read the START ramp
as BtlBw (M1 p50 312 -> 1008 ms, M2 413 -> 2675 ms, S2 12 of 15 samples) - removed.

Not measured on the Pis. Open: the first round after a burst still reads above the link before the loss exit fires (one
or two samples at the first 1 MiB), and the START rate of cap/16 (8 Mbit/s) is above a 4 Mbit/s link.

## 20. Pi quick test 7 (74df5385): what the loss exit broke, and what stayed (2026-11-21)

quick7 (`wtc_adaptive_quick7`, 1 run per cell x2): fixed 1 MiB M2 overshoot (peak 61/53 Mbit/s, retx 945/340, p99 0.64/0.99 s),
stall restarts (1 in 8 runs), 128 KiB S1 BtlBw (4.0/4.1). Regressed: 128 KiB M2 p50 188/183 ms, p99 303/453 (v6 86/161; DDS
100/106). Still weak: 1 MiB S2 (46 Mbit/s on a 4 Mbit/s link, swing 31x/11x, p99 6-9.5 s), 128 KiB S1 rtprop 153 ms.

| # | Observation | Evidence | Cause |
|---|---|---|---|
| 1 | 128 KiB M2: rate 5-10 Mbit/s of 30, never 80 % of the link; `drop_trips` 2 | r1 round 8: the tail of a sample, 1.7 kB sent, all of it repairs, reading 2.9 Mbit/s against a rate of 9.7 -> BtlBw 11.5 -> 5.7, state CRUISE from round 9; CRUISE then climbs by one 1.25x probe every 8 rounds (a sample is 3-4 rounds) | the START loss exit of 74df5385 fired on any round of mostly repairs when rate > 2 x reading: true of every tail round, whatever the volume. The recovery in CRUISE is slow, so one false exit costs the run |
| 2 | 1 MiB S2: START to 46 Mbit/s on a 4 Mbit/s link, 21 drop trips, 1 stall restart, swing 31x | r1 rounds 19-26: readings 9-23 Mbit/s (412 kB in 142 ms) on the 3.97 Mbit/s link; held total at the end is right (10813 of 10845), the readings are not | the readings are lumpy: the watermark waits at a hole and passes all units held above it when the repair arrives, and the bitmap cannot show them before (the ACKNACK names only missing units). START doubled on them: 8 -> 16 -> 25 -> 46 Mbit/s. The loss exit then fired a round late each time |
| 3 | 128 KiB S1/S2: rtprop 153 / 48-268 ms against 10 / 40 ms | S2 r1: rtprop 142175 us from round 2 on, unchanged for the run; `rtt_last` follows only at the tail | the first samples are taken in the queue that the START rate (8 Mbit/s, above a 4 Mbit/s link) builds; later reports advance the watermark by more than 4 units, so no clean sample comes. The tail sample of 74df5385 is no help: the last unit sent waits behind the queue |

Fixes: the START loss exit needs at least a sample's worth of repairs in the round (24 kB) - a tail is a few kB; START does not
grow in a round whose repairs are above 25 % of its bytes (at least 24 kB), it counts as a round that did not grow (three of
them end START) and holds the rate at no more than it is; RTprop is never above the announce round trip to the reader
(tt_Context.announce_rtt_ns, an idle measurement, fed at every ACKNACK). Tests: `check_quick7_causes()`
(each of three checks fails on 74df5385).

Not done: the START rate of cap/16 = 8 Mbit/s is above a 4 Mbit/s link and below a 30 Mbit/s one, and the link cannot be known
before the first round; a smaller start slows M, a larger one queues on S. Not measured on the Pis. The announce round trip
errs long (it includes a flush wait) but is taken as a minimum, so it can only lower RTprop; it carries no serialisation time
of a data frame (about 3 ms at 4 Mbit/s), so RTprop on S can read a few ms under the path of a data unit.

## 21. Decision (c) of 2026-11-21: one more bounded iteration on v7 (7c6e4fe3)

v7 full S1 (`0b608977`): 50/37/1/24 against the fixed 95 % arm 65/31/0/16; the only LOSE is 128 KiB M1 p99 against Fast DDS (98.4 vs
91.9 ms); 128 KiB M2 p50 +31 % and 1 MiB M2 p50 +39 % / p99 2.1x against the oracle; 1 MiB S2: 19 stall restarts in 7 runs, swing
up to 84x, one run delivered 9/15; 1 MiB S1: 7 restarts, datagrams 1.32x the oracle. No wire change.

| Change | Cause | Test (each fails on 7c6e4fe3 unless noted) |
|---|---|---|
| START from the user's prior: a cap below the 1 Gbit/s default (pacing_rate or link_rate the user set) starts at half of it; the first full round decides: delivering 60 % of what was sent - believed, CRUISE with a probe at the run gain (no doubling START); less - START goes on from the measured rate (x1.25). No prior (cap at the default): unchanged, 8 Mbit/s | START at cap/16 = 1-8 Mbit/s made every 128 KiB first sample slow on a 30 Mbit/s link (M1 p99 98 vs 92 ms: the 6 ms of START) although the user had said what the link was | `check_next_causes()` (iv): 15 Mbit/s under a 30 Mbit/s prior, right prior -> CRUISE above 25 Mbit/s (fails on 7c6e4fe3), wrong prior (4.3 Mbit/s delivered) -> START at under 7 Mbit/s (passes on both: a guard), no prior -> 8 Mbit/s (guard); (v) the model, 4 Mbit/s link under a 30 Mbit/s prior against none: same samples, median and queue (guard; the numbers are equal: 2248 ms, 23 ms) |
| A stall is no report at all: the clock restarts at every ACKNACK (any report is a live path) and at a send into an empty pipe; checked at every send (`ap_check_stall`): 8 units in flight and silence for max(1 s, 8 RTprop) | the old test ran in `ap_on_feedback`: a report that showed nothing new after 1 s was a stall, though the reports were coming - 19 restarts in 7 runs of 1 MiB S2, each followed by a doubling START | (i) five seconds of reports showing nothing: no stall (fails: 1); the 4b idle-gap check now sends into the silence for the real stall; 4b's live-report check (fails: 1) |
| Repairs sent in the last 2 RTT are waiting for their answer: no stall while they are (until 4 windows) | a hole being repaired is not a dead path | (ii) a repair 10 ms ago excuses a silent window (a guard: 7c6e4fe3 has no send-side stall; it fails if the rule is removed) |
| After a stall the search resumes at half the last CRUISE rate, in CRUISE, with probes at 110 % (no run gain) for 16 rounds, instead of START from the bottom | each restart re-ran the doubling START and overshot; the next restart followed | (iii) a stall at 20 Mbit/s -> CRUISE at 10 Mbit/s with damped probes (fails: no stall at all there) |
| `rate_units_held` counts the units up to the start of the last word the ACKNACK carries | (3) below | `test_rate_control`: three words, one hole at position 5: held 100 + 128, not 105 (fails: 105) |

(3) What the ACKNACK carries above the watermark, read in `send_acknack_skipping()` and `rate_units_held()`: the watermark `seq_no` and
`bitmap_words` words of bits for the units *missing*, cut at the reader's highest relevant bit (the highest it holds, or the last
sequence number of the latest HEARTBEAT); every position up to it is told, a bit set for missing and none for held. The writer
used only the highest *set* bit, so the units a reader held above its last hole counted all at once when a repair moved the
watermark over them (the lumps of 9-23 Mbit/s on S2's 4 Mbit/s link). The number of words also tells the highest relevant bit to
64 units, so the units up to the start of the last word are known held, a lower bound that never over-counts. That needs no wire
change and is in. Not in: the units between that and the reader's highest (up to 63): not on the wire. Narrow ACKNACKs (a new
gap's range, low_bit > 0) leave positions below low_bit as zero bits that mean not asked and not held; the formula cannot tell
them from full ones, an over-count it already had.

Not measured on the Pis.

## 22. The prior-anchored experiment (2026-11-22, base 6b05d93c)

quick9/v8 (arm B: the cap is the right prior; arm C: a 30 Mbit/s cap on the 4 Mbit/s links): B is about the fixed 95 % arm on M1
and on the slow links, but worse than A on M2 (128 KiB p50 165 ms against an oracle of 79; 1 MiB p50 523 / p99 1.1 s against
367 / 488; 26 stall restarts in 2 runs); C is bad at 1 MiB (delivery down to 4/15, p99 25-55 s, swing up to 181x). The adaptation
hurts when the prior is right, and backs off too slowly when it is wrong. The decision: the cap the user sets is the expected
bandwidth (the guideline: set it to what you expect), and the library takes 95 % of it. No wire change.

| Change | Cause | Test (fails on 6b05d93c unless noted) |
|---|---|---|
| With a prior (a cap below the 1 Gbit/s default) the state is ANCHOR: the rate is 95 % of the prior from the first datagram - no half-prior START, no doubling, no CRUISE probes; the ceiling is 95 % of the prior (the cap of the estimator is set to it), nothing above | the half-prior START and the CRUISE after a verified prior kept searching and probing a link the user had described; a right prior was only as good as the search | `check_anchor_causes` (a): START at 28.5 Mbit/s under 30, and no raise above it with delivery at twice the rate |
| Decrease on congestion only: the queue guard (RTT above RTprop by its target twice) takes the rate to 80 %, and no recovery while the queue is there; low delivery - under 60 % of what the previous round sent - for 3 rounds takes it to 80 %; neither is loss | a loss exit (repairs above half the bytes) and the CRUISE drop guard read random and bursty Wi-Fi loss as congestion: the M2/S2 misreading | (b) a fifth of every round repairs and a tail of repairs: the rate stays at 28.5, state ANCHOR; (c) the queue takes it to 22.8, it stays there while the queue does, comes back after (the last part passes on 6b05d93c); (d) two low rounds: no change, three: 80 % |
| Recovery: a tenth a round, up to the ceiling, while the queue is clean (`draining` off) | a decrease that is not undone keeps the rate under the link | (c) |
| Floor: 25 % of the prior (`AP_PRIOR_FLOOR_PCT`) while the prior is believed; the floor reached with congestion still there is a wrong prior | a rate that falls to the minimum floor starves the repairs and the samples | (g) the clamp of the estimator goes to 7.5 Mbit/s, not 100 kbit/s |
| A wrong prior is found within the first rounds and the rate steps down to the measured delivery x 1.05, in CRUISE with gentle probes under the ceiling: two low rounds in a row among the first 4, a loss storm (repairs above half the bytes, at least 24 kB, at more than twice the delivery), or the floor with congestion | arm C: the 30 Mbit/s cap on a 4 Mbit/s link never left its cap | (e) 4 Mbit/s delivered under 30: CRUISE at 4.2 Mbit/s after four rounds; (f) a storm: CRUISE at the round's delivery (both pass on 6b05d93c, which went to the measured rate too: guards); (h) the model: 30 Mbit/s on a 4 Mbit/s link finds the link within 2 s, completes the same samples with the same median and queue as no prior |
| The stall clock restarts at a send after a quiet spell (200 ms): a stall is silence while sending | the model of a right prior fell to the floor at its second sample: units of the last sample were still unanswered, the first send after 6 s of quiet found the last report 6 s old - a stall (the same false stall as v5, by another door) | (i2) fails on 6b05d93c; (h) right prior on M2-like 3 % loss: rate never below 28.5 Mbit/s (fails: 5.4), p50 395 ms against 579 without a prior |

The ceiling and the floor are fractions of the prior; the user's own `rate_min_rate` still applies (the clamp takes the larger).
Without a prior (the cap at the 1 Gbit/s default) nothing changes: arm A. Not measured on the Pis. Known: ANCHOR has no
estimate of the link above the prior, so a link faster than the user said is never found; that is the guideline (set it to the
expected bandwidth), a slow probe to 100 % was left out.

## 23. Pi quick test 10 (32e2a6c2): the ratchet of the right prior, and the wrong prior that was not seen (2026-11-22)

quick10: arm B (right prior) fixed M2, equal to the fixed 95 % arm on M1 and S1, 0 stall restarts; one collapse (1 MiB S2 r2: rate
3.8 Mbit/s -> 100 kbit/s in about ten rounds, 2 of 15 delivered); arm C (30 Mbit/s prior on 4 Mbit/s links) at 1 MiB on S1/S2:
delivery 8-15 of 15, p99 5-35 s, swing 285x.

| # | Observation | Evidence | Cause | Fix / test (fails on 32e2a6c2) |
|---|---|---|---|---|
| 1 | B S2 r2: rate 3800 -> 1000 -> 674 -> 100 kbit/s, 18 queue trips and 2 stall restarts with no queue | rounds 7-33: rtt 147, 147, 94, 144, 107 ms against an rtprop of 42; every trip took the rate to 80 %; round 33 is the floor (1000 = 25 % of 4 Mbit/s); round 34 is CRUISE at 1284 | (a) the round trips that tripped the guard were tail samples (the watermark reaching the last unit sent, accepted whatever its advance since 74df5385): after a recovery they are the time of the repair, not a queue; (b) at the floor with `draining` still set the wrong-prior rule fired (`at_floor && (low || draining)`) and stepped to the measured delivery x 1.05 - under the floor - into CRUISE, which has no floor and whose guards go on cutting: this is the path that bypassed AP_PRIOR_FLOOR_PCT | (a) a tail sample feeds the queue guard only when no repair went out in the last two round trips (RTprop still takes it); test (1) - fails: the guard got the samples. (b) the floor needs two low-delivery rounds to be a wrong prior, a queue alone never is; test (2) - fails: state CRUISE at 950 kbit/s |
| 2 | The decrease on `drain` with no real fall in the held units; BtlBw follows the falling paced rate | rounds 9-33: samples 2.8 -> 1.0 Mbit/s equal to the paced rate; `bw` follows it | in ANCHOR the queue guard cut at its first trip (two samples in a row) and the wrong-prior step took its measure from deliveries made at a rate the library had lowered itself: delivery at the paced rate says nothing of the link | a queue is congestion on a believed prior only when it lasts into a second round (`AP_ANCHOR_QUEUE_ROUNDS`; the guard only flags it); recovery waits for a round without one; the wrong-prior step needs low delivery against what was sent (the existing 60 % of the round before) - the measure is never delivery at a paced-down rate; test (c): one round of a queue does not decrease, a lasting one does (fails: 22.8 Mbit/s after one) |
| 3 | C at 1 MiB on S1/S2: 8-15 of 15 delivered, p99 5-35 s, swing 285x; the prior never seen to be wrong | S2 c30 r2: samples 24-30 Mbit/s on a 4 Mbit/s link in 42 ms rounds (150 kB per round), 721 of 722 units "held" in 0.5 s; `drop_trips` 42 | the reader leaves out of the bitmap of its answer the units it named within the last round trip and a half (their repairs are on the way, `answer_ack_request`); the count of units held took them as received, so at 70 % loss the delivery read was the rate of the requests and equal to the paced rate: no low round, no wrong prior | on a believed prior the units of the repairs sent in the last round trip (at the rate of the last two rounds, when repairs are a quarter of the bytes and at least 24 kB) are taken off the held count before it is used; `ap_note_repair` now also stamps `last_repair_ns` (the send path says "repair" to `ap_note_send` never, so the 2 RTT excuse of the stall rule was dead). Test (3): 400 units shown held, 300 of them repairs in the last round trip: 100 (fails: 400) |

Tried and left out: the same subtraction without a prior. In the model's multi-reader runs, whose reader leaves nothing out,
it under-read the delivery (a drop of 2.1 s and a rise of 7.6 s against 0.9 and 2.7), so it is in ANCHOR only; the search
without a prior (arm A) reads as before.

Test (4) of `check_quick10_causes` - the model with 30 Mbit/s on 4 Mbit/s, 1 % loss and a reader that omits - passes on 32e2a6c2
as well and is a guard. Not measured on the Pis.

## 24. The exact rate-step run (2026-11-25): a probe lost at the quiet round, and a cut made good one probe in eight

Report `WIFI_ADAPTIVE_RATESTEP_EXACT_2026-11-25.md`: after the step up (4 -> 30 Mbit/s) ADAPTIVE took 36 s to recover at 128 KiB (DDS 2 s, the
fixed rate 4 s; p50 102 ms against 43), and after the step down (30 -> 4) 17 s at 1 MiB (CycloneDDS 3 s; phase maximum 18 s).

| Change | Cause | Test (fails on ae5c192a) |
|---|---|---|
| A probe running when a round that was application-limited **and quiet** (more than 8 round trips: the gap before the next sample) ends is carried over, for up to 3 such rounds, instead of being scored a failed probe; the next full round judges it. A probe that raised the delivery rate still goes on at the run gain, application-limited round or not | at 128 KiB a sample is about 5 rounds: the probe at 1.25x succeeds, the run doubles, the sample ends, and the quiet round after it (3.8 s, sample 58 kbit) failed the probe - DRAIN at 0.75 BtlBw, so the run began again at each sample and BtlBw rose 4.05 -> 4.8 -> 9.0 -> 9.05 -> 10.2 -> 11.9 -> 13.4 Mbit/s (+1.3x a sample); at 1 MiB a sample is 28 rounds, several probe/run cycles fit in it | `check_ratestep_causes` (1): a running probe survives the quiet round (phase PROBE, rate 16 Mbit/s; was DRAIN at 6) and goes on to more than 20 Mbit/s at the next round (was 9); a probe nobody judges for five quiet rounds is still dropped (a guard) |
| Two drop trips within 4 rounds (a cascade) set `fast_probe`: the next probe comes at the next round (it was after 8), its first gain is 110 % (a cut that was right costs a tenth more, not a quarter), and the first probe that finds nothing clears it. One trip does not | the drop guard cut 3.8 -> 1.9 -> 0.95 Mbit/s in two rounds on the 4 Mbit/s link (a quarter of it) and the probe came every eighth round, 0.6-0.86 s each at that rate: 6 s of waiting, 8 s at a quarter of the link, a phase maximum of 18 s | (2): two rounds of mostly repairs set `fast_probe` (was not); a fluid 4 Mbit/s link, rounds of 0.7 s, from 0.95 Mbit/s: 3 rounds (2.1 s) to 3 Mbit/s (was 10 rounds, 7.0 s); one trip leaves it off (a guard) |

What the model did not do: reproduce the 36 s. The model (128 KiB every 4 s, 4 -> 30 Mbit/s at 20 s) recovers in 8 s with or without the change - it has
no feedback in the quiet gap, so its probe is not scored there - and is kept as a guard (`check_ratestep_causes` (3)); the two causes are tested on
the estimator with the rounds of the Pi trace. The limit of the 3-reader rise in the model's step run is now 5 s (it was 3): that time is chaotic in the probe
cadence (2.7 s on ae5c192a, 3.2 s with this change, 4.2 and 8.8 s with other settings of the cadence tried, 0.2-2.5 s for the other readers' counts) and
no setting is better in any other number; nothing else in the model moved (the right-prior, wrong-prior and queue-guard checks of the earlier
sections are unchanged and pass). The prior-anchored mode is untouched (no probes there); the carry and the fast probe act in CRUISE, so a wrong prior
that has stepped down gets them. Not measured on the Pis.

## 25. Re-validation of 1054f2ff (2026-11-25): the 1 MiB rate step that never recovered

`WIFI_ADAPTIVE_NEXT_REVAL_2026-11-25.md`: the 128 KiB fix works (recovery after the step up 36 s -> 8 s, p50 102 -> 49 ms). 1 MiB rate step, run 2 of 5: 5 of 12
samples delivered in the 4 Mbit/s phase and 1 of 11 after the step up, ended at 2.2 Mbit/s, 8,425 retransmissions.

Trace of the failed run (`RS/rl1m/rel_large/M1/r2_tickle-ad_A.near`, step down at about t = 44.2 s, step up at 88.2 s):

| When | What the rounds show | Cause |
|---|---|---|
| t = 48.5-49.2 s, rounds 256-270 | probe, drain, probe, drain every round at 5.8-9.4 Mbit/s on a 4 Mbit/s link; readings of 6.9-8.6 Mbit/s from 26 kB per 30 ms | `fast_probe` (probe at the next round, set by a cascade of two drop trips) taking lumpy readings of a standing queue for successes |
| t = 49.8-63 s, rounds 272-284 | loss, then drop trips halve BtlBw 7.7 -> 3.8 -> 1.8 -> 0.9 Mbit/s; rounds of 0.3-3.2 s | the overshoot above |
| t = 63-67 s | the probes climb back to 8.6 Mbit/s, a 1.28 MB round at 9.5 Mbit/s on the 4 Mbit/s link | probing from a BtlBw that a lump had set above the link |
| t = 70-117 s, rounds 304-315 | **one round a sample**: 3.1-4.0 s long, bytes 1,111,974 = 723 units every time, sent 53 % of the allowance (rate x 4 s) - every round "application-limited"; the rate stays at 4,302 kbit/s after the step up at 88 s, and the carried probe holds 4,732 for 3 rounds | the reports showed no progress until a sample was whole (the first hole's repair is deferred behind the paced send), so a round held the whole period, the idle half included; the rate of such a round is diluted and its app-limited flag always true, and a probe needs a round that is not application-limited: **no probe could begin** |

Changes (all on the CRUISE path; the prior-anchored mode is not touched):
- **`fast_probe` is removed.** It probed every round on lumps; the re-validation measured the 17 s -> 13 s it bought within noise and the cost above (arm A static: drop trips 26-69 against 7-19, retransmissions 987-2,189 against 262-781 on 1 MiB S1; queue trips on M1 about 3x). The carry of a running probe over the quiet round (the 128 KiB fix) stays.
- A round that delivered a whole sample at once (196,608 bytes or more) is read over the time from its first data unit to its end, not over the gap before it: its rate and its application-limited flag are the sample's. And a probe is due after 8 s, once two rounds have passed, when the round was such a one.

Not changed, though the trace shows it: the queue guard's counter stays at 1 from round 254 to the end of the run (no round trip sample renews it). Resetting it in a round without a new sample made the model's S2 run collapse to the floor (100 kbit/s), so it is left.

Tests (`check_ratestep_causes`): (2) the failed run's frozen state - one round a sample on a fluid link that rises 4 -> 30 Mbit/s after four samples: the rate reaches 20 Mbit/s 2 rounds after (1054f2ff: never, 4.3 Mbit/s after 20 rounds) - fails on 1054f2ff; (2c) twelve lumpy rounds after a cascade begin no more than two probes (a guard: passes on 1054f2ff, whose fast probes cleared themselves in this construction, not as on the Pi). The cut-recovery test of 1054f2ff is gone with `fast_probe`.
Limits moved: the replay of M2r2 may swing 11x after START (10x: the carry that makes the 128 KiB fix runs a probe on, 10.4x); the pooled readers' rise 5 s (it moves between 1 and 9 s with any change of cadence).

Static regressions of 1054f2ff (1 MiB, arm A, no prior): the extra drop trips, retransmissions and M1 queue trips are what `fast_probe` explains (more probes, each an overload); the S1 p99 of 4,024 ms is within the 2.8-5.8 s that ae5c192a showed in quick10, so it is not shown to be a regression. Not measured on the Pis.

## 26. DRAFT (2026-11-26, not committed): following a changing bandwidth faster - causes, candidates, model comparison

Analysis only: the library (448b685f) and the tests are untouched. Evidence: `WIFI_ADAPTIVE_VARYING_BW_2026-11-26.md`, RATETRACE of
`wtc_varybw_20261126` (3 runs a cell, step times from the `.steps` monotonic markers, which share the clock of the RATETRACE lines);
the offline model comparison is a scratch harness outside the repository (`~/tmp_build/exp`: the model of test_adaptive_pacing.c with a
rate schedule, and a copy of pacing_adaptive.h with the candidates behind `-DEXP_*`).

### 26.1 Why the rate is wrong, from the traces

Time-weighted by round length, all runs of the cell pooled, by what the rate and BtlBw were doing (`rate / capacity`, capacity = netem rate x 0.991):

| cell | within 0.7-1.3 | over 1.3x: BtlBw itself stale-high in CRUISE | over 1.3x: probe or run (rate = gain x BtlBw) | under 0.7x: BtlBw itself low (cut by a guard, climbing back) | under 0.7x: drain |
|---|---|---|---|---|---|
| P5a 128 KiB | 19.6 % | **33.4 %** | 3.8 % | **28.2 %** | 11.2 % |
| P5a 1 MiB | 48.8 % | 7.2 % | 0.9 % | **30.8 %** | 12.3 % |
| P7 128 KiB | 40.2 % | **22.7 %** | 6.7 % | 20.7 % | 6.7 % |
| P7 1 MiB | 44.9 % | **19.9 %** | 1.9 % | 24.3 % | 8.9 % |

(the rest is "other", 0-4 %). So over capacity is mostly **a BtlBw that was not brought down**, and under capacity mostly **a BtlBw that a guard cut too far
and that then climbs slowly** - not the probes themselves.

**Over capacity after a step down, 128 KiB** (P5a r1, step 30 -> 10 Mbit/s at mono 6,544,031,850; rounds 8-14): the first sample after the step is
read exactly (round 12: 9,990 kbit/s, round 14: 9,999 kbit/s - the capacity), yet BtlBw stays at 30,542 and the rate at 60,995 (the carried 2x run
of the last probe) for **8.0 s of the 10 s phase**; the first cut comes at round 14 (+8.05 s): the queue guard (it needs two round trip samples over
the target, and one sample a 4 s sample is all it gets) takes BtlBw to 15,271 and the rate to 11,453, still 1.15x. Second down step the same: BtlBw 29,881 held
at rounds 27-28, halved to 14,940 at round 29 (+7.93 s). The causes are in the estimator:
- *the filter window*: since quick test 6 a round that is application-limited and reads no more than BtlBw neither enters the filter nor ages it (a 128 KiB
  sample every 4 s emptied BtlBw otherwise). Round 12 is flagged application-limited (it sent 90 bytes: the sample's data left in the quiet round before it
  and sits in the bottleneck queue, delivering at the link rate) - so the correct reading of the new capacity is ignored by the one rule that would age it;
- *the evidence*: the round trip samples that feed the queue guard are accepted in 25 % of the rounds at 128 KiB and 13 % at 1 MiB on the Pi (the watermark advances by more than 4
  units a report), 85 % / 76 % in the model; the guard needs two, so one sample a sample period means two periods = 8 s;
- *the carried run* (1054f2ff) keeps 2x BtlBw in force across the idle gap: rate 61 Mbit/s on a 30 Mbit/s link before the step, and again in P6 128 KiB after the
  step up (rounds 71-77: rate 46-60 Mbit/s for 8 s, BtlBw 25 -> 30 Mbit/s).

**Slow to follow a step up, 128 KiB** (P6 r1, 4 -> 30 at mono 6,553,304,275; P5a r1 step 2, 10 -> 30): BtlBw rises by one probe a sample or less - P6 rounds 57-69: BtlBw
19.9-20.7 Mbit/s for 12 s (+0.96 s to +12.9 s), rate = BtlBw, every sample read at the rate it was sent at (delivery = rate says nothing of the headroom);
the next probe is due after 8 rounds, a 128 KiB sample is 3-4 rounds including the quiet one, so one probe every 2-3 samples (9-12 s): +12.98 s (round 71),
and the run gets to 30.4 at +16.97 s. P5a: 10 -> 30 reaches 0.7x in **6.0 s** (4 of 8 up steps), 10 s once, and **never within the 10 s phase** twice (11.9 s under 0.7x).
The limit is the probe cadence in rounds against a flow of 3-4 rounds a sample, and the 1.5x cap of a sample at the rate in force.

**Under capacity at 1 MiB after a step down** (P5a r1 step 3, 30 -> 10 at about 30 s, rounds 173-206): the first reading is right (round 178: 10,167) and BtlBw is halved
to 14,944, then a single 13 ms round reads 20,357 (a lump) and BtlBw goes back to 22,838; the drop guard then halves it each round on 6-9 Mbit/s readings: 8,108,
5,198, 3,898, 2,924 kbit/s by +1.05 s = **0.29x capacity**, and it stays there until the next sample's first round (+4.4 s), when the run gain takes it to 10.1 in 0.15 s.
14-21 such cuts below 0.7x per run (P5a 1 MiB 17, 17, 20; P7 1 MiB 14, 18, 21), clustered 0.1-1.2 s after each down step (30.7-31.1, 49.9-51.1, 70.6-71.2 s).
The down reaction itself is fast (0.0-0.5 s to the band); the cost is the over-cut and the wait for the next sample to probe. The model does not reproduce this
(no lumps): P5a 1 MiB under 0.7x is 3 % in the model, 43 % on the Pi.

### 26.2 Candidate designs

| | what | wire | cost | risk | in the model |
|---|---|---|---|---|---|
| (a) train | the first part of each sample sent as a train, capacity read from its dispersion | **not without a wire change**: the writer sees only when reports arrive; the reader's receive times are not on the wire. A variant with no wire change: dense solicitations (about 10 of 156 bytes at 2 ms spacing per sample) and the growth of the held count between two reports - unproven, the counts are lumpy (26.1) | a train of 30-50 kB is a burst into a 100-packet queue; dense control traffic at every sample | the same lumps that break the round readings break a 2 ms dispersion | oracle bound only (the model knows the link): 128 KiB step-up recovery 4.1 -> 0.2 s, nothing else moves - the only candidate that helps **up** |
| (b) shorter window / decay | BtlBw aged by stretch, not by round: a stretch (the rounds between quiet gaps) of at least two saturated rounds (the pipe held at least what the round delivered) that reads under 0.7 BtlBw replaces it; or BtlBw halved when delivery stays below the rate | yes | a counter and a max per stretch | a lump or a short stretch cuts BtlBw (the over-cut of 26.1) | B: P5a 128 KiB unchanged, P7 128 KiB median 1.12 -> 1.30; the 2-reader rise 9.8 s (that time is chaotic); no gain alone |
| (b') backlog-corrected app-limited flag | a round whose pipe held at least what it delivered is not application-limited, whatever it sent in the round | yes | one comparison; the in-flight count is already kept | lumps count as saturated readings: the M2r2 replay swing 19.6x (limit 11x) | E: **P5a 128 KiB median 1.41 -> 1.00, in +-30 % 35 -> 55 %, over 1.3x 56 -> 31 %**; P7 128 KiB 43 -> 34 % in band; 1 MiB neutral |
| (c) faster down on delay | the queue guard trips on one sample when the queue is at least 3x its target (it needs two) | yes | none | a round trip sample delayed by a repair trips it (quick test 10: 18 trips with no queue); the tail hygiene covers tail samples, not regular ones | C: P5a 128 KiB median 1.41 -> 1.06, in band 35 -> 44 %, over 1.3x 56 -> 41 %; P7 128 KiB 43 -> 53 % in band, over 1.3x 42 -> 32 %; **every existing model check passes** |
| (d) gated up | a probe only when the queue is empty and delivery is at least 90 % of the rate; run gain 1.5x when there is queue evidence | yes | two comparisons | slows every rise: the 128 KiB step-up of the existing model 8 -> 24 s (the Pi's 24 s), mean queue delay up in 3 existing checks | D: P5a 128 KiB over 1.3x 56 -> 36 %, but 4 existing checks fail; **rejected** |
| (e) more frequent probes | a probe every 3 or 4 rounds (it is 8) | yes | none | the queue delay of the pooled-reader checks 25-41 ms (limit 20), a watermark-jump run that collapses | F: no change in the 128 KiB step-up (4.1 s), 2-4 existing checks fail; **rejected** (the lesson of fast_probe) |

### 26.3 Model comparison

The model as it is does not reproduce the Pi: it accepts a round trip sample in 76-85 % of the rounds (the Pi 13-25 %) and reads no lumps. Calibration: with one round trip
sample in 12 accepted (`-DEXP_SPARSE=12`) the 128 KiB P5a run reads median 1.41, 35 % within +-30 %, 56 % over 1.3x (Pi: 1.15, 31 %, 44 %) and P7 128 KiB 43 % / 42 % (Pi 50 % / 27 %): the
128 KiB behaviour is reproduced, the 1 MiB over-cut and the 24-36 s step-up are not (the model's 128 KiB step-up takes 4 s, 4 -> 30 Mbit/s). Offline results in the sparse model, 3-4 patterns,
one run each (schedules of the real runs: P5a and P5b 30 <-> 10 Mbit/s with 20 s and 60 s periods, P7 the seed 20261126 walk, P6 the 5 s dip, a 4 -> 30 step; M1 link, 1 % loss, queue 100):

| design | P5a 128 KiB: median / in +-30 % / over 1.3x | P7 128 KiB | 128 KiB step 4 -> 30: recovery | existing model checks failing |
|---|---|---|---|---|
| current 448b685f | 1.41 / 35 % / 56 % | 1.12 / 43 % / 42 % | 4.1 s | 0 |
| (c) | 1.06 / 44 % / 41 % | 1.07 / 53 % / 32 % | 4.1 s | 0 |
| (b') | 1.00 / 55 % / 31 % | 1.09 / 34 % / 48 % | 4.1 s | 1 (M2r2 replay swing 19.6x) |
| (b) | 1.41 / 35 % / 56 % | 1.30 / 38 % / 49 % | 4.1 s | 1 (the 2-reader rise 9.8 s) |
| (b) + (b') + (c) | 1.00 / 66 % / 25 % | 1.07 / 48 % / 36 % | 4.1 s | 1 (the replay swing) |
| (c) + (b') | 1.00 / 66 % / 25 % | 1.28 / 41 % / 47 % | 4.1 s | 1 (the replay swing) |
| (d) | 1.10 / 51 % / 36 % | 1.10 / 37 % / 47 % | 4.2 s | 4 (128 KiB step up 24 s, queue delay) |
| (e) every 3 rounds | 1.41 / 35 % / 56 % | 1.12 / 43 % / 42 % | 4.1 s | 4 |
| (a) oracle train | 1.41 / 35 % / 56 % | 1.08 / 44 % / 43 % | **0.2 s** | 0 |

The model gives completion p50 within 5 ms of the current (83-87 ms for the candidates that help, fixed 95 % 76 ms) - the model's absolute latencies are not the Pi's (47 against 105 ms on P5a), so
no latency claim is made from it. What it **cannot** show: lumps in the delivery readings (the cause of the 1 MiB over-cut), the quiet-gap feedback of the Pi (the 24-36 s step-up), the Pi's
round trip sample sparsity beyond the one calibrated parameter, repairs delaying a round trip sample (the risk of (c)), and the interaction with a real link's loss and queue.

### 26.4 Recommendation

- **Rejected on the evidence**: (d) gated up (it reproduces the slow rise), (e) more probes (queue delay, a collapse), and (b) alone (no effect).
- **Candidate for a change**: (c) the one-sample queue cut, **with corroboration** - the same round's delivery under 90 % of the rate - since the one risk it adds is the repair-delayed round trip sample that
  made 18 false trips in quick test 10, which the model cannot test; it is wire-compatible, passes every existing model check, and moves the 128 KiB sawtooth from 56 % to 41 % of the time over 1.3x.
  Collapse to expect and test first: a ratchet of cuts on a link that is fine - the test is lumpy and repair-delayed round trip samples injected into a steady CRUISE (the rate must stay), like the
  frozen-state test of section 25; the cut is bounded (BtlBw not under half, a drain of 0.75), so a collapse needs repeated trips.
- **Not for 2.2.0**: (b') has the larger effect (median 1.41 -> 1.00 on the 128 KiB sawtooth) but fails the swing guard and counts lumps as saturated readings - it needs a smoothing companion
  and Pi evidence; (a) is the only design that makes the **rise** faster (the model's oracle: 4.1 -> 0.2 s) but needs the reader's receive times (a wire change) or an unproven dense-solicitation variant.
- **Release**: none of this fits 2.2.0 on the evidence available. The model reproduces half of the problem (128 KiB over capacity), none of the rise or of the 1 MiB over-cut, and every earlier change made
  in the face of that (fast_probe, the quiet-gap carry) needed a Pi round to find its failure. ADAPTIVE stays the opt-in experimental option, its limits stated (it follows slow changes, 72-77 % of the time
  within +-30 %; fast ones 31-49 %, and it is over capacity for about half the time). If a change is wanted in 2.2.0 anyway, (c) with corroboration only, validated by the same varying-bandwidth run
  (about 3-4 h on the Pis); (b'), the smoothing, and a measured answer for (a) belong in the next release.

### 26.5 Seed-averaged model in the Pi-like configuration (supersedes the single-run table of 26.3)

The single-run comparison of 26.3 was too noisy to rank anything: the same variant moves by 5-15 points with the loss seed. The model was therefore (a) calibrated further and (b) run with **6 seeds**
(`model/run_model.sh`, which rebuilds everything from `tests/test_adaptive_pacing.c` and a patch of `pacing_adaptive.h`; the library is not changed).
Pi-like configuration: one round trip sample in 12 accepted (the Pi: 13-25 % of the rounds), reader reports bunched at a 8 ms tick, **repairs deferred behind the paced send** (as `pace_repair_allowed()`
does; without it the model has no lumps in its delivery readings). Averaged over the six dynamic patterns (P5a, P5b, P7, P6, P3, P4) its numbers are those of the Pi's: 128 KiB in +-30 % 59 % (Pi 58 %), over 1.3x
24 % (Pi 22 %), under 0.7x 17 % (Pi 20 %); 1 MiB 61 % (Pi 62 %), 19 % (Pi 9 %), 20 % (Pi 29 %). The 1 MiB over-capacity is more than the Pi's and the under-capacity less; the model's static links
are 1-9 % slower than the fixed rate in the p50 except M2 (128 KiB 192 against 115 ms, +67 %; 1 MiB 457 against 404, +13 %): a weakness of the model's M2, not a claim about the Pi.

Mean over the six patterns and the 6 seeds [lowest..highest seed mean]; static p50 / p99 in ms, mean over the seeds:

| 128 KiB | in +-30 % | over 1.3x | under 0.7x | cuts below 0.7x | M1 | M2 | S1 | S2 |
|---|---|---|---|---|---|---|---|---|
| current (448b685f) | 59 [50..63] | 24 [20..31] | 17 [13..19] | 8.0 | 48 / 122 | 192 / 335 | 282 / 326 | 322 / 417 |
| (c) corroborated one-sample queue cut | 61 [58..62] | 23 [16..25] | 17 [13..22] | 8.3 | 47 / 122 | 199 / 339 | 282 / 320 | 322 / 419 |
| (b') backlog-corrected app-limited flag, cannot raise | 62 [54..66] | 21 [17..29] | 17 [16..20] | 8.1 | 45 / 122 | 200 / 346 | 282 / 316 | 316 / 440 |
| rise cap 25 % per 100 ms | 60 [56..63] | 23 [20..26] | 17 [13..22] | 8.3 | 54 / 122 | 217 / 408 | 282 / 310 | 316 / 415 |
| rise cap 100 % per 100 ms | 59 [54..62] | 24 [22..26] | 17 [12..21] | 8.3 | 48 / 122 | 196 / 366 | 283 / 310 | 315 / 426 |
| rise cap 25 % + (c) | 60 [56..63] | 23 [21..25] | 17 [14..20] | 8.5 | 54 / 125 | 208 / 401 | 283 / 302 | 314 / 424 |

| 1 MiB | in +-30 % | over 1.3x | under 0.7x | cuts below 0.7x | M1 | M2 | S1 | S2 | retransmissions |
|---|---|---|---|---|---|---|---|---|---|
| current | 61 [60..62] | 19 [17..20] | 20 [18..23] | 13.6 | 322 / 906 | 457 / 904 | 2323 / 4109 | 2422 / 3336 | 10.4 % |
| (c) | 61 [57..67] | 19 [16..22] | 20 [15..23] | 14.2 | 323 / 906 | 465 / 915 | 2318 / 4746 | 2418 / 3287 | 10.2 % |
| (b') | 61 [56..67] | 19 [18..21] | 20 [14..26] | 13.9 | 325 / 935 | 495 / 923 | 2319 / 5111 | 2410 / 2978 | 10.3 % |
| rise cap 25 % | 62 [59..68] | **12 [10..14]** | 26 [20..30] | 16.9 | 333 / 740 | **556 / 1244** | 2311 / 4422 | 2398 / 3077 | 7.0 % |
| rise cap 100 % | 61 [57..68] | 17 [16..18] | 23 [14..27] | 15.1 | 320 / 713 | 508 / 981 | 2331 / 4649 | 2407 / 2933 | 8.5 % |
| rise cap 25 % + (c) | 63 [59..66] | 12 [10..14] | 25 [22..28] | 15.7 | 332 / 734 | 558 / 1202 | 2335 / 4446 | 2404 / 3224 | 6.8 % |

The existing model checks (frozen state, probe storm, replay of the Pi traces, the static links, the multi-reader runs), compiled against each variant: (c) 0 failures; (c) + the 25 % cap 0; (b') 1 (the M2r2 replay swings
17.8x, limit 11x); the 25 % cap alone 1 (2 readers: mean queue delay 20.1 ms, limit 20); the 100 % cap 1 (the watermark-jump run collapses to 1 sample).

Reading, against the requirements set for this stage (no regression of the static links, no frozen-state or probe-storm failure, fewer 1 MiB over-cut cascades, less time over capacity):
- **(c) and (b') are not distinguishable from the loss seed** in any column: the 128 KiB means move by 1-3 points inside seed ranges of 5-15 points, and nothing at 1 MiB moves. (c) is safe (no check fails) but buys nothing the model can show.
- **The rise cap is the only change with an effect outside the seed range, and it is a trade:** at 1 MiB the time over 1.3x falls from 19 % to 12 % and the retransmissions from 10.4 % to 7.0 %, but the time under 0.7x rises from 20 % to 26 %,
  the cuts from 13.6 to 16.9, and M2 at 1 MiB gets slower by 22 % in the p50 and 38 % in the p99 (static regression). The 100 % cap halves the loss and the gain.
- **No variant reduces the over-cut cascades** (cuts below 0.7x per run): the cascade is a drop-guard action on lumpy readings, and none of the candidates touches the guard.
- Not shown, and not shown for the real link either: the 24-36 s rise of 128 KiB (the model's step run recovers in 4 s with or without any variant).

Conclusion: **none of the candidates meets the requirements in this model, so none is implemented in the library** on this branch (`ab/adaptive-next2` carries this section and the harness only). What the evidence supports trying next, each a separate
change with its own Pi run: (1) a guard that does not halve BtlBw on a reading that a later round contradicts (the cascade), tested against the lumpy model above; (2) the time-based rise cap only if its static cost can be removed
(the M2 slowdown shows the cap also delays a legitimate rise); (3) the dispersion estimate (a) once the reader's receive times are available. None changes the 2.2.0 position: ADAPTIVE stays opt-in experimental, fixed pacing is the choice for a known link.

## 27. Algorithm selection for Wi-Fi and 5G: an offline comparison (2026-11-27, phase A, model only)

The user's decision of 2026-11-27: find a rate-control algorithm suited to Wi-Fi and 5G and put it into 2.2.0. This section is the **selection**, done offline on the PC; nothing here is in the library, the wire is unchanged, and a wire change needs the user's approval of the design in 27.6. **Every number in this section is a model number**: see 27.7 for what the model cannot show. A model win is not a Pi win.

### 27.1 The question, and the likely root mismatch

BBR-class estimators (the current ADAPTIVE is one) are built for a dense stream of per-ACK delivery and RTT samples. TickLE gets one lumpy receiver report per round, a round trip sample in about 1 of 12 rounds, an 8 ms reader tick, and an application that publishes a 128 KiB or 1 MiB sample every 4 s. A sample is a train of 89 or 723 back-to-back datagrams, and what the sender never has is the receiver's own view of that train. The candidates below differ mostly in what they read from the receiver.

### 27.2 Method

`examples/perf_hil/experiments/adaptive_pacing/algosim/` (27.8): `algosim.c`, a packet-level model with a 100 us clock. It is the link of `tests/test_adaptive_pacing.c` (paced sender, drop-tail queue served at the link rate, a reader that answers solicitations at its 8 ms poll tick, watermark ACKNACKs, repairs deferred behind the paced send) generalised to a schedule of rate, one-way delay and loss, a packet-count queue limit, outages (100% loss), a Gilbert-Elliott loss state (N4: netem `gemodel 1% 15% 60% 0.5%`), a lossy reverse path, and optional stress (27.5). The control, ADAPTIVE (`448b685f`), runs **unmodified** (`include/tickle/pacing_adaptive.h` plus two knobs: the start-rate ceiling and the decimation of round trip samples to the Pi's 1 in 12). Where the model can be checked against the Pi it agrees (ADAPTIVE without a prior, 128 KiB, N3: p50 73 ms in the Pi's 5G run, 73 ms here; N2 55 ms there, 65 ms here; the rate under 0.7x of the capacity for 84-100% of the time on N2/N3 there, 83-100% here), but it is not tuned to them.

**Feedback models.** (a) *Current*: what the library has, with a round trip sample in 1 of 12 rounds (candidates read the held count, the watermark, the sparse round trip). (b) *Enhanced*: (a) plus a receiver report every 100 ms while data arrives, with the fields each candidate needs (arrival time of the first and last datagram and the bytes in the interval, a 15-sample minimum of the relative one-way delay, new gaps, 5 ms send-group arrival times for GCC, an exact round trip echo; for the train candidates, the first and last arrival of the sample's head). The report is delayed by the one-way delay and may be lost like any datagram. TRAIN1 reads one report per sample instead.

**Candidates** (`start` = 8 Mbit/s unless `_hi`: 62.5 Mbit/s):

| name | what it is | deviations from the reference, stated |
|---|---|---|
| `oracle` | 95% of the instantaneous link rate | a bound, not realisable |
| `fixed` | 95% of the schedule's time-weighted mean | as the Pi runs: told the mean, an advantage |
| `adapt` | current ADAPTIVE | unchanged; `adapt_hi` = start 62.5 Mbit/s |
| `bbr3` | BBRv3 (STARTUP 2.77, DRAIN, PROBE_BW DOWN/CRUISE/REFILL/UP, bw max filter over 10 samples, bw_lo from a >2% loss round) on delivery-rate samples | no ProbeRTT, no cwnd (a paced sender); a sample is the held count over the report spacing (a) or the receiver's interval (b) |
| `nada` | NADA, RFC 8698: accelerated ramp-up, gradual update (kappa 0.5, eta 2, tau 500 ms, XREF 10 ms), x_curr = queue delay + loss term | RMAX = twice the best receive rate of the last 10 s (the RFC's RMAX is the application maximum, which a sender that does not know the link does not have: with 1 Gbit/s the equilibrium queue would be XREF x RMAX / r = 333 ms on a 30 Mbit/s link); ramp-up loss threshold 2% (the links lose 1-4% at random); no non-linear warping |
| `gcc` | GCC: 5 ms send groups, trendline over 20 points, adaptive threshold, over-use detector, AIMD (beta 0.85, 8%/s, additive near the last decrease), loss cap | no ProbeController (WebRTC probes at 3x and 6x at start and after an idle period; without it a bursty sender ramps slowly). Under (a) the gradient comes from the sparse round trips |
| `train` | **the head of every sample (first 20 datagrams, 29 KB) is sent back to back; the receiver reports the first/last arrival time of the train; the capacity is the dispersion; the rest is paced at 95% of it.** `train` also reads the 100 ms reports (a paced stretch the path spreads, corroborated by queue delay) and raises 25% after two clean readings | Sprout's stochastic forecast is not implemented; the dispersion of a train is the capacity sample and inter-sample gaps are ignored |
| `train1` | the train alone: **one report per sample**, nothing else read | |
| `train1t` | `train1` with a train of about 10 ms of the estimated link (at least 20 datagrams, at most half the sample): long against the slots of an aggregating link | the receiver needs the train length (27.6) |
| `traint` | `train` with the 10 ms train | |

**Workloads.** 19 schedules, each at 128 KiB (89 datagrams) and 1 MiB (723) published every 4 s (the same bursty pattern for all), 6 seeds (the seeds change the loss draws; N1-N4 are the single schedule draw of the Pi's 5G run): P3, P4, P5a, P5b, P6, P7 (the varying-bandwidth patterns of RESULTS section 5); RS (30 -> 4 -> 30 Mbit/s, steps on the 4 s sample grid), RSm (the same, not aligned) and RSd (the step down lands 20 ms into a transfer); M1, M2, S1, S2 (the static links); N1-N4 (the 5G-like schedules of `ab/wifi-adaptive-s1`, `wifitc/results/5g_schedules/`); H100 and H200 (static 100 and 200 Mbit/s, for the start). 11,196 runs with the stress sweep below.

**Metrics.** In +-30% / over 1.3x / under 0.7x: the share of the run (after 2 s) the pacing rate is within 30% of / above 1.3x / below 0.7x of 0.991 x the link rate, as in section 26. Queue>100ms: the share of the time a sample is being sent that the queue ahead of a new datagram is more than 100 ms of the link. p50 x oracle, p99 x oracle: the sample latency percentile, pooled over seeds, divided by the oracle's on the same workload (the geometric mean over the family's workloads; an undelivered sample counts as infinite). Undeliv+late: samples not delivered by the end or later than 4 s. Retx: repairs over datagrams sent. Recovery up~down: the median over the family's capacity steps of at least 1.5x lasting at least 3 s, of the time until the rate is at least 0.9x of the new capacity (up) or at most 1.1x of it (down); it is measured on the pacing rate, which a candidate that learns once per sample can only change once per sample. Startup: the time until the rate is at least 0.9x of the initial capacity (180 s = never; meaningful on H100/H200, N2, N3). Goodput per capacity, feedback bytes/s and two guard proxies are in `results/cells.csv`: slow<10% (rate below a tenth of the capacity while a sample is sent: the frozen state) and over>3x (rate above three times the capacity: the probe storm).

### 27.3 Results, one table per workload family

Each cell is 128 KiB / 1 MiB. `-a` = the current feedback, `-b` = the enhanced feedback. Tables of every candidate including the `_hi` variants, the per-workload numbers and the raw cells are in `algosim/results/`.

**Varying bandwidth (P3 P4 P5a P5b P6 P7)**; each cell: 128 KiB / 1 MiB

| candidate | in +-30% | over 1.3x | under 0.7x | queue>100ms | p50 x oracle | p99 x oracle | undeliv+late | retx | recovery up~down s | startup s |
|---|---|---|---|---|---|---|---|---|---|---|
| oracle | 100% / 100% | 0% / 0% | 0% / 0% | 0.0% / 0.0% | 1.00 / 1.00 | 1.00 / 1.00 | 0.0% / 0.0% | 1.0% / 1.0% | 0.0~0.0 / 0.0~0.0 | 0.0 / 0.0 |
| fixed | 37% / 37% | 33% / 33% | 29% / 29% | 7.0% / 30.7% | 1.19 / 1.16 | 0.95 / 1.04 | 0.0% / 0.0% | 1.1% / 15.9% | 7.5~7.5 / 7.5~7.5 | 180.0 / 180.0 |
| adapt-a | 56% / 59% | 27% / 18% | 17% / 23% | 3.2% / 18.4% | 1.22 / 1.17 | 1.11 / 1.56 | 0.0% / 0.2% | 1.1% / 10.5% | 6.1~5.6 / 1.2~2.7 | 4.2 / 0.3 |
| adapt_hi-a | 58% / 60% | 25% / 18% | 17% / 22% | 3.4% / 17.4% | 1.17 / 1.14 | 0.98 / 1.74 | 0.0% / 0.4% | 1.1% / 11.3% | 3.1~5.2 / 2.3~2.7 | 0.0 / 0.0 |
| adapt-b | 58% / 62% | 15% / 18% | 27% / 20% | 1.2% / 9.8% | 1.26 / 1.15 | 1.22 / 1.56 | 0.0% / 0.4% | 1.1% / 7.2% | 3.9~2.1 / 1.2~2.1 | 6.1 / 0.3 |
| bbr3-a | 39% / 19% | 54% / 78% | 7% / 3% | 4.6% / 25.4% | 1.12 / 1.13 | 0.94 / 1.14 | 0.0% / 0.0% | 1.1% / 62.6% | 0.0~7.5 / 0.0~7.5 | 0.1 / 0.1 |
| bbr3-b | 56% / 67% | 29% / 6% | 14% / 27% | 2.9% / 12.5% | 1.28 / 1.39 | 1.01 / 1.05 | 0.0% / 0.0% | 1.1% / 5.7% | 1.1~7.5 / 13.2~2.7 | 0.3 / 0.3 |
| nada-b | 44% / 65% | 21% / 5% | 35% / 30% | 1.1% / 5.4% | 1.54 / 1.64 | 2.91 / 1.70 | 0.0% / 0.1% | 1.1% / 3.0% | 17.1~7.5 / 3.8~1.7 | 32.1 / 4.2 |
| gcc-b | 33% / 58% | 34% / 3% | 33% / 39% | 1.8% / 2.4% | 1.47 / 1.74 | 1.03 / 1.28 | 0.0% / 0.9% | 1.1% / 1.7% | 20.0~7.5 / 20.0~1.8 | 101.1 / 130.1 |
| train-b | 84% / 81% | 5% / 17% | 11% / 2% | 3.8% / 27.6% | 1.20 / 1.03 | 0.96 / 1.01 | 0.0% / 0.0% | 1.0% / 3.4% | 1.2~2.1 / 1.2~2.1 | 0.2 / 0.2 |
| train1-b | 93% / 93% | 5% / 5% | 3% / 3% | 3.0% / 7.7% | 1.05 / 1.00 | 0.94 / 0.99 | 0.0% / 0.0% | 1.0% / 1.3% | 2.6~2.1 / 3.3~2.1 | 0.1 / 0.1 |
| train1t-b | 93% / 93% | 5% / 5% | 3% / 3% | 3.0% / 9.7% | 1.04 / 1.01 | 0.94 / 0.98 | 0.0% / 0.0% | 1.0% / 1.4% | 1.6~2.1 / 1.6~2.1 | 0.1 / 0.1 |
| traint-b | 83% / 78% | 5% / 20% | 11% / 2% | 3.8% / 27.6% | 1.22 / 1.03 | 0.96 / 1.00 | 0.0% / 0.0% | 1.0% / 3.8% | 2.2~2.1 / 1.2~2.1 | 0.2 / 0.2 |

**Rate step 30 -> 4 -> 30 Mbit/s (RS aligned with the 4 s sample grid, RSm not, RSd steps down inside a transfer)**; each cell: 128 KiB / 1 MiB

| candidate | in +-30% | over 1.3x | under 0.7x | queue>100ms | p50 x oracle | p99 x oracle | undeliv+late | retx | recovery up~down s | startup s |
|---|---|---|---|---|---|---|---|---|---|---|
| oracle | 100% / 100% | 0% / 0% | 0% / 0% | 0.0% / 0.0% | 1.00 / 1.00 | 1.00 / 1.00 | 0.0% / 0.0% | 1.0% / 1.0% | 0.0~0.0 / 0.0~0.0 | 0.0 / 0.0 |
| fixed | 0% / 0% | 34% / 34% | 66% / 66% | 36.1% / 58.6% | 1.32 / 1.39 | 1.03 / 1.11 | 0.0% / 0.0% | 1.1% / 34.6% | 39.4~40.4 / 39.4~40.4 | 120.0 / 120.0 |
| adapt-a | 60% / 62% | 21% / 16% | 19% / 23% | 8.6% / 29.7% | 1.25 / 1.09 | 0.98 / 1.93 | 0.0% / 1.9% | 1.1% / 9.4% | 6.5~6.2 / 3.7~1.5 | 4.2 / 0.3 |
| adapt_hi-a | 57% / 60% | 19% / 15% | 24% / 25% | 10.2% / 31.2% | 1.16 / 1.07 | 1.03 / 2.02 | 0.0% / 2.2% | 1.1% / 10.7% | 4.1~6.9 / 3.5~1.8 | 0.0 / 0.0 |
| adapt-b | 62% / 64% | 13% / 17% | 25% / 19% | 4.2% / 28.0% | 1.34 / 1.07 | 1.07 / 1.46 | 0.0% / 0.6% | 1.1% / 9.6% | 6.4~2.8 / 2.3~1.6 | 6.1 / 0.3 |
| bbr3-a | 25% / 22% | 62% / 76% | 14% / 3% | 37.0% / 57.7% | 1.36 / 1.11 | 1.05 / 1.20 | 0.0% / 0.0% | 1.1% / 64.6% | 5.2~40.4 / 0.0~38.3 | 0.1 / 0.1 |
| bbr3-b | 41% / 66% | 19% / 3% | 40% / 31% | 9.8% / 25.1% | 2.63 / 1.75 | 1.01 / 1.10 | 0.0% / 0.0% | 1.1% / 5.6% | 39.4~12.2 / 27.7~1.1 | 0.3 / 0.3 |
| nada-b | 45% / 60% | 8% / 3% | 48% / 37% | 2.1% / 8.2% | 2.69 / 2.85 | 2.26 / 1.50 | 0.0% / 0.0% | 1.1% / 2.2% | 28.4~8.2 / 4.5~0.4 | 32.1 / 4.2 |
| gcc-b | 29% / 30% | 5% / 1% | 66% / 69% | 4.6% / 1.4% | 3.09 / 2.99 | 1.13 / 2.44 | 0.0% / 8.4% | 1.0% / 3.2% | 39.4~9.1 / 39.4~0.5 | 120.0 / 40.1 |
| train-b | 78% / 76% | 11% / 22% | 11% / 1% | 15.4% / 63.8% | 1.35 / 0.98 | 0.96 / 1.04 | 0.0% / 0.0% | 1.1% / 4.6% | 2.4~0.2 / 2.4~0.2 | 0.2 / 0.2 |
| train1-b | 96% / 96% | 2% / 2% | 2% / 2% | 5.2% / 9.3% | 1.00 / 1.00 | 1.00 / 1.00 | 0.0% / 0.0% | 1.0% / 3.7% | 5.5~2.8 / 3.5~2.8 | 0.1 / 0.1 |
| train1t-b | 96% / 96% | 2% / 2% | 2% / 2% | 5.2% / 9.0% | 1.00 / 1.00 | 1.00 / 1.01 | 0.0% / 0.0% | 1.0% / 3.4% | 3.5~2.8 / 2.4~2.8 | 0.1 / 0.1 |
| traint-b | 79% / 73% | 9% / 26% | 12% / 1% | 15.4% / 63.3% | 1.36 / 1.00 | 0.99 / 1.07 | 0.0% / 0.0% | 1.1% / 5.3% | 2.4~0.2 / 2.4~0.2 | 0.2 / 0.2 |

**Static links (M1 M2 S1 S2)**; each cell: 128 KiB / 1 MiB

| candidate | in +-30% | over 1.3x | under 0.7x | queue>100ms | p50 x oracle | p99 x oracle | undeliv+late | retx | recovery up~down s | startup s |
|---|---|---|---|---|---|---|---|---|---|---|
| oracle | 100% / 100% | 0% / 0% | 0% / 0% | 0.0% / 0.0% | 1.00 / 1.00 | 1.00 / 1.00 | 0.0% / 0.0% | 2.0% / 2.1% | -~- / -~- | 0.0 / 0.0 |
| fixed | 100% / 100% | 0% / 0% | 0% / 0% | 0.0% / 0.0% | 1.00 / 1.00 | 1.00 / 1.00 | 0.0% / 0.0% | 2.0% / 2.1% | -~- / -~- | 0.0 / 0.0 |
| adapt-a | 54% / 56% | 15% / 16% | 31% / 28% | 1.6% / 22.2% | 1.12 / 1.04 | 1.56 / 2.11 | 0.0% / 1.3% | 2.2% / 8.1% | -~- / -~- | 2.1 / 0.1 |
| adapt_hi-a | 57% / 57% | 13% / 15% | 30% / 28% | 2.3% / 23.5% | 1.14 / 1.03 | 1.21 / 1.70 | 0.0% / 0.7% | 2.1% / 10.0% | -~- / -~- | 0.0 / 0.0 |
| adapt-b | 55% / 59% | 10% / 14% | 34% / 27% | 0.8% / 16.2% | 1.13 / 1.03 | 1.62 / 2.72 | 0.0% / 2.2% | 2.2% / 7.0% | -~- / -~- | 3.0 / 0.1 |
| bbr3-a | 58% / 30% | 31% / 65% | 11% / 5% | 3.8% / 32.4% | 1.03 / 1.07 | 1.08 / 1.29 | 0.0% / 0.0% | 2.1% / 54.8% | -~- / -~- | 0.1 / 0.1 |
| bbr3-b | 67% / 79% | 11% / 2% | 22% / 19% | 0.8% / 13.2% | 1.11 / 1.00 | 1.33 / 1.09 | 0.0% / 0.0% | 2.1% / 3.1% | -~- / -~- | 0.1 / 0.1 |
| nada-b | 35% / 38% | 5% / 1% | 60% / 61% | 0.5% / 2.2% | 1.88 / 2.37 | 3.93 / 4.01 | 0.0% / 38.8% | 2.1% / 2.3% | -~- / -~- | 16.1 / 2.1 |
| gcc-b | 59% / 84% | 4% / 0% | 36% / 16% | 0.6% / 0.4% | 1.20 / 1.09 | 1.32 / 1.77 | 0.0% / 0.0% | 2.0% / 2.1% | -~- / -~- | 30.1 / 19.1 |
| train-b | 81% / 79% | 12% / 21% | 7% / 0% | 9.0% / 39.8% | 1.01 / 0.96 | 1.20 / 1.10 | 0.0% / 0.0% | 2.1% / 5.2% | -~- / -~- | 0.1 / 0.1 |
| train1-b | 100% / 100% | 0% / 0% | 0% / 0% | 1.3% / 1.1% | 0.95 / 0.98 | 1.02 / 1.03 | 0.0% / 0.0% | 2.0% / 2.1% | -~- / -~- | 0.1 / 0.1 |
| train1t-b | 100% / 100% | 0% / 0% | 0% / 0% | 1.3% / 1.1% | 0.95 / 0.99 | 0.99 / 1.05 | 0.0% / 0.0% | 2.0% / 2.1% | -~- / -~- | 0.1 / 0.1 |
| traint-b | 82% / 78% | 12% / 22% | 6% / 0% | 9.0% / 39.8% | 1.00 / 0.97 | 1.17 / 1.10 | 0.0% / 0.0% | 2.1% / 5.4% | -~- / -~- | 0.1 / 0.1 |

**5G-like (N1 N2 N3 N4)**; each cell: 128 KiB / 1 MiB

| candidate | in +-30% | over 1.3x | under 0.7x | queue>100ms | p50 x oracle | p99 x oracle | undeliv+late | retx | recovery up~down s | startup s |
|---|---|---|---|---|---|---|---|---|---|---|
| oracle | 100% / 100% | 0% / 0% | 0% / 0% | 0.0% / 0.0% | 1.00 / 1.00 | 1.00 / 1.00 | 0.0% / 0.0% | 1.1% / 1.3% | 0.1~- / 0.1~- | 0.0 / 0.0 |
| fixed | 65% / 65% | 23% / 23% | 12% / 12% | 5.0% / 19.1% | 1.04 / 1.26 | 0.95 / 1.15 | 0.0% / 0.0% | 1.2% / 3.1% | 4.5~- / 4.5~- | 90.0 / 90.0 |
| adapt-a | 12% / 37% | 6% / 17% | 82% / 45% | 0.8% / 12.7% | 2.37 / 1.54 | 1.09 / 1.35 | 0.0% / 0.1% | 1.1% / 2.2% | 4.5~- / 4.2~- | 180.0 / 2.2 |
| adapt_hi-a | 12% / 40% | 7% / 19% | 81% / 41% | 0.9% / 14.3% | 2.34 / 1.52 | 1.12 / 1.25 | 0.0% / 0.0% | 1.2% / 2.3% | 4.5~- / 4.2~- | 90.0 / 0.1 |
| adapt-b | 9% / 33% | 4% / 16% | 86% / 51% | 0.0% / 9.7% | 2.69 / 1.64 | 1.46 / 2.43 | 0.0% / 0.2% | 1.3% / 1.9% | 4.5~- / 4.0~- | 180.0 / 7.3 |
| bbr3-a | 28% / 34% | 35% / 57% | 37% / 9% | 3.2% / 22.6% | 1.32 / 1.40 | 1.03 / 1.15 | 0.0% / 0.0% | 1.2% / 12.9% | 4.5~- / 0.7~- | 2.1 / 0.1 |
| bbr3-b | 52% / 43% | 24% / 12% | 25% / 45% | 4.1% / 11.0% | 1.18 / 1.77 | 1.13 / 1.28 | 0.0% / 0.0% | 1.3% / 2.5% | 0.0~- / 4.5~- | 8.1 / 0.4 |
| nada-b | 33% / 42% | 10% / 13% | 57% / 45% | 0.8% / 8.4% | 2.22 / 2.28 | 1.51 / 2.07 | 0.0% / 4.5% | 1.2% / 1.8% | 4.5~- / 4.2~- | 94.1 / 68.1 |
| gcc-b | 21% / 19% | 18% / 11% | 61% / 70% | 1.3% / 3.1% | 2.10 / 2.98 | 1.09 / 2.77 | 0.0% / 2.7% | 1.1% / 1.3% | 4.5~- / 4.5~- | 146.1 / 137.1 |
| train-b | 74% / 74% | 11% / 15% | 15% / 11% | 3.0% / 12.4% | 1.09 / 1.33 | 1.00 / 1.13 | 0.0% / 0.0% | 1.2% / 2.2% | 0.0~- / 0.0~- | 0.2 / 0.2 |
| train1-b | 76% / 76% | 12% / 12% | 12% / 12% | 3.4% / 8.8% | 1.05 / 1.25 | 0.99 / 1.14 | 0.0% / 0.0% | 1.3% / 2.1% | 0.0~- / 0.0~- | 0.1 / 0.1 |
| train1t-b | 76% / 76% | 12% / 12% | 12% / 11% | 3.5% / 9.9% | 1.05 / 1.26 | 1.09 / 1.12 | 0.0% / 0.0% | 1.2% / 2.2% | 0.0~- / 0.0~- | 0.1 / 0.1 |
| traint-b | 73% / 72% | 11% / 15% | 16% / 13% | 3.1% / 12.1% | 1.10 / 1.30 | 0.99 / 1.14 | 0.0% / 0.0% | 1.3% / 2.2% | 0.0~- / 0.0~- | 0.2 / 0.2 |

**High-rate static, startup (H100 H200)**; each cell: 128 KiB / 1 MiB

| candidate | in +-30% | over 1.3x | under 0.7x | queue>100ms | p50 x oracle | p99 x oracle | undeliv+late | retx | recovery up~down s | startup s |
|---|---|---|---|---|---|---|---|---|---|---|
| oracle | 100% / 100% | 0% / 0% | 0% / 0% | 0.0% / 0.0% | 1.00 / 1.00 | 1.00 / 1.00 | 0.0% / 0.0% | 0.1% / 0.1% | -~- / -~- | 0.0 / 0.0 |
| fixed | 100% / 100% | 0% / 0% | 0% / 0% | 0.0% / 0.0% | 1.00 / 1.00 | 1.00 / 1.00 | 0.0% / 0.0% | 0.1% / 0.1% | -~- / -~- | 0.0 / 0.0 |
| adapt-a | 0% / 47% | 0% / 10% | 100% / 43% | 0.0% / 0.0% | 3.07 / 1.40 | 2.25 / 7.15 | 0.0% / 0.0% | 0.1% / 1.1% | -~- / -~- | 60.0 / 14.1 |
| adapt_hi-a | 0% / 49% | 0% / 9% | 100% / 42% | 0.0% / 0.0% | 3.28 / 1.35 | 1.77 / 2.12 | 0.0% / 0.0% | 0.1% / 0.6% | -~- / -~- | 60.0 / 8.2 |
| adapt-b | 0% / 43% | 0% / 6% | 100% / 52% | 0.0% / 0.0% | 3.04 / 1.64 | 2.25 / 7.16 | 0.0% / 0.0% | 0.1% / 0.9% | -~- / -~- | 60.0 / 10.1 |
| bbr3-a | 12% / 48% | 28% / 38% | 60% / 14% | 0.0% / 0.0% | 1.49 / 1.48 | 1.60 / 1.68 | 0.0% / 0.0% | 0.1% / 16.0% | -~- / -~- | 32.0 / 0.2 |
| bbr3-b | 49% / 76% | 23% / 9% | 28% / 14% | 0.0% / 0.0% | 1.02 / 1.24 | 2.59 / 2.99 | 0.0% / 0.0% | 0.1% / 3.6% | -~- / -~- | 6.1 / 2.2 |
| nada-b | 33% / 52% | 0% / 0% | 67% / 48% | 0.0% / 0.0% | 2.22 / 1.51 | 3.42 / 14.16 | 0.0% / 0.0% | 0.1% / 0.5% | -~- / -~- | 46.1 / 20.1 |
| gcc-b | 0% / 0% | 0% / 0% | 100% / 100% | 0.0% / 0.0% | 5.29 / 5.93 | 2.71 / 9.89 | 0.0% / 0.0% | 0.1% / 0.1% | -~- / -~- | 60.0 / 60.0 |
| train-b | 99% / 100% | 0% / 0% | 1% / 0% | 0.0% / 0.0% | 0.98 / 1.13 | 1.99 / 1.71 | 0.0% / 0.0% | 0.1% / 1.4% | -~- / -~- | 0.2 / 0.2 |
| train1-b | 100% / 100% | 0% / 0% | 0% / 0% | 0.0% / 0.0% | 0.98 / 0.98 | 1.30 / 1.05 | 0.0% / 0.0% | 0.1% / 0.1% | -~- / -~- | 0.1 / 0.1 |
| train1t-b | 100% / 100% | 0% / 0% | 0% / 0% | 0.0% / 0.0% | 0.98 / 1.01 | 1.30 / 1.05 | 0.0% / 0.0% | 0.1% / 2.0% | -~- / -~- | 0.1 / 0.1 |
| traint-b | 98% / 79% | 0% / 0% | 2% / 21% | 0.0% / 0.0% | 0.98 / 1.33 | 1.99 / 1.71 | 0.0% / 0.0% | 0.1% / 3.6% | -~- / -~- | 0.2 / 0.2 |

### 27.4 Ranking

Verdicts over all 38 (workload, size) cells, on the per-seed p50 latency (W or L when at least 5 of 6 seeds are better or worse by 5%):

| candidate | vs current ADAPTIVE (adapt-a) W/T/L | vs fixed 95% of the mean | vs oracle |
|---|---|---|---|
| **train1t-b** (train, 10 ms, one report per sample) | **25 / 13 / 0** | 13 / 23 / 2 | 0 / 33 / 5 |
| **train1-b** (train of 20, one report per sample) | **25 / 13 / 0** | 13 / 24 / 1 | 0 / 33 / 5 |
| train-b (train + 100 ms reports) | 17 / 20 / 1 | 7 / 29 / 2 | 0 / 27 / 11 |
| traint-b | 14 / 22 / 2 | 8 / 26 / 4 | 1 / 24 / 13 |
| bbr3-a (BBRv3 on the current feedback) | 12 / 23 / 3 | 7 / 23 / 8 | 0 / 14 / 24 |
| bbr3-b | 9 / 20 / 9 | 0 / 19 / 19 | 0 / 17 / 21 |
| adapt_hi-a (start 62.5 Mbit/s) | 0 / 38 / 0 | 6 / 19 / 13 | 0 / 15 / 23 |
| adapt-b (dense RTT) | 0 / 36 / 2 | 3 / 19 / 16 | 0 / 12 / 26 |
| nada-b | 6 / 8 / 24 | 0 / 5 / 33 | 0 / 3 / 35 |
| gcc-b | 2 / 12 / 24 | 1 / 6 / 31 | 0 / 6 / 32 |
| train1-a, train-a (the train read off the current feedback) | 0 / 18 / 20 | 0 / 14 / 24 | 0 / 9 / 29 |

1. **TRAIN1 / TRAIN1T on the enhanced feedback is the only candidate that is near the oracle in every family**: within 30% of the capacity 93% of the time on the varying patterns (ADAPTIVE 56-59%), 100% on the static links, 76% on the 5G-like links (ADAPTIVE 12% at 128 KiB, 37% at 1 MiB), within 5% of the oracle's p50 on the varying, static and high-rate families, no loss against ADAPTIVE in any of the 38 cells, startup 0.1 s on 100 and 200 Mbit/s where ADAPTIVE is below 90% of the capacity for the whole 60 s at 128 KiB. It needs a receiver timestamp the library does not report (27.6). Where it is worse than the oracle (5 cells) is after a change that lands inside a long transfer: it measures once per sample.
2. `train` with the 100 ms reports is **not better than the train alone** in this model (its paced-stretch probing costs queue: queue>100ms 28% on the varying patterns at 1 MiB against 8%); the extra feedback is not worth its wire change.
3. **BBRv3 on the current feedback is a trap**: it wins 12 cells against ADAPTIVE on latency but at 1 MiB it repairs 55-65% of what it sends on the static, step and varying families and sits above 3x the capacity 33-45% of the time (a lumpy held count read as a delivery rate). With the enhanced feedback it is stable (retx 3-6%) but slow to rise (recovery after a step up 13-39 s) and does not beat ADAPTIVE overall (9/20/9).
4. NADA and GCC, even with the enhanced feedback, are slower than ADAPTIVE in 24 of 38 cells. Their rise is the limit: NADA ramps 20% per report and a 128 KiB sample is one report, GCC 8% per second of an application that sends 100 ms in 4 s. They would need a start-up probe or a sender that is not application-limited; a bursty application is the case they were not made for.
5. **No variant on the current feedback is better than ADAPTIVE without a price.** The only no-wire change with a model benefit is the start rate (`adapt_hi`: 0 wins, 0 losses; 1 MiB on 100-200 Mbit/s startup 14 -> 8 s, p99 7.2x -> 2.1x the oracle's; the static links' 128 KiB p99 1.56x -> 1.21x) and it does nothing for the 5G case.

**The 5G report's inferred cause is not supported by the model.** The 5G run (RESULTS section 5) inferred, and said it had not tested, that ADAPTIVE's 16-19% of the capacity at 128 KiB on N2/N3 came from its 8 Mbit/s start rate. In the model a start rate of 62.5 Mbit/s leaves N3 at 75 ms (73 ms with 8 Mbit/s) and N2 at 58 ms (65 ms): the estimator does not climb during a 128 KiB sample (it ends before a probe round completes) and falls to the measured rate after every blockage or outage. **A higher start rate is not the fix** (this is a model result; the Pi has not been run with one).

### 27.5 Stress: links that serve in slots, and a receiver clock with jitter

The model's link serves continuously; a Wi-Fi TXOP or a 5G TTI delivers a queue in lumps, and a receiver stamps arrivals with a clock of finite resolution and interrupt coalescing. The stress sweep serves the queue only at slot boundaries (the datagrams of a slot arrive together) and adds uniform jitter to the receiver's arrival stamps, on 11 workloads. Cell: in +-30% / p50 x oracle / p99 x oracle / over 3x.


#### Stress, 128 KiB (workloads P7 N1 N2 N3 N4 M1 S1 RS RSm RSd H100; 6 seeds): in +-30% of the capacity / p50 x oracle / p99 x oracle / over 3x

| candidate | clean | slot 1 ms, jitter 0.2 ms | slot 2 ms, jitter 0.5 ms | slot 4 ms, jitter 1 ms |
|---|---|---|---|---|
| oracle | 100% / 1.00 / 1.00 / 0.0% | 100% / 1.00 / 1.00 / 0.0% | 100% / 1.00 / 1.00 / 0.0% | 100% / 1.00 / 1.00 / 0.0% |
| fixed | 56% / 1.11 / 0.98 / 11.6% | 56% / 1.11 / 0.98 / 11.6% | 56% / 1.11 / 0.99 / 11.6% | 56% / 1.13 / 1.01 / 11.6% |
| adapt-a | 37% / 1.62 / 1.23 / 2.1% | 36% / 1.72 / 1.30 / 1.6% | 38% / 1.66 / 1.46 / 2.3% | 32% / 1.76 / 2.00 / 2.4% |
| adapt_hi-a | 37% / 1.59 / 1.12 / 2.2% | 38% / 1.64 / 1.17 / 1.7% | 36% / 1.63 / 1.24 / 2.3% | 33% / 1.77 / 1.25 / 2.2% |
| bbr3-b | 53% / 1.43 / 1.22 / 5.6% | 50% / 1.38 / 1.21 / 8.2% | 47% / 1.38 / 1.28 / 6.6% | 43% / 1.41 / 1.27 / 10.3% |
| nada-b | 42% / 1.95 / 2.31 / 1.3% | 39% / 1.89 / 2.49 / 1.6% | 42% / 1.82 / 2.36 / 1.6% | 34% / 1.93 / 2.38 / 1.7% |
| gcc-b | 31% / 2.18 / 1.26 / 1.7% | 33% / 2.21 / 1.33 / 1.6% | 32% / 2.20 / 1.36 / 1.7% | 32% / 2.20 / 1.34 / 1.6% |
| train-b | 78% / 1.14 / 1.09 / 1.8% | 74% / 1.11 / 1.14 / 1.7% | 60% / 1.14 / 1.18 / 1.6% | 58% / 1.23 / 1.19 / 1.8% |
| train1-b | 88% / 1.02 / 1.02 / 2.1% | 81% / 1.02 / 1.03 / 1.9% | 64% / 1.07 / 1.06 / 1.9% | 62% / 1.13 / 1.07 / 2.0% |
| train1t-b | 88% / 1.02 / 1.03 / 2.1% | 86% / 1.01 / 1.01 / 2.0% | 81% / 1.01 / 1.09 / 1.9% | 63% / 1.10 / 1.07 / 2.1% |
| traint-b | 78% / 1.14 / 1.09 / 1.7% | 78% / 1.15 / 1.13 / 1.6% | 75% / 1.11 / 1.18 / 1.6% | 58% / 1.18 / 1.15 / 1.7% |

#### Stress, 1 MiB (workloads P7 N1 N2 N3 N4 M1 S1 RS RSm RSd H100; 6 seeds): in +-30% of the capacity / p50 x oracle / p99 x oracle / over 3x

| candidate | clean | slot 1 ms, jitter 0.2 ms | slot 2 ms, jitter 0.5 ms | slot 4 ms, jitter 1 ms |
|---|---|---|---|---|
| oracle | 100% / 1.00 / 1.00 / 0.0% | 100% / 1.00 / 1.00 / 0.0% | 100% / 1.00 / 1.00 / 0.0% | 100% / 1.00 / 1.00 / 0.0% |
| fixed | 56% / 1.19 / 1.08 / 11.6% | 56% / 1.20 / 1.08 / 11.6% | 56% / 1.19 / 1.06 / 11.6% | 56% / 1.21 / 1.08 / 11.6% |
| adapt-a | 52% / 1.23 / 1.79 / 2.4% | 47% / 1.33 / 1.91 / 2.1% | 49% / 1.27 / 1.89 / 2.4% | 47% / 1.29 / 2.31 / 2.1% |
| adapt_hi-a | 52% / 1.22 / 1.63 / 2.4% | 52% / 1.26 / 1.88 / 2.2% | 53% / 1.18 / 1.92 / 2.2% | 49% / 1.25 / 1.91 / 2.6% |
| bbr3-b | 60% / 1.49 / 1.24 / 1.7% | 60% / 1.45 / 1.24 / 1.8% | 61% / 1.40 / 1.27 / 2.1% | 62% / 1.31 / 1.27 / 2.4% |
| nada-b | 54% / 1.97 / 2.47 / 1.3% | 51% / 1.88 / 2.47 / 1.5% | 51% / 1.97 / 2.49 / 1.8% | 50% / 1.98 / 2.33 / 2.2% |
| gcc-b | 34% / 2.44 / 2.48 / 0.4% | 35% / 2.43 / 2.49 / 0.4% | 34% / 2.38 / 3.42 / 0.4% | 34% / 2.34 / 2.48 / 0.4% |
| train-b | 77% / 1.12 / 1.11 / 2.1% | 74% / 1.12 / 1.12 / 2.0% | 68% / 1.15 / 1.13 / 2.1% | 64% / 1.19 / 1.39 / 2.0% |
| train1-b | 88% / 1.08 / 1.05 / 2.2% | 82% / 1.15 / 1.10 / 1.9% | 64% / 1.22 / 1.13 / 1.9% | 62% / 1.28 / 1.53 / 1.9% |
| train1t-b | 88% / 1.08 / 1.05 / 2.2% | 86% / 1.10 / 1.08 / 2.0% | 85% / 1.15 / 1.10 / 2.0% | 79% / 1.23 / 1.54 / 3.5% |
| traint-b | 75% / 1.12 / 1.12 / 2.1% | 75% / 1.12 / 1.13 / 2.1% | 74% / 1.11 / 1.13 / 2.0% | 71% / 1.13 / 1.38 / 2.0% |

TRAIN1's fixed 20-datagram train loses its accuracy once the train spans fewer than a few slots (at 100 Mbit/s 20 datagrams are 2.4 ms: one or two slots of 2-4 ms): in +-30% falls from 88% to 62-64% at 128 KiB, p50 1.13x at 4 ms. The 10 ms train (TRAIN1T) holds 81-86% up to 2 ms slots with 0.5 ms jitter and 63-79% at 4 ms / 1 ms; its p99 at 1 MiB at 4 ms is 1.54x, against ADAPTIVE's 2.31x on the same link. So the length of the train must be long against the link's service interval (about 10 ms and at least a few slots), and a heavily aggregating link degrades it to the level of the current ADAPTIVE, no worse than it in this model. Packet-train dispersion is known to be fragile against cross traffic, token-bucket bursts, multi-hop paths and radio rate adaptation; **none of these is in the model.**

### 27.6 The exact wire and feedback change for the top two (a proposal, not implemented; needs the user's approval)

**(1) TRAIN1 / TRAIN1T: no new submessage, no `tt_VERSION` change, interoperable with v2.1/v2.2 readers and writers.**

* **Sender.** The first K datagrams of a large sample go out back to back (K = 20, or about 10 ms of the estimated link, between 20 and half the sample), the rest at 95% of the capacity estimate. Immediately after datagram K a HEARTBEAT is sent with a new flag bit **`tt_HEARTBEAT_FLAG_TRAIN` (1U << 2)**, `last_seq_no` = the train's last datagram. Flag bits 0 (FINAL) and 1 (LIVELINESS) are the only ones a v14 receiver tests (`process_heartbeat()` reads them as `flags & BIT`), so an older reader sees an ordinary HEARTBEAT; K is carried by the range, so a variable K needs no field. Cost: one HEARTBEAT (about 70 B on the wire) per large sample.
* **Reader.** It stamps the arrival of the first datagram of the sample and of `last_seq_no` (two clock reads per sample) and answers with its ordinary ACKNACK, whose **`tt_AckNackHeader.reserved` (u16, written zero and read by no one: `tickle.c` writes `acknack_header->reserved = 0` and no receive path reads it)** now carries the span between the two arrivals in 8 us units (0 = no measurement, the old meaning; 0xFFFF = 524 ms or more). The datagrams of the train that arrived follow from the ACKNACK's watermark and bitmap, so no count field is needed. Cost: **0 bytes**: the ACKNACK is sent today.
* **Sender, on the answer.** capacity = (datagrams received - 1) x wire bytes x 8 / span; a missing or zero span means an older reader and the sender keeps the current ADAPTIVE (feedback model a).
* **Compat.** Same rule as `marks` and `summary_interval` (section 3, the user's decision of 2026-10-22: a reserved field given a meaning whose zero is the old one). A v2.1/2.2 writer ignores the field; a v2.1/2.2 reader ignores the flag and answers with zero. A context with the train off (the default) sends today's bytes; with it on, the flag bit and the ACKNACK field are the only new patterns, and the wire identity tests would mask them as they mask `marks`. The one asymmetry: a **new writer sends 20 datagrams unpaced to an old reader** (the old reader can't use it); the queue ahead of the link must hold them.
* **Rate and size.** One report per large sample; extra bytes: the one HEARTBEAT per sample; the model's feedback total for train1-b is below ADAPTIVE's in every family (6.6 against 7.9 kB/s on the varying patterns at 1 MiB), since the ACKNACK/solicit stream is unchanged.
* **Implementation risk.** The reader's arrival stamps must be per datagram: the Linux receive path drains in batches (`recvmmsg`, the GRO merge, `rx_drain`), which hides the spacing a train is measured by; kernel receive time stamps (`SO_TIMESTAMPING`) or reading the clock per datagram in the drain would be needed, and the FreeRTOS path stamps at its own receive. This is the first thing to measure on the Pi.

**(2) TRAIN with 100 ms reports** (second in the ranking; **not recommended**: it adds little to (1) in the model): a **new submessage `RX_REPORT` (type 16)** from the reader every 100 ms while a large sample arrives: `endpoint_id` u32, `entity_id` u32, `rx_bytes` u32, `t_first` u32 and `t_last` u32 (reader microseconds), `n_pkts` u16, `gaps_new` u16, `owd_min15` i32 (a relative one-way delay in microseconds), and the train block of (1) (`span` u16): 32 B + 4 B submessage header; 82 B on the wire, **820 B/s while a transfer runs**. Compat: by the rule of section 3 a new submessage type bumps `tt_VERSION` (14 -> 15) and v14 and v15 nodes refuse each other's every datagram, which breaks 2.2.0 against 2.1.x; the alternative (no bump, relying on the receive path's "unknown submessage type, skipping" for type 16) leaves old readers logging a warning per report and is a departure from the rule that is the user's to decide.

Everything else the candidates read (the NADA/GCC/BBRv3-b fields) needs this submessage too, which is a reason to prefer (1).

### 27.7 What the model cannot show

* It does not reproduce the Pi's **lumpy readings** (executor and `recvmmsg` batching, ACKNACKs bunched behind the reader's work), **repair-delayed RTT samples**, or **absolute latency**; its RTT samples are cleaner, its reports are never merged, and its reader ticks at 8 ms exactly. The model's ADAPTIVE is therefore likely better than the Pi's, and the train's arrival stamps likely noisier on the Pi than here.
* **Single flow, single reader, no cross traffic**, a symmetric link, a reverse path without queueing; the N3 delay steps are made order-preserving (a delay decrease compresses the flight).
* The links serve **continuously** unless the stress is on; real Wi-Fi aggregates and rate-adapts, real 5G schedules per slot and per user. The stress covers two crude cases; cross traffic and token buckets are not covered.
* The train is **ideal** in the clean runs: the receiver stamps exactly. Whatever the Linux receive path does to arrival times is the largest unknown (27.6).
* The oracle and the fixed arm know the capacity or its mean; TRAIN1 knows neither. The comparison with `fixed` is the one that matters for the recommendation "fixed pacing at 95% of the known bandwidth".
* NADA, GCC and BBRv3 are re-implementations of the algorithms from their documents, with the deviations of the table in 27.2, not the vendors' code, and tuned by nobody; GCC runs without its probe controller. Their poor result is a statement about a bursty application and these feedback models, not about those algorithms in their home settings.
* Seeds change the loss draws and the BBR probe timers; the schedules (N1-N4 included) are single draws. 6 seeds per cell.
* **Guards.** The existing `tests/test_adaptive_pacing.c` checks (frozen state, probe storm, the M2r2/S2r2 replays) pass with the unmodified header, and with a start ceiling of 62.5 Mbit/s (they use caps of 30 Mbit/s and below, so that variant is not stressed by them). They test the ADAPTIVE header, so they do not apply to the other candidates; their model proxies are slow<10% and over>3x in `results/cells.csv`: BBRv3-a is over 3x the capacity 33-45% of the time at 1 MiB (a probe storm), the train candidates 0-3.6% (the outages of N2/N3 and the steps), ADAPTIVE 0-4%.

### 27.8 Reproduce

```
examples/perf_hil/experiments/adaptive_pacing/algosim/build.sh <repo root> <out dir>     # algosim from the unmodified header
python3 .../algosim/mksched.py .../algosim/sched <dir with N1-N4.json>                      # the schedules (committed)
python3 .../algosim/run_all.py <out>/algosim .../algosim/sched <out>/res 6 6                 # 6 jobs, 6 seeds
python3 .../algosim/aggregate.py <out>/res tables.md cells.csv; python3 .../algosim/condense.py tables.md
CANDS=... WLS=... SLOT_US=2000 JITTER_US=500 python3 .../algosim/run_all.py ...             # the stress sweep
```
`algosim <sched> <datagrams per sample> <candidate> <a|b> <seed>` prints one line per run. A run takes 0.01-0.3 s; the whole sweep a few minutes on 6 cores.

### 27.9 Recommendation (phase A)

1. If the user wants a Wi-Fi/5G-capable ADAPTIVE in 2.2.0, the candidate is **the packet train (TRAIN1T) with a one-field feedback in `tt_AckNackHeader.reserved`**: no version bump, no new submessage, v2.1/2.2 interoperable, no bytes added. It is the only candidate that follows the capacity in every family of the model, and it removes the 128 KiB startup problem on 100-200 Mbit/s links (in the model).
2. **Before any library work, measure on the Pi whether a reader can stamp per-datagram arrival times well enough** (27.6, implementation risk) and what the Pi's receive path does to a 29 KB train: a first, small Pi run with the train and the existing ACKNACK, no pacing change. That is phase B.
3. Without the wire change: nothing in the model beats the current ADAPTIVE; `adapt_hi` (the start rate) is a safe small gain and does nothing for 5G. The 2.2.0 position stays: fixed pacing at about 95% of the known bandwidth, ADAPTIVE opt-in experimental for Wi-Fi-class links.
4. The sentence in the 2.2.0 docs that gives the 8 Mbit/s start rate as the (untested) cause of ADAPTIVE's low rate on the 5G-like links should be reworded: the model does not support it (27.4).

### 27.10 Compatibility audit of the approved wire design, in code (2026-11-27)

The user approved 27.6(1) (a TRAIN bit in `tt_HeartbeatHeader.flags`, the arrival span in `tt_AckNackHeader.reserved`, no new submessage, no `tt_VERSION` change) on the condition that "reserved is read by nothing" holds in code on every path. Read from the source, not argued:

* **(a) HEARTBEAT flags.** `flags` is read at two places. `process_heartbeat()` tests `flags & tt_HEARTBEAT_FLAG_LIVELINESS`; the flags are then copied into `struct heartbeat_ctx`, whose only reader, `inform_subscriber_of_heartbeat()`, tests `ctx->flags & tt_HEARTBEAT_FLAG_FINAL`. The discovery summary sets `FINAL` and nothing reads the byte as a whole. So a reader that predates bit 2 ignores it: on a HEARTBEAT with FINAL clear it answers (an ACKNACK, with or without a gap) exactly as before. The rmw layer and the FreeRTOS build go through the same functions. **Confirmed.**
* **(b) `tt_AckNackHeader.reserved`.** Written at exactly two places, both zero: the data ACKNACK encoder (`send_acknack_*()`, the only ACKNACK a reader sends for a data endpoint) and `send_discovery_request()`. Read at none: `process_acknack()` decodes the header and uses `endpoint_id`, `seq_no`, `entity_id`, `sender_entity_id`, `bitmap_words` and the bitmap, nothing else. Nothing in `rmw_tickle/`, `platform/`, `examples/` or `tools` reads or validates it, and the repository has no Wireshark dissector (`find`: none). `include/tickle/tickle.h` documents the field as `reserved` with no meaning. An old writer therefore puts 0 there, and ignores what it receives. **Confirmed: the claim "reserved is read by nothing" holds on every path of this tree.** Two cautions that are not failures of the claim: (1) tests that build an ACKNACK by hand (`test_seq_wrap.c`, `test_tx_class.c`, `test_init_options_reliable.c`, `test_peer_discovery.c`, `test_data_frag.c`) leave `reserved` as it came (some declare the struct uninitialised), so a new writer must read the field **only while a TRAIN heartbeat is outstanding to that reader and only from that reader's next ACKNACK**, never from any ACKNACK; (2) section 3's ACKNACK row lists the body without the field, to be corrected when it gets a meaning.
* **(c) The contract of the new code** (not implemented; the tests of (d) get a new-build row when it is): a new reader writes a nonzero `reserved` only in the ACKNACK that answers a TRAIN heartbeat whose range it has arrival stamps for, and 0 in every other ACKNACK; a new writer reads `reserved == 0` as "no measurement" and falls back to the current estimator; a TRAIN bit from a build that does not send it cannot occur (no old build sets it).
* **(d) Interop, both directions, against released builds.** `tests/compat_train.sh [TREE-ISH ...]` (default: the `v2.1.0` tag and this tree) builds `tests/compat_train_driver.c` against each tree's own core and mock HAL, the way `tests/version_mix.sh` does, and drives it with the two new bit patterns: **R** a Subscriber is handed a HEARTBEAT with bit 2 set, with every high bit set, with and without a gap open, and must send exactly the datagrams the same HEARTBEAT without the bit draws (controls: FINAL set draws none, so the driver can tell a reply from none); **W** a reliable Publisher is handed an ACKNACK with `reserved` 0xBEEF and 0xFFFF, naming a gap and a pure acknowledgement, and must send exactly the repairs, and hold the same peer state, as with 0 (control: another bitmap draws other repairs). Run on `v2.1.0`, `a0dd559a` (the 2.2.0 head at the time) and this tree: **24 of 24 checks pass.** It is a whitebox test of the cores, not a two-process run: what it proves is the byte-for-byte equality of the old core's response, which is what interoperation rests on.

### 27.11 The receive-path probe (phase B step 1)

`examples/perf_hil/experiments/train_probe.c` and `train_probe_rig.sh`. No library change: it uses the real Linux HAL (`tt_receive()` / `tt_try_receive()` after `tt_rx_drain_start()`, receive offload as the HAL turns it on at a FRAG_CONT_L fragment, `tt_send_batch()` as core sends a sample's fragments) and, beside it, plain sockets with the kernel's software receive time stamps (`SO_TIMESTAMPING`), read one datagram at a time, in batches of 32 (`recvmmsg()`), and with `UDP_GRO`. A train is N datagrams of 1,468 B (a fragment on the wire) sent back to back every PERIOD ms; per train the receiver measures the span between the first and last datagram by every reader and says it against the ideal (N - 1) x (size + overhead) x 8 / rate, the number of distinct stamps (stamps more than 10 us apart are distinct: N = every datagram has its own stamp, 1 = the whole train under one stamp, the batching hiding the spacing), and how far the user stamp lags the kernel's. Output per cell: p5/p25/p50/p75/p95; `--csv` writes every train.

On the PC's loopback (no shaper, so the spans are those of an unshaped link and mean only that the readers run): the HAL without offload stamps a 20-datagram train over 22-51 us with 1-2 distinct stamps (on loopback the datagrams are less than 10 us apart, so this says nothing yet), with offload 12-44 us with 2, the HAL holding 8.9 datagrams per hand-out. The result that matters is the Pi's, on a shaped link.

```
# on each Pi (a checkout of ab/algo-select):
examples/perf_hil/experiments/train_probe_rig.sh build /tmp/train_probe
# from a host that reaches both (the tc rig: the two Pis in their namespaces, the link shaped by RATE_CMD):
SEND_EXEC="ssh <pi-a> sudo ip netns exec <ns-a>" RECV_EXEC="ssh <pi-b> sudo ip netns exec <ns-b>" \
RECV_IP=<b's address as a reaches it> SEND_BCAST=<a's broadcast> RECV_BCAST=<b's broadcast> \
RATE_CMD="<command that sets the link to $1 kbit/s>" RATES="4000 30000 100000 200000" TRAIN_SIZES="10 20 40" \
OUTDIR=/tmp/train_probe_out  examples/perf_hil/experiments/train_probe_rig.sh run | tee /tmp/train_probe_all.txt
```
84 cells of 200 trains (about 30 minutes at the default period); `TRAINS=50` for a first look. What to send back: `/tmp/train_probe_all.txt` and the `OUTDIR`.

## 28. The packet train in the library (2026-11-27, branch `ab/algo-impl`; default OFF; not validated on the Pis)

The user approved the wire design of 27.6 / 27.10 on 2026-11-27 and the receive-path probe came back GO (spans at 0.99-1.01 x ideal at 4-100 Mbit/s, one stamp per datagram on the HAL path; at 200 Mbit/s every mode read low, 0.94-0.98 at N = 20-40; a 4 ms-slot link's burst arrives within ~40 us). This section is what was built. Everything is behind `rate_control = tt_RATE_CONTROL_ADAPTIVE` (opt-in, experimental, needs `tt_LARGE_SAMPLES`); a context that is not ADAPTIVE sends today's bytes and runs today's code, bar the reader's stamps below.

### 28.1 What was built

* **Writer** (`tickle.c`, "The packet train, sending side"; `large_send_some()`, `train_begin()`, `train_sent()`). On an ADAPTIVE link the first K datagrams of a large sample go out in one batch past the link's bucket (`large_paced_count()` returns them unpaced; `pace_charge_batch()` charges them, so the bucket carries their debt and the rest of the sample waits for it at the pacing rate: the average rate stands), then a HEARTBEAT with `tt_HEARTBEAT_FLAG_TRAIN` (FINAL clear) naming the K-th datagram's seq_no. Per reader, a train is outstanding until its span comes back (`struct tt_PeerAck.train_*`). In the hybrid transport's run mode (AUTO fragmentation, a reader whose loss is measured) the head still goes as K MTU units, then the sample continues in runs.
* **Reader** (`train_rx_note()` in `process_frag_large()`, `train_rx_close()` in `process_heartbeat()`, `train_rx_take()` in the ACKNACK encoder). Each fragment of a sample's first `tt_TRAIN_MAX_K` (40) is stamped with `tt_get_ns()` as core handles it (per remote writer, `struct tt_TrainRx`, 4 writers, about 0.9 KB a context). A TRAIN HEARTBEAT computes the span between fragment 0 and the named last one; the next ACKNACK to that writer carries it in `reserved` in 8 us units (saturating at 0xFFFF = 524 ms), once. **0 unless all K fragments arrived, in order, and the span is for this sample**; 0 in every other ACKNACK; a span not sent within 1 s is dropped.
* **Estimator** (`pacing_adaptive.h`, `ap_train_sample()`; `rate_acknack()` reads `reserved`). The capacity sample is the wire bytes of the K - 1 datagrams after the first over the span.
* **Wire**: as 27.6: bit 2 of the HEARTBEAT flags, `tt_AckNackHeader.reserved`; no version change, no new submessage; docs/DESIGN.md section 3 updated.

### 28.2 Bounds, and why

* **K**: 16 datagrams (24 KB; 20 before 28.6) until the link is known, then about 10 ms of the estimate, between 16 and 40 (61 KB): 24 at 30 Mbit/s, 40 from about 50 Mbit/s up (the tc agent's finding that short trains read low at 200 Mbit/s: 40 datagrams are 2.4 ms there; the probe read N = 40 at 0.97-0.98). **The burst bound**: 40 datagrams, because the smallest queue the rig's links have is 100 packets (M and S: `limit` 100) and a train must leave room for what is queued; a standing queue that the train overflows loses fragments of it, and the reader then reports no span (no measurement). A sample shorter than 2 K datagrams has no train.
* **What the clock resolves**: the span is in 8 us units and read to +-1-2 us (probe); **spans under 16 us (two units) are not read**, and with a line rate of 1 Gbit/s a 20-datagram train spans 234 us (3.4% quantisation), a 40-datagram one 480 us.
* **Plausibility** (`ap_train_sample()`): no span, under 16 us, over 2 s, no rate, **above 1.25 x the cap (1 Gbit/s by default)**, or above 16 x the last estimate (a 4 -> 30 Mbit/s rise is 7.5 x): not read.
* **The filter** (`ap_train_median()`, `ap_train_apply()`): the samples of one large sample's readers are the least over them (one round); the last three rounds are kept. A round's value **below the last estimate is taken at once** (an over-estimate is the dangerous one); **above it, up to 1.5 x the last estimate at once**, and further only as far as the **median of the last three rounds** agrees (two of three). So one outlier high moves the estimate 1.5 x at most and is gone at the next train; one outlier low is taken and undone at the next (median of 30, 4, 30 is 30); a real step up of 7.5 x takes a second train. The estimate becomes BtlBw at 95% of it, the state CRUISE (a train ends the START search), and the **probes wait 12 s** (`train_fresh_until_ns`: the train has just said what they would find).
* **When trains read too high** (a link that releases a burst at its line rate: the tc agent's 4 ms slot): in the sample after one was applied, **two guard trips (queue or drop)** count it bad; two such samples in a row block rises from trains for 16 samples, in which a train is read only to go *below* the estimator's own bandwidth (which it finds without trains) and the estimate it gave is forgotten for that. The guards (queue, drop, stall) run as before and can lower the rate at any time.
* **Fallback**: a reader that answers with 0 (an older build, or no whole train) leaves the estimator as today's; **three trains in a row unanswered with a span stop trains to anyone on the link for 16 samples** (the cost of an older reader is a 30-60 KB burst a sample, three times). Without trains `ap_train_*` never runs. A believed prior (ANCHOR) is only corrected by a train 40% below it.
* **Multi-reader**: each reader's span is a sample of the same round; the link's estimate is the least.
* **Not trained**: a destination that is not UDP (a same-host segment), not RELIABLE, a broadcast destination, a reader the hybrid transport has not yet measured under AUTO fragmentation (`hybrid_peer_unmeasured()`: its first samples go one datagram a call so that its loss is measured, never as a train) - so under AUTO the first samples have none; force MTU fragmentation (`-F mtu`, `net.large_fragmentation = tt_LARGE_FRAGMENTATION_MTU`) for trains from the first sample.
* **Cost**: the reader reads the clock once for each of a large sample's first 40 fragments (not only for an ADAPTIVE writer's: it cannot know) - about 1 us a sample.
* **The bucket's debt** is charged at the pacing rate of the moment: a first train at the 8 Mbit/s start rate charges 30 ms, so the first sample's rest waits that long even if the train then says 200 Mbit/s. Later trains charge at the known rate (2-3 ms).

### 28.3 Tests

`tests/test_train.c` (new; 19 tests, all pass): the estimator on synthetic spans (first sample, an immediate drop, a bounded rise and one the median confirms, the dip's recovery, an outlier high bounded, implausible samples, the least over a round's readers, trains blocked when they read too high and the block's end, a believed prior, no trains = no change); the reader (a complete train's span, none for a missing / reordered / too long / single-datagram / stale one, saturation, a sequence wrap, a new sample's fragment 0 starting over, one slot a writer); the writer on a mock ADAPTIVE link (20 fragments at one send time, the TRAIN HEARTBEAT names the 20th with FINAL clear, the 21st waits for the debt, the reader's train is outstanding with its length and wire size; an answer of 30 Mbit/s sets BtlBw to 28.5 and the bucket; an answer of 0 changes nothing; a stray nonzero `reserved` with no train outstanding is not read; three unanswered trains stop them for 16 samples; none off an ADAPTIVE link, for a short sample, or under AUTO while the reader is unmeasured; K by link speed). `tests/compat_train.sh v2.1.0 a0dd559a WORKTREE`: 32 of 32 (the reader answers a TRAIN HEARTBEAT with the span, with 0 for a short train and for an ordinary HEARTBEAT; builds without the train answer every HEARTBEAT as before; a writer ignores `reserved`). The guards of `tests/test_adaptive_pacing.c` (frozen state, probe storm, replays) and `tests/test_rate_control.c` pass unchanged; the wire identity tests (parent 0d9b337f) pass for `rate_control` OFF.

A loopback run with the real HAL (a writer and a reader context in one process, `tt_SEGMENT_ENABLED=0`, UDP over `lo`, 256 KiB samples, MTU fragmentation) shows the plumbing end to end: 6 of 6 samples delivered, a train per sample (K = 20, then 40 once the estimate is above 50 Mbit/s), every train answered with a span, the writer reading it (the first: 214 Mbit/s; the later ones above the line rate or 16 x the estimate and rejected, as loopback reads). It measures nothing about a link.

### 28.4 What is NOT tested

* **Any Pi, any real link.** All numbers of 27 are a model's; the library has run only on the PC's loopback and the mock HAL.
* **That the send path keeps the train back to back on the wire.** The train goes out through `tt_send_batch_nonblocking()` (`sendmmsg()`, and `UDP_SEGMENT` when the HAL has send offload on); the probe's sender was `sendto()`. `train_probe_rig.sh` with `SEND_HOW=hal` (its default) measures the HAL sender at `TT_UDP_OFFLOAD=0` and 1; **that run is needed before the Pi benchmark means anything.** If the sender coalesces or spaces the head, the train reads the sender's spacing, not the link's.
* **A burst-forming link** (slots, aggregation): the defence (`AP_TRAIN_BAD_*`, the plausibility bounds) is unit-tested on synthetic samples, never on a slotted link.
* **The estimator over a real rate step, a real loss pattern, or several readers on a network** (the least over a round is tested at the estimator level only).
* **A reader's stamp is taken when core handles the fragment**, not when the HAL read it: a reader slower than the link measures its own speed (about 5 us a datagram at the HAL's rate, above 1 Gbit/s).
* **FreeRTOS** builds compile the same code; not run. **Hybrid run mode** with a train head is exercised by no test.

### 28.5 The Pi benchmark (the tc agent)

Same harness as the 27/5G runs (`wtc_run.sh`, branch `ab/wifi-adaptive-s1`): the TickLE nodes of the ADAPTIVE arm built from `ab/algo-impl`; **arms `tickle-ad` (AUTO fragmentation) and `tickle-ad-fmtu` (forced MTU, trains from the first sample)**, against `tickle-ad` built from `448b685f`, `tickle-p95` / the fixed arm, CycloneDDS and Fast DDS; patterns P3-P7, the rate step (`RATE_STEP`), M1 M2 S1 S2, N1-N4 (the chains `wtc_chainVB.sh`, `wtc_chainRS2.sh`, `wtc_chain5g.sh`); 128 KiB and 1 MiB. **First**, the probe with the HAL sender: `SEND_HOW=hal train_probe_rig.sh run` (27.11), at 100 and 200 Mbit/s, `TT_UDP_OFFLOAD` 0 and 1.

### 28.6 The smoke gate (2026-11-28/29): what failed, and the fix (`ab/algo-impl` after 19535591)

The tc agent's 20-run smoke (two Pis, netem, `TT_UDP_OFFLOAD=0`; `ab/wifi-adaptive-s1` cf2e05fb, `wifitc/results/TRAIN_SMOKE_GATE_FAIL.md`) failed: with forced MTU at 1 MiB the rate fell to 0.4-0.9 Mbit/s and stayed (M1 13/15 delivered, N2 8, P7 8, the rate step 9, S1 7). The trains themselves measured right (heads 392-410 us apart at 30 Mbit/s against 402 ideal; 30.5 Mbit/s estimated, none rejected). What went wrong, from its RATETRACEs and the code:

1. **Overshoot after a train.** The round that holds a train delivers its burst at once and read up to `AP_SAMPLE_CAP_PCT` (1.5 x) of the rate: the BtlBw max filter took 43.5 on a 30.5 Mbit/s train (228.9 at N2) and the rate followed into a queue. **Fix:** for `AP_TRAIN_FRESH_NS` (5 s, renewed by every train) a round reads at most 95% of the train's estimate.
2. **The train's own queue tripped the guard.** The round trips of the train's datagrams wait behind the train itself. **Fix:** they are not the queue guard's (`ap_note_train_units()`: the units of the latest train; still RTprop's minimum filter's).
3. **Those trips counted against the train**, and two such samples blocked rises from trains (`train_block` 13-16 at the end of every failed run). **Fix:** only guard trips after the train has settled (`AP_TRAIN_SETTLE_NS` 200 ms + 2 RTprop after it was applied) count (`train_late_trips`).
4. **No recovery.** In block mode the estimate was replaced by the collapsed BtlBw, so the next train that read the link was rejected as more than 16 x it (train_rejected 1-8). **Fix:** the block no longer touches the estimate, and the 16 x bound is against the most the recent trains said; a train after a collapse lifts the rate at once (it is not a rise over the last *train*).
5. **Nothing stopped the guards' cuts.** **Fix:** while a train is fresh and the link has confirmed it (a round after it settled delivered at least half of it), the rate is floored at 25% of it; a train the link never confirmed (a burst-forming link's reading) gets no floor, and a block clears the fresh window (no cap, floor or probe hold from trains that read too high).
6. **K against the queue**: the S profiles' netem limit is 40 packets, not 100. **Fix:** K's least is 16 datagrams (24 KB), still 10 ms of the link up to 40.

`tests/test_train.c` has a test for each (25 tests). Not yet run on the Pis: the tc agent's smoke is the gate before any full run.

### 28.7 The second smoke (2026-11-29, cfca6eeb): 17 of 20; what still failed, and the fix

The tc agent's rerun (`ab/wifi-adaptive-s1` 730ab59c, `wifitc/results/TRAIN_SMOKE2_GATE_FAIL.md`): AUTO 15/15 in all 10 runs, the overshoot gone (M1 ends at 29.0 Mbit/s, N2 at 198.7, 0-2 queue trips), and the N2 floor cost no repairs (1,133 and 1,093 retransmissions against 1,153 for 448b685f). Forced MTU at 1 MiB still collapsed on S1 (6/15), the rate step (10/15) and P7 (9/15), with train_block at 12-16 and train_rejected 0; the 448b685f forced-MTU control held all three. From its traces:

1. **The trains were blocked for a queue that was not theirs.** The trips after settling came from the estimator's own queue on a link that had delivered what the train said; they were counted as a train that read too high, and the block then stopped the next train from lifting the rate. **Fix:** guard trips count against a train only if the link never delivered at least half of its estimate after it settled (`train_confirmed`). A burst-forming link's reading (900 Mbit/s read, 30 delivered) is still caught.
2. **The floor could not hold a collapse** because it needed a round delivering half the estimate, which a collapsed rate cannot. **Fix:** its base is the most any round delivered after the train settled (`train_delivered_bps`, at most the estimate), kept through a collapse, lowered by a train that reads less, cleared by a block: 25% of that.
3. **The first sample overran S1**: the train and a paced round at the 8 Mbit/s start rate, 42 units in flight 61 ms in, into a 40-packet queue. **Fix:** the link's first train is answered before the rest of its sample goes (at most 200 ms, once a link: `train_waited`).
4. **The paced units after the train queue behind its drain too.** **Fix:** the queue guard ignores the round trips of the train's units and as many after them (2 K units).

Not changed: a stale round trip keeping the queue guard's verdict (the agent's point c); the drain ends after `AP_DRAIN_MAX_ROUNDS` as in 448b685f, which held these cells. `tests/test_train.c`: 27 tests (two new, the floor and the first-sample wait updated).

### 28.8 The third smoke (2026-11-30, 9b4d0d0f): 18 of 20; the cause of the S1 collapse, and the fix

The tc agent's third run (`ab/wifi-adaptive-s1` b9ecbf84, `TRAIN_SMOKE3_GATE_FAIL.md`): train_block, train_rejected and train_bad 0 in all 20 runs, N2 and P7 clean, the rate step recovering (one sample lost), the first round within S1's queue (22 units in flight). S1 1 MiB with forced MTU still collapsed (6/15; 237 queue trips, final rate 0.6 Mbit/s): the round trips rose as the rate fell (69 -> 181 ms, RTprop 11.8 ms), and units sent less units held stayed at 16-22 whatever the rate (448b685f: 4), so every round trip was 16 units of send time long.

**Cause, from its RATETRACE:** the reader's first ACKNACK is the estimator's baseline - nothing counted, because the reader's count of units held is in its own sequence space. In 448b685f that ACKNACK came a few units into the first sample. With the first-sample wait of 28.7 it is the answer to the link's first train, and it already holds the train's 16 units: they became the baseline, `held` ran 16 units behind `units_sent` for the rest of the run, and each round trip sample was taken against the unit 16 before the one it should have been - 16 units of send time too long, which the queue guard read as a queue, cut the rate, and so lengthened. **Fix** (`rate_acknack()`): a first ACKNACK from a reader that a train was sent to takes the train's first unit as its baseline, so the train's units are counted. `claim_peer_ack()` now clears `rate_units_valid` and the train state of a reused entry. Test: `test_the_first_acknack_counts_the_trains_units` (28 tests).

Not changed: the guard's verdict on a stale round trip (the agent's point 3: 8 rounds at most, 0.8 s); with the offset gone the round trips it acts on are the path's.

### 28.9 Tuning round after the full benchmark (2026-11-30, from 86e92d39)

The full run (222 runs, 0 samples undelivered in the 180 new-arm runs; `ab/wifi-adaptive-s1` 42062ee0, `WIFI_5G_TRAIN_ADAPTIVE.md`) left four targets. Diagnosed on its raw data (`~/rig_results_safe/wtc_train4_20261130`) before any change:

1. **S1 1 MiB, p50 2,401-2,404 against 448b685f's 2,258 ms (+6%).** In all six S1 1 MiB runs the rate sits at 3.79-3.82 Mbit/s (p50), 95% of a train estimate of about 4.02; 448b685f converged on 4.03. A 1 MiB sample at 95% of the link takes 1/0.95 = +5.3% longer, which is the gap. **Change:** `AP_TRAIN_RATE_PCT` 95 -> 100: the train measures what the link carried (wire bytes over the span), and 448b685f's own estimator settled on that rate; the round-read cap after a train follows (at most the estimate). **Cells it can affect: every cell after a train** (forced MTU from the first sample, AUTO from the second): the rate is up to 5% higher, so transfer times fall by up to 5% and a link that a train over-reads queues a little more before the guards act. The trains read low at 200 Mbit/s (the probe: 0.94-0.98), so N2 stays below its link.
2. **N2 1 MiB retransmissions 2,216-2,408 against 1,773 (fixed 2,033).** The rate floor is not the lever: in all six N2 1 MiB runs the rate follows the blockages down (p10 4.4-7.5 Mbit/s, minimum 2.3-4.4) and no drain or queue trip holds it; units in flight are 138-181 (16-21 ms of 200 Mbit/s, the path's round trip). The repairs follow the rate the near-outages (50-100 ms of 100% loss) hit: 448b685f ran N2 at a median 37 Mbit/s (p50 221 ms, 634 retransmissions in that run), fixed 95% at 156 (2,033), the new build at 99-197 (2,216-2,479). Fewer repairs need a lower rate when an outage begins, which is the 64-66 ms p50; or noticing the silence sooner than `AP_STALL_QUIET_NS` (200 ms), which risks false stalls on a reader's ACKNACK jitter. **No change: a trade-off, not a defect.**
3. **N2 128 KiB 16-19 against 14 ms, N3 128 KiB AUTO 29 against 27.** The rate is at the link (N2 p50 197 Mbit/s, N3 96.7); no guard holds it (N3 sets qover in 31-36% of rounds - a handover's delay step read against the old RTprop - but never drains). The gap is the paced tail: an unpaced stack hands the kernel all 89 datagrams at once, a paced one sends the 49 after the train a few at a time, each wait a scheduler wake. Item 1's +5% shortens it by about 0.3-0.5 ms; **no cause beyond that was identified that does not mean not pacing a sample of that size.**
4. **AUTO 128 KiB settling in about 4 s.** Under AUTO the hybrid transport sends a reader's first samples one datagram a call until it has measured that reader's loss (`hybrid_peer_unmeasured()`), and the train waits for that: the first train is the second sample's, 4 s in at 0.25 Hz. **It can be answered sooner only by sending a train while the hybrid transport measures** - a burst in the frames its first loss estimate rests on, which is what that rule was made to avoid (2026-10-15, I1L). Not changed without a decision.

`tests/test_train.c` (28 tests) follows the 100%. Not yet run on the Pis.

## 29. 2.3.0 research: burst budget, loss-aware share, re-train (2026-12-01, branch `ab/algo-2.3`; default OFF)

Goal (set by the user): with ADAPTIVE on, beat or tie CycloneDDS and Fast DDS in every cell of the Wi-Fi/5G benchmark (15
workloads x 128 KiB / 1 MiB). In the N2 and N3 128 KiB cells, which are at the link's floor, the target is no LOSE. No
regression against `519fd93f` (100% share; S1 1 MiB 2,281 ms). The base is `519fd93f`; the 97% build (branch `ab/algo-r3`) is a data
point only (the rig's round 3: fewer repairs, S1 1 MiB +3% against 100%).

### 29.1 What was built (the model's candidates b, s, r; algosim `C_LIB`, `results/r23/`)

* **b - burst budget** (`ap_burst_next()`, `train_begin()`, `large_send_mtu()`). A sample's head of B >= K datagrams goes
  unpaced: the train's K first, charged to the bucket as before, then B - K more that are **not** charged (the bucket
  is put back as it was before them). B is AIMD on the head's completeness, decided when the next sample begins:
  +8 after a head that lost no more than random loss explains (1 + 2 x p x B datagrams asked for again, p the paced
  part's loss), halved otherwise, never under K, at most 64 (4096 before 29.7). It starts at K, so the first samples are as before. The
  head's units are kept out of the queue guard as the train's are (`ap_note_train_units(B)`).
* **s - loss-aware share** (`ap_loss_share_pct()`, `ap_loss_ewma()`). The share of a train's estimate is
  AP_TRAIN_RATE_PCT / (1 - p), p the paced part's loss (EWMA over samples, a quarter of the newest; at most 5 % since
  29.6, 20 % before), or AP_TRAIN_RATE_PCT when the last sample tripped a guard (any since 29.6; after its train settled
  before). Reasoning: netem draws its loss
  ahead of its queue, so a lost datagram takes no link time and the link carries 1 / (1 - p) of what arrives. **On a
  real Wi-Fi link a lost frame does take air time; there this reads high and the guards must answer it.** Part of its
  model gain (S2 1 MiB) is therefore emulator-specific.
* **r - re-train** (`train_retrain()`, `train_rx_note()`; `tt_TRAIN_RETRAIN_EVERY` 256). At fragment j x 256 of a
  sample whose head had a train (j >= 1, room for 2 K after it, no train to the destination's readers open), the next
  K datagrams go as a train again (unpaced, charged) and their own TRAIN HEARTBEAT closes it. A fixed convention, no wire
  change: the reader stamps fragments j x 256 .. j x 256 + 39 as it stamps a sample's first ones. An older reader
  answers a re-train with 0; re-train misses are counted apart (`tt_PeerAck.train_retrain`): two in a row stop
  re-trains for 16 samples, and never count against the head's trains. Why: the rise limit (1.5 x, then the median of
  three) holds a 10 -> 30 Mbit/s step for about one sample; the rig shows it (P5a/P5b up-step recovery, median 5.9 s in
  round 2), the model 4.1 s, with re-trains 0.3 s.
* **f - a 2 ms reader tick: not built.** The library's reader already answers a non-FINAL HEARTBEAT at once and asks for
  a new gap at once (`maybe_arm_acknack_retry()`); its retry timer is RTT-adaptive. The model's 8 ms tick stands for the
  Pi's executor and `recvmmsg` bunching, which the library has no knob for. Without f the model shows small
  regressions against `lib100`: P3 1 MiB +10 ms (4/6 seeds faster/slower), P4 128 KiB +5, P6 128 KiB +4, M1 +3 (the
  burst's losses waiting a tick); with f they were 0 +- 1. Whether the Pi's reader behaves like the 8 ms tick or
  better is what the smoke shows.

Model expectation for this build (`lib100+bsr` against `lib100`, 10 seeds, median of per-seed differences): P5a/P5b
1 MiB -230 ms, S2 1 MiB -93, P7 1 MiB -35, N4 1 MiB -31, S1 1 MiB -21, N4 128 KiB -10, N1 -7/-13, P5a 128 KiB -23;
the regressions above. Wire bytes per delivered byte rise most on S2 1 MiB (1.091 -> 1.116) and S1 128 KiB
(1.010 -> 1.034).

### 29.2 Tests

`tests/test_train.c` (43 tests): the share, the loss estimate and the AIMD (pure functions); a burst of 48 after a
train of 16, back to back, the 49th datagram waiting for the train's debt only; a re-train at fragment 256 whose
HEARTBEAT names fragment 256 + K - 1, both answers applied; a reader that answers heads only - re-train misses
counted apart, two stop re-trains for 16 samples, the head's trains and `train_skip` untouched; a reader that stamps a
re-train from fragment 256. `tests/compat_train.sh`: a re-train is answered with its span by this build, with 0 by
`519fd93f` (the first train's release), n/a for v2.1.0.

### 29.3 Not tested here

The Pis. Multi-destination samples (the burst and share are decided on the first destination; the others get the
same burst). Real Wi-Fi air-time loss (s reads high there).

### 29.4 The rig's smoke (d52145db, 2026-12-01): P3 1 MiB AUTO, and the fix

The smoke (`ab/wifi-adaptive-s1` be5e923f, `TRAIN23_SMOKE_GATE_FAIL.md`) passed S1 1 MiB (AUTO 2,255, fmtu 2,261 ms
against 2,281), delivery (0 undelivered) and the wire (forward bytes per delivered byte below both DDS arms in all 10
cells, 1.050-1.224), and failed the 2% rule on three AUTO cells: P3 1 MiB (662 against 628-633 ms, 3,098
retransmissions against 353), N4 1 MiB (797 against 740-743) and P5a 128 KiB (100 against 84-113, inside 519fd93f's
spread).

**P3 1 MiB AUTO: every train stopped for 16 samples.** Its RATETRACE shows probe-up rounds (ph 1) in every sample
from 40 s to 120 s - 16 samples at 0.2 Hz - and none before or after: no train was fresh, so the estimator ran alone and
overshot the falling link (rounds read 34-43 Mbit/s on a 21 Mbit/s link). Three unanswered trains in a row start
TRAIN_SKIP_SAMPLES, meant for an older reader. But a reader with the train answers 0 for a train with one datagram lost:
at 1 % loss and K = 20, with the HEARTBEAT and the ACKNACK, about 20 % of trains, so three in a row somewhere in a
39-train run is likely (about 1 in 4). Not new in 2.3.0 (519fd93f has the same rule); the fmtu run was spared by
chance. **Fix:** a reader that has answered a train (`tt_PeerAck.train_capable`) has it, and its unanswered trains stop
nothing; the same for re-trains (`retrain_capable`). An older reader never answers and is skipped as before. New
counters for the bench: `tt_RateControl.trains_sent`, `retrains_sent`, `retrain_answers`, `train_skips`,
`retrain_skips`. N4 1 MiB (GE loss: more trains lost) can be the same mechanism; P5a 128 KiB is within the spread.
Still open: a sample after an unanswered train is not fresh either (AP_TRAIN_FRESH_NS 5 s against a 5 s period).

### 29.5 Prepared, not pushed: a train's freshness carried over one missed train

A train is fresh (round cap at its estimate, the floor, probes held) for AP_TRAIN_FRESH_NS = 5 s from its answer; the
rig publishes every 4-5 s, so the sample after an unanswered train (about one in five at 1 % loss) runs on the estimator
alone. **Change:** when a sample with a train begins less than AP_TRAIN_CARRY_NS = 10 s after the last train was
applied, the freshness is extended to that sample's start + 5 s (`ap_train_carry()`, from `train_head()`): at the rig's
4-5 s period one or two missed trains are carried, never more than 10 s after the train; nothing while trains are
blocked. Cost: on a link that rose during a
missed train, probes wait one more sample (the next answered train lifts it anyway, bounded by the 1.5 x rise limit as
before). To be pushed only after the smoke on 813a6058 is scored (one variable at a time).

### 29.6 The second smoke (813a6058): S2 1 MiB, and two fixes (prepared, not pushed)

P3 1 MiB (625 / 632 ms), N4 1 MiB (651 / 696, better than 519fd93f's 741 / 775) and P5a 128 KiB (59 / 47) passed; S2
1 MiB failed on both arms (`ab/wifi-adaptive-s1` e25e89f6, `TRAIN23_SMOKE2_GATE_FAIL.md`), P6 128 KiB AUTO by 1 ms.

* **S2 fmtu: the loss-aware share fed itself.** Its rounds read 5,078 and 5,713 kbit/s on a 4 Mbit/s link from 8 s on,
  while the train estimate held 4,064: 5,078 is 4,064 x 1.25, the round cap at the 20 % ceiling. The share overflowed the
  40-packet queue, its drops read as the paced part's loss, and the guard that should hold the share counted only trips
  after a train settled. **Fix (commit 1):** the share reads at most 5 % (105 %; S2's Gilbert-Elliott mean is 5.2 %),
  and any queue or drop trip in a sample holds it at AP_TRAIN_RATE_PCT for the next.
* **S2 AUTO: the link's first three trains went unanswered** (Gilbert-Elliott bursts, 70 % loss in the bad state), the
  reader had never answered, so the older-reader stop ran 16 samples - the whole 60 s run - and the estimator alone
  swung 1.0-8.0 Mbit/s (58 drop trips). **Fix (commit 2):** an unanswered train counts toward the stop only if it
  arrived whole as far as the writer can tell: a train with a datagram the reader asked for again was lost, and an older
  reader never asks for one more than anyone does. The miss of an intact train - an older reader, or a lost HEARTBEAT
  or ACKNACK - still counts.
* S2 fmtu's sample 0 undelivered, and AUTO's sample 2: not diagnosed from the writer's side (the reader's `.far` is
  needed); AUTO's followed a rate of 1.1 Mbit/s for a 1 MiB sample every 5 s.

### 29.7 The full benchmark (bdec801c): P3 retransmissions, and the burst's ceiling (prepared, not pushed)

The 360-run benchmark (`ab/wifi-adaptive-s1` 2c63ac70, `WIFI_5G_TRAIN_ADAPTIVE_23.md`): 0 samples undelivered; at
1 MiB AUTO 13/1/1 against fresh CycloneDDS and 15/0/0 against Fast DDS, fmtu 12/2/1 and 15/0/0; at 128 KiB AUTO 11/4/0 and
13/2/0, fmtu 9/6/0 and 14/1/0; against 519fd93f no loss at 1 MiB and one sub-ms loss at 128 KiB (M1 fmtu); forward tap
bytes per payload byte 1.039-1.222, below both DDS arms in all 30 cells. Left: P5a 1 MiB against CycloneDDS (883 vs
842 ms, both arms), and retransmissions above 519fd93f's at 1 MiB on P3 (AUTO 756-1,086 against 346-379; fmtu 617-626
against 317-796), P5a fmtu, RS AUTO and P6 AUTO.

**P3: the burst's AIMD cycles against the 100-packet queue.** The rate is not the cause (RATETRACE: rounds over
1.3 x the capacity only in AUTO's first 20 s, before its first trains; none after, either arm). 519fd93f's ~350 is the
link's 1 % of 32,535 datagrams. The burst grows 8 a sample while its head loses no more than random loss explains, past
the queue (about 100 datagrams on these links), overflows, halves, and grows again - each cycle a few dozen drops. The
model shows the same: `lib100+bsr` sends 177 datagrams more than `lib100` on P3 1 MiB (6 seeds), b being the part
(r and s alone: -33 to -40). **Change:** AP_BURST_MAX 4096 -> 64. In the model (10 seeds, `lib100+bsr` against
`lib100`): P3 1 MiB +10.3 -> -1.6 ms and its extra datagrams 177 -> -32; P4 128 KiB +5.4 -> -1.0; P6 128 KiB +4.2 ->
+0.2; M1 +2.9 / +3.1 -> +1.2 / +0.7; the gains kept (P5a/P5b 1 MiB -223, P5a/P5b 128 KiB -19/-17, N1 128 KiB -6.4, N4
-7/-22, P7 1 MiB -32, S2 -18/-93). Alternatives measured and not taken: a cap of 48 (loses N1 128 KiB and P7 1 MiB), a
cap in ms of the train's estimate (20-40 ms: loses P5a/P5b 128 KiB, whose gain is a burst after a step up while the
estimate is still the old one), and halving on two losses in the head's last quarter (keeps the P3 rise at +29). A
fixed 64 is a constant against the rig's 100-packet queues: a real access point's queue is usually longer, so it
is conservative there; a link with a shorter one (S, 40) is found by the AIMD below it as before.

Reproduce: algosim reads BURST_CAP (datagrams), BURST_MS (ms of the train estimate) and BURST_TAIL (losses in the
head last quarter that halve it) from the environment; `ARMS=lib100,lib100+bsr BURST_CAP=64 run23.py ...`.

### 29.9 S2 1 MiB start-up stall (8d4a5d71 smoke), and two candidate fixes (local branches)

The burst-cap smoke's S2 1 MiB fmtu run (`wtc_train11_20261202`): sample 0 took about 15.8 s, 1,383 retransmissions.
* **The link's first train went unanswered**: RATETRACE shows START (st 0) through all of sample 0, the rate 8.0 ->
  12.6 Mbit/s on a 4 Mbit/s link with a 40-packet queue; the first train was answered at about 4.2 s (st 1, 4.27 Mbit/s).
* **Why the repairs took 12 s** while the rate held 4.1-4.3 Mbit/s: the overflow lost about 300 datagrams, and a repair
  goes only while the link's backlog stays within two bursts (`pace_repair_allowed()`: 9,349 deferred); the rest waits
  for the reader's next request, which comes at its retry interval - stretched by a 423 ms round trip taken in the
  overflowed queue. The pcap shows repairs in batches of 8 and the watermark moving 10-25 units every 0.4-1.4 s; samples
  1-5 queued behind them.
* **Not the 64 cap**: the burst budget starts at K, so sample 0 has no burst; on the S links the budget is below the cap
  as on bdec801c. The same start-up race as bdec801c and 519fd93f whenever a link's first train is lost.

**(a) `ab/algo-2.3-s2a`**: after the first train's wait expires unanswered, the rate stays under AP_TRAIN_CAUTIOUS_BPS
(4 Mbit/s) until a train is answered (`ap_train_first_unanswered()`). **(b) `ab/algo-2.3-s2b`**: a reader answers a train
that lost one datagram between its first and last, the span scaled by last / (last - 1) (exact where the lost datagram
took no link time, a gap's worth low where it did); two lost, or the first or last, still get 0.

algosim (BURST_CAP 64, `lib100+bsr`, 6 seeds; first-sample latency, ms; FORCE_FIRST_MISS makes the link's first train
unanswered):

| cell | strict reader, first train answered or not as it falls | first train forced unanswered | forced, with (a) | (b) |
|---|---|---|---|---|
| N2 1 MiB | 76-96 | 384-468 | 2,381-2,432 | 76-96 |
| N2 128 KiB | 37-64 | 254 | 427-445 | 37-64 |
| P3 1 MiB | 321-957 (two seeds missed) | 510-957 | 2,393-2,433 | 320-341 |
| P3 128 KiB | 59-330 | 248-330 | 427-452 | 59-60 |
| RS 1 MiB | 321-957 | 510-957 | 2,393-2,433 | 320-341 |
| S2 1 MiB | 2,365-2,685 | 2,402-3,213 | 2,466-2,576 | 2,365-2,502 |

(a) costs a fast link about 2.3 s on its first 1 MiB sample (0.4 s at 128 KiB) whenever its first train is lost, and
the per-run p50 moves little (RS 1 MiB 320 -> 322-389, P3 128 KiB 82 -> 88-96). (b) costs nothing in the model and turns
the seeds whose first train lost one datagram into answered ones (P3 / RS 1 MiB 957 -> 323); it does not help when two
are lost, or the HEARTBEAT or the answer is (S2's bursts). algosim does not reproduce the 12 s repair stall (its
repairs are not held to two bursts a request): its S2 forced-miss first sample is 2.4-3.2 s.

### 29.11 The START collapse on S2 1 MiB AUTO (2e200dcf settle run), and its fix (branch `ab/algo-2.3-start`)

One of nine S2 1 MiB AUTO runs on 2e200dcf (`wtc_s2settle_20261203`, round 2) fell to 0.1-0.15 Mbit/s for 17 s right at
its start; three samples were dropped from the send ring (`large_tail_abandoned` 3). No train was involved: the pcap
holds no TRAIN HEARTBEAT and no ACKNACK with a span before it - AUTO's first samples measure the reader one datagram a
call, without trains. The cause is START:
* its first round spanned the 2 s between the context's start and the first publish (el 2,062 ms, 41 sent, 4 held) and
  read 23 kbit/s; BtlBw was 0, and an application-limited reading larger than BtlBw is taken - so it was;
* the next round went on repairs in a loss storm and read 150 kbit/s (the reader leaves repairs on their way out of its
  held count); START's overshoot guard cut to max(150k, 23k / 4) and CRUISE sat there, probing up 25 % at a time.

**Fix:** (1) an application-limited round does not set BtlBw from nothing (`ap_end_round()`); (2) START's overshoot cut
stops at the start rate / AP_START_CUT_FLOOR_DIV (8 / 4 = 2 Mbit/s; `ap_drop_guard()`); the drop guard in CRUISE still
goes lower on a slower link. Not built, though asked: reading a sample's first round from its first send. In the
replay it made START take the first round's reading - 4 units held one round trip in, 0.8 Mbit/s - and cut 8 to
1.6 Mbit/s at once; (1) keeps the idle out without it. Tests: the 2 s idle-then-publish replay (BtlBw stays 0, START at
8 Mbit/s) and the overshoot cut (2 Mbit/s, then lower in CRUISE).

algosim (10 seeds, `lib100+bsr`, BURST_CAP 64, TRAIN_RX one; S2 S1 N2 P3 N4 M2 P5a P5b at 128 KiB and 1 MiB): no change
in any cell when the first train falls as it may; with the link's first train forced unanswered, S2 128 KiB p50 +11.5 ms
(4 seeds faster, 6 slower) and S2 1 MiB undelivered 4 -> 3, the rest 0. The model starts its first sample at t = 0 and
has no hybrid measurement, so it does not reproduce the collapse itself.

### 29.12 START on S1 1 MiB AUTO: readings taken in its own queue, and a drain that ratcheted down (branch `ab/algo-2.3-start2`)

The de3a0c55 smoke's S1 1 MiB AUTO run dropped samples 1 and 4 from the send ring. RATETRACE: START read 6.9-7.7 Mbit/s
on the 4 Mbit/s link in 27-30 ms rounds while the newest round trip was 93 ms on a 12 ms path - its own queue, with units
whose repairs were on their way counted held - took the rate to 10.1 Mbit/s and left START at 7.6; the 40-packet queue
overflowed, and the queue guard then held the rate at 0.6-0.8 Mbit/s for about 10 s on round trips of about 175 ms. The
same start shows in 2e200dcf's own smoke run of the cell (readings 4.0 -> 7.6, rate 10.1), which did not collapse.

**Changes (ADAPTIVE only, no wire change):**
1. START takes no reading, and does not move its rate, from a round whose newest round trip exceeds AP_START_RTT_X (2) x
   RTprop (`ap_start_distrusts()`).
2. Nor from a round that read more than AP_START_JUMP_PCT (125 %) of the one before while repairs are about (the round
   went on repairs, or one went out within two round trips).
3. Queue trips within one drain cut BtlBw no lower than its value when the drain began over AP_DRAIN_FLOOR_DIV (2)
   (`ap_queue_guard()`, `drain_floor_bps`): each trip used to cut BtlBw to the round's delivery again, and the round
   trips after a cut still carry the queue being drained and the recovery of what it lost. Tried first and dropped:
   taking no queue-guard round trip within two round trips of a repair - it failed `test_adaptive_pacing`'s two-reader
   cell (mean queue delay 107.6 ms, repair share 30 %).

Tests replay the S1 start (a 26 kB / 27 ms reading at a 93 ms round trip: not taken, rate held; the same reading with
repairs about: not taken; without either: taken), the drain (six trips at 175 ms round trips with 0.32 Mbit/s delivered:
BtlBw stays at or above half of 4.05 Mbit/s; without the floor it fell further and tripped half as often), and keep the
S2 idle start (29.11).

`test_adaptive_pacing` (the in-tree link model), against de3a0c55 (2e200dcf is identical there): S1-like 1 % loss p50
2,297 -> 2,325 ms (max 2,309 -> 2,432; part 1); tc S1 2,287 -> 2,290 (max 2,308 -> 2,411); tc S2 2,866 -> 2,841 (max 8,340
-> 9,692; part 3); tc M2 394 -> 404 (max 634 -> 982; parts 1 and 2); tc M1 314 -> 316; M2-like 579 -> 563 (max 711 ->
1,127); watermark jumps 2,614 -> 2,309 (repairs 1,608 -> 1,036; part 2); two readers 4,872 -> 4,803 and the rise after the
step 3,912 -> 1,022 ms, three readers 7,489 -> 7,336. Every check passes.

algosim (10 seeds; S1 S2 N2 N4 P3 P5a P5b M2 at 128 KiB and 1 MiB; against 2e200dcf and de3a0c55): the median per-run
p50 change is 0 in every cell, with the first train answered as it falls and with it forced unanswered, except S2 128 KiB
forced: +11.5 ms against 2e200dcf (4 seeds faster, 6 slower; 0 against de3a0c55). No undelivered sample. The model
starts on a known link (its trains answer from the first sample) and does not reproduce the START overshoot or the
drain, so the rig decides.

### 29.15 The S1 / S2 1 MiB AUTO worst samples (start3 A/B, aa394c1e), and their fixes (branch `ab/algo-2.3-tail`)

The worst samples against CycloneDDS's maxima (S2 4,611 ms, S1 2,732 ms) were each a run's first sample: S2 r3 9,253 ms,
S1 r2 6,783 ms. From RATETRACE and the RESULT counters of those runs, and the pcaps of two earlier runs with the same
tail (start2 smoke S2 r13, aa394c1e, 4.4 s; s1collapse S1 r3, 4.3 s):

1. **The send.** The whole sample went out at 2-2.5 x the 4 Mbit/s link into a 40-packet queue, and about half of it
   was lost there. S2: START had no estimate after the 2 s idle, and every round's reading (3.8-9.3 Mbit/s) was
   distrusted - the newest round trip 88 ms on a 41 ms path (29.12) - so START held its 8 Mbit/s for 1.77 s, 722 of
   ~750 units. S1: START ended at 6.4 Mbit/s, and CRUISE took readings of 10.1-10.7 Mbit/s - units whose repairs were on
   their way counted held - at a 443 ms round trip on a 10 ms path.
2. **The stall.** Once the originals had gone, the writer sent almost nothing for 1.8-2.4 s (S2 twice) while its reader
   asked 10-20 times a second (pcap: no data in either direction's capture, ACKNACKs reaching the writer throughout).
   Nothing sent after a held resend could show it lost, and large_resend_due() releases one otherwise only after RACK's
   window or a repair timeout of 2 x the repair srtt - both timed through the queue of 1. - doubled at each resend with
   no progress: resend_held 701-1,889 a run, released by a later send 121-3,313, by RACK 14-53, by the timeout 0-2.

Not the cause: the reader's NACK cadence, a drain (none in either sample), the send ring (large_tail_abandoned 0).
S2 fmtu's worst (4,395 ms) is already under CycloneDDS's.

**A (pacing_adaptive.h).** A START round distrusted for its own queue (the newest round trip over AP_START_RTT_X x
RTprop) counts as a stall, and with no estimate yet seeds one at most half the rate; AP_START_STALL_ROUNDS such rounds
end START at the estimate. A round distrusted for a jump with repairs about does neither (a link that got faster reads
so: counted as a stall it took `test_adaptive_pacing`'s three-reader rise from 0.6 to 14.9 s). The rate is otherwise
left where it was: taken down to 1.25 x the estimate, algosim's S1 1 MiB first sample took 2,672 ms against 2,390 (one
seed of ten).

Tried and dropped:
- START reading no more than its rate: algosim's S2 1 MiB, one seed of ten, 3,304 -> 7,899 ms.
- CRUISE taking no rise above BtlBw while a fresh round trip (younger than max(2 x RTprop, 100 ms)) shows its own queue.
  On the rig's S1 it could not have acted: no round trip is taken near repairs (ap_note_rtt()), and the 443 ms one
  stood unchanged for 5.7 s, ~470 ms old at the rise. Every form that did act - a queue over the guard's target, over
  RTprop and twice the target, a reading above the rate sent too - also refused a start-up's genuine rise in the model
  (16.5 Mbit/s read at 11 sent on a 30 Mbit/s link, 76 ms on 20), and that run went on to the three-reader rise of 14.9 s;
  the first form also failed the loopback and 2 ms-poll cells (a reader's answer spacing is no queue).

Tests: test_train replays the S2 start (five rounds at 88 ms on 41: an estimate at most half the rate, START ended within
three rounds at no more than 4 Mbit/s) and the S1 start (a reading in START's queue: not taken, the rate held, a stall
counted). `test_adaptive_pacing` passes unchanged; against aa394c1e: S1-like 1 % loss 2,325 -> 2,302 ms (max 2,432 ->
2,328), tc S1 max 2,411 -> 2,463, tc M2 404 -> 393 (max 982 -> 1,335), two readers 4,803 -> 4,786, three readers 7,336 ->
7,408, the rise after the step 1,022 -> 2,398 ms (two readers) and 606 ms (three, unchanged). algosim (10 seeds, every
cell at 128 KiB and 1 MiB): p50, p99 and max identical to aa394c1e in every cell, no undelivered sample - the model gives
START no round trip, so neither part acts there.

### 30. The receiver-side measurement, prototype (research; branch `ab/wire-ext`)

This is a prototype of WIRE_EXT_DESIGN_2026-12-04.md Revision 1, after stage 0 (WIRE_STAGE0_2026-12-05.md). It is opt-in through `rate_control = tt_RATE_CONTROL_ADAPTIVE_MEASURE` (bench tools: `TT_RATE_CONTROL=adaptive-measure`). Every other setting, plain ADAPTIVE included, puts the same bytes on the wire as before. `tt_VERSION` stays 14.

**Negotiation.**
- A writer on such a link sets `tt_HEARTBEAT_FLAG_MEASURE` (bit 3) on its HEARTBEATs.
- A reader that sees it appends `struct tt_AckNackMeasure` (20 bytes) after the bitmap of its ACKNACKs to that writer. The block carries:
  - the least receiver queue of the interval;
  - the newest send stamp, and how long the reader held it;
  - the datagrams, bytes and arrival span received.
- A writer stamps the originals to a destination only once every reliable reader there has sent a block:
  - FRAG_FIRST_LT (16) and FRAG_CONT_LT (17): the large-fragment headers plus `tx_us`, the low 32 bits of its µs clock at hand-off to the socket;
  - single form only, which leaves exactly those 4 bytes, so a stamped datagram is as long as an unstamped classic one and carries the same payload;
  - repairs (classic form, already at 1,472 bytes) are not stamped. 18, a stamped run, is reserved.
- After 3 ACKNACKs in a row without a block, the reader is dropped back to the unstamped types.

**Compatibility.** `tests/compat_train.sh` passes against v2.1.0, a0dd559a, 519fd93f, 7fb539cc and this tree:
- every older reader answers a MEASURE HEARTBEAT exactly as without the bit;
- every writer that does not measure treats an ACKNACK with a block exactly as without it;
- this tree's reader answers with exactly the block added.

**Reader side.** Per writer, in its train slot:
- the one-way delay of stamped datagrams, unwrapped, less its least over 10 s (8 buckets of 1.25 s), is the queue;
- the interval's least queue goes in the block;
- every data datagram counts toward units, bytes and span;
- the block holds the newest stamp and its hold time.

**Writer side** (`ap_note_measure()`; only while a block arrived in the last 1 s, else as before):
- **Queue guard.** Trips on the receiver queue over max(5 ms, RTprop / 4), 2 blocks in a row. It drains and cuts BtlBw to the receiver-timed rate. The writer-side round trips no longer feed the guard.
- **BtlBw.** The round's sample is the receiver-timed rate when the round's blocks hold at least 16 datagrams over at least 20 ms.
- **Rule A.** The drop guard's loss cut goes no lower than the newest receiver-timed reading taken while the writer sent at least 95% of it. It applies only while the receiver shows no queue.
- **Rule B.** 4 rounds in a row that delivered at least 90% of the rate, with no receiver queue, start a probe at once.
- **RTprop.** The echo (now − stamp − hold) goes to its minimum filter.

A receiver-timed reading accumulates blocks until it holds 16 datagrams over 20 ms: one ACKNACK interval of a 1–4 Mbit/s link holds fewer, and a per-block minimum switched the rules off exactly there.

**Tests** (`test_train`):
- negotiation, fallback, and plain ADAPTIVE untouched;
- the reader's block, across the 32-bit wrap;
- the writer reading a real ACKNACK with a block;
- the guard on S2's collapse pattern (450 ms writer-side round trips, receiver queue 0: no trip; a real 60 ms queue: a trip, BtlBw to the receiver-timed 4 Mbit/s);
- BtlBw against S1's over-read;
- rule A, including a reading straddling a 30 → 10 step being replaced before the queue clears;
- rule B on a held-low 1 Mbit/s;
- the fallback after 1 s without blocks.

With rule A, rule B or the guard hand-over switched off, the matching test fails.

**Counters (RESULT):** `measure_blocks`, `measure_stamped`, `measure_trips`, `measure_floor_holds`, `measure_probes`.

#### 30.1 Karn: tried and removed

Karn's rule in this path (0a7003f8: RTprop and the repair timeout from echoes only, ff0e0c53's rule on the fallback guard) was A/B'd on and off (wtc_ab_fp_20261206): p50 alike, tails much worse with it - p99 N4 1 MiB AUTO 2,040 vs 999 ms, N4 128 KiB AUTO 1,223 vs 342, M2 1 MiB fmtu 1,712 vs 583. By the user's rule (removed if it costs performance) it is gone: ADAPTIVE_MEASURE runs without it, and the ADAPTIVE_MEASURE_NOKARN value went with the toggle.

#### 30.2 The receiver-timed rate's fencepost, and the head burst

- **Fencepost** (2eb4a73c): a block's span is first to last arrival, `rx_units - 1` intervals; the writer counts that many units over it, and a block of one unit gives no rate. Counted as `rx_units`, BtlBw read ~7 % high (1.055 x the link on P6).
- **Head burst** (`ap_note_head_burst()`): a sample's head goes out unpaced (the burst budget, up to 64 datagrams: ~26 ms of queue at 30 Mbit/s). The receiver guard tripped on that queue in nearly every sample (P6 fp: drains ~50 ms in, 31 of 38 samples; 7fb539cc 1-3). The queue is real netem backlog, and it does not drain while the rest of the sample is paced at the link's rate: at the reader's NIC (srv pcap, kernel arrival less the writer's tx_us) P6 rhb held ~17 ms from 10 to 50 ms into every sample, ~12 ms at 50-75, gone by ~100 ms. Excluding the head for its own drain time (bits / BtlBw + RTprop, 37 ms; 25a46752) ended the window inside that queue, and the guard drained at 47-83 ms (p50 ~61) into the sample: link utilisation 0.978 against 0.999, +6-20 ms a sample (wtc_ab_hb_20261206). So the head's queue is now allowed over the target for the whole sample (sample bits / BtlBw + RTprop); a queue above head + target is the link's and trips as before (test_measure_head_queue_raises_the_target_for_the_sample). Counter `measure_hb_skips`: blocks the allowance kept under the target.
- **Why the writer-side guard never saw it**: 7fb539cc took 61 round trip samples in a whole P6 run (train units and multi-unit watermark advances excluded), against ~1,800 receiver blocks.
- **The diagnostic A/B** (wtc_ab_diag_20261207, 6 runs an arm, -DAP_MEASURE_GUARD on ebc25900): phase p50 ms, head allowed for the sample / head excluded for its drain (25a46752) / receiver guard off / 7fb539cc - P5a 10 Mbit/s 886 / 904 / 886 / 884, P5b 10 Mbit/s 886 / 901 / 886 / 884, P5b 30 Mbit/s 301 / 307 / 300 / 299, P6 30 Mbit/s 300 / 306 / 300 / 299; P6 link utilisation 1.000 / 0.978 / 1.000 / 0.999; undelivered 0 / 1 / 0 / 0; P5a retransmissions (median a run) 2,154 / 1,437 / 4,612 / 3,906; N4 128 KiB AUTO p99 300 / 710 / 593 / 251. With the guard off the p50s are the same, so the loss was the receiver guard's reaction to the head's queue; the guard on keeps fewer retransmissions and a better N4 tail than off. This is the receiver guard's only behaviour now (the diagnostic switch is gone).

#### 30.3 The writer's send time on HEARTBEATs, echoed (research; WIRE_AB_2026-12-05.md section 10)

**Why.** On the full-cell A/B of 30.2 (wtc_ab_full_20261207) the largest gap left to the DDS stacks is N4 / M2 128 KiB's tail: N4 AUTO p99 / max 480 / 1,080 ms against Fast DDS's 279 / 346, M2 AUTO max 1,013 against 335-362. Traced on N4's worst sample (fix r5, sample 24, 1,080 ms): two units at the sample's tail were lost; the reader named them at 126 ms and five times more by 433 ms, while the writer's HEARTBEATs went every 100 ms; the writer resent one at 438 ms and the other at 1,053 ms. The writer held them (`large_resend_due()`): its order rule needs something sent after the resend to be shown arrived, and at a tail nothing follows; RACK releases a unit's first resend only; the repair timeout doubles for each resend in a row. Of fix's 15 N4 128 KiB samples above Fast DDS's max, about 12 are this.

**The wire** (only where `tt_HEARTBEAT_FLAG_MEASURE` goes, so plain ADAPTIVE and every other setting put the same bytes on the wire as before):
- A HEARTBEAT that carries `tt_HEARTBEAT_FLAG_MEASURE` also sets `tt_HEARTBEAT_FLAG_MEASURE_TX` (bit 4) and carries its send time after `struct tt_HeartbeatHeader`: `tx_us`, as a stamped fragment's, 4 bytes in the same submessage. A reader built before it reads the header only; the submessage's length steps over the 4 bytes.
- A reader that has seen such a HEARTBEAT from a writer sends that writer `struct tt_AckNackMeasureEcho`: the 20-byte block with length 24 and, after it, `echo_last_us`, the send time of the newest of the writer's datagrams to arrive that carried one, stamped fragments and HEARTBEATs alike. `echo_tx_us` stays the newest stamped fragment's, so the round trip, the queue and the receiver-timed rate read what they read before: a HEARTBEAT is no data and no round trip sample. Only a writer that stamps its HEARTBEATs gets the 24-byte block, and it reads both lengths.

**Counter (RESULT):** `measure_hb_stamped`.

**Tests** (`test_train`): the measuring HEARTBEATs carry the time and plain ADAPTIVE's none; the reader's block length per writer, `echo_last_us` following HEARTBEATs and fragments while `echo_tx_us` follows fragments only; the writer reading the 24-byte block, and not a block that claims 24 bytes without them. Each fails on its mutant (the time not appended; not read; replacing `echo_tx_us`; the 24-byte block not read).

#### 30.4 A resend shown lost by the echo (research)

`large_resend_due()` gets one more release, before RACK and the timeout: on a link that measures, a unit asked for again is resent at once when the reader's block echoes a send that went more than the reorder window after the unit's last resend. The send is the newest of `echo_tx_us` and, in the 24-byte block, `echo_last_us` (30.3). The window is max(1 ms, RTprop / 4), RFC 8985's reo_wnd on the link's RTprop.

- **Why it is sound.** On a path that keeps order, a datagram sent after the resend arriving first means the resend was lost. This is RACK's order rule with the writer's own clock and the reader's echo as the proof. The reader-side order proof of the four-part repair stack (34112114, part 3) inferred "sent after" from arrival times, and queueing broke it (REPAIR_AB_2026-12-05.md); here the writer compares its own send times. A reordering path within the window is still held as before.
- **What it changes.** A tail unit whose resend was lost goes again at the first request after the next HEARTBEAT arrived (~100 ms apart on an idle writer), not at a repair timeout doubled for each resend in a row (300-900 ms on N4 128 KiB). It releases any resend, not only a unit's first as RACK does: every copy it lets go is one the reader has shown missing after something later arrived.
- **What it costs.** Nothing on the wire beyond 30.3. A copy goes only for a unit the reader names again, so a resend that was merely late cannot be doubled on an order-keeping path.

**Counter (RESULT):** `measure_echo_releases`.

**Test:** `test_an_echo_sent_after_a_resend_shows_it_lost` covers:
- held without an echo, with an echo from before the resend, and with one inside the window;
- released by a HEARTBEAT's echo 20 ms after the resend, and by a stamped fragment's in the 20-byte block;
- a second resend needing an echo after it;
- end to end through `process_acknack()`, the repair sent.

The test fails when the rule is removed, when the window is dropped, when `echo_last_us` is ignored, or when the call in `process_acknack()` is removed.

#### 30.6 Tail repairs (research; WIRE_AB_2026-12-05.md section 14)

**Why.** The N4 / M2 128 KiB tails of 300-1,100 ms (wtc_taildiag_20261209: per-unit LROTRACE and whole-frame pcaps, 48 runs) are repairs of a sample's last unit lost, one to four in a row, each costing 100-400 ms:
- the reader names the unit again a few ms after the resend, and the writer holds it: in all 1,524 held decisions the echo was older than the resend plus the reorder window, since the writer's HEARTBEATs at a tail are sparse;
- the reader then leaves the unit out of its HEARTBEAT answers as a repair on its way (`answer_ack_request()`), base = the unit, nothing named;
- it names it again only on its retry timer, which doubles per retry (`retry_interval_for()`, `karn_stall`): named at 361, 464, 670 and 1,082 ms in r7 fmtu sample 36.

**F1, the base rule** (`large_base_lost()`). The unit at an ACKNACK's base is missing at the reader for certain. When it has a resend outstanding and the echo shows a send a reorder window after that resend, the resend was lost: the base counts as named and the echo rule resends it. Only the base: a unit left out above it may have arrived. Counter `measure_base_releases`.

**F2, a HEARTBEAT after a resend** (`large_probe_heartbeat()`). A resend on an ADAPTIVE_MEASURE link arms one stamped, non-FINAL HEARTBEAT (the end-of-sample one, `large_send_end_heartbeat()`) a reorder window later; at most one a reorder window (armed while none is). On a path that keeps order it reaches the reader after the repair, and the reader's answer echoes it, so F1 or the echo rule sees a lost resend about a round trip after it, not on the reader's backed-off timer. Counter `measure_probe_heartbeats`. Test: `test_a_resend_is_followed_by_a_stamped_heartbeat` (one stamped HEARTBEAT a window after two resends; none before it; none on an ADAPTIVE link that does not measure). Mutants: not armed; no wait; not limited.

**Model** (`test_the_n4_r7_tail_chain_model`): r7 fmtu sample 36's chain. The writer is the real one (`process_acknack()`, its timers). The reader is modelled as the traces show it:
- it names the unit on a retry timer of 100 ms, doubling to 400;
- it answers a stamped HEARTBEAT 15 ms after it, base only within 300 ms of naming the unit;
- the path is 20 ms each way.

Results (unit through after the first request):

| resends lost | F1 + F2 | F1 alone | F2 alone | neither |
|---|---|---|---|---|
| 1 | 97 ms | 106 ms | 140 ms | 140 ms |
| 4 | 402 ms | 402 ms | 1,102 ms | 1,102 ms (the rig: 1,099 ms) |

In the model F1 carries it: the ack chase's stamped HEARTBEATs (at most 100 ms apart) already give a fresh echo. F2 shortens one lost resend by ~9 ms. On the rig the echoes were older than the resends in every held decision, so the A/B decides F2's share.

**G1, an unreadable first train ends its wait** (`train_wait_unreadable()`; ADAPTIVE links). The link's first train makes the rest of its sample wait up to 200 ms (`TRAIN_WAIT_NS`) for the reader's span. The reader answers no span when two of the train's datagrams are missing, or its first or its last (`train_rx_close()`), and before G1 the wait then ran out in full. M2 fmtu, both builds: 200 ms after the first 16 units in every run that lost one of them, sample 0 at about 300 ms (WIRE_AB_2026-12-05.md sections 20-21). An ACKNACK of the reader that names two of the train's datagrams, or the first or the last, now ends the wait; the sample goes on at the estimator's rate, as it did when the wait ran out. The 200 ms stay the bound. Writer only, no wire change. Counter `train_wait_aborts`. Test: `test_an_unreadable_first_train_ends_its_wait`. Mutants: the rule gone; one named enough; the edges not told apart.

**G2, a named unit is held for one request at most** (`large_resend_due()`; ADAPTIVE links). The reader names a unit again only once its repair is overdue (`repair_in_flight_ns()`). Before G2 the writer held such a request until the echo, RACK or the repair timeout showed the resend lost. With the writer's sends lost in a run, the HEARTBEATs that would refresh the echo were lost with the resend. M2 fmtu r19 sample 9 was named six times over 550 ms and took 613 ms; r25 sample 14 took 517 ms (WIRE_AB_2026-12-05.md section 21). Now the second request since a resend sends it again, and so does any request RTprop plus the ack chase's cap (100 ms) after the resend. A resend starts the count afresh. Writer only, no wire change. Counter `measure_named_releases`. Test: `test_a_named_unit_is_held_for_one_request_at_most`. Mutants: the rule gone; the count not kept; not reset by a resend; no time bound; on any link.

**G1b, an unanswered first train ends its wait** (`train_waiting()`; ADAPTIVE links). When a loss run takes the train's last datagrams and the TRAIN HEARTBEAT with them, the reader does not know the units it is missing. It names nothing, and G1 has nothing to act on. g12 M2 fmtu r2 and r20 waited the full 200 ms (WIRE_AB_2026-12-05.md section 25). With RTprop known (the pacer's: a round-trip sample, or the idle round trip the link's first ACKNACK copies to it; before that ACKNACK, the discovery round trip to the reader), the wait now ends when no ACKNACK about the train has come within 2 x RTprop plus the reader's answer time (10 ms, `TRAIN_ANSWER_DELAY_NS`). An ACKNACK about the train is one whose base is past the train's first datagram, or that names one of it. A span that comes later is still applied. The 200 ms stay the bound; with RTprop not known the wait is as before. Writer only, no wire change. Counter `train_wait_timeouts`. Test: `test_an_unanswered_first_train_ends_its_wait`. Mutants: the rule gone; an ACKNACK does not stop it; the seed taken as known; one round trip; the discovery round trip not used. Its first version (4c31f9a5) read only the pacer's, which holds none when the link's first train goes: train_wait_timeouts 0 in 96 runs and the fmtu sample-0 pause still there (wtc_ab_g12b_20261211, WIRE_AB_2026-12-05.md section 26).

**G1b', the deadline holds until a span** (`train_waiting()`, `train_wait_unreadable()`; ADAPTIVE links). G1b disarmed its deadline at the first ACKNACK about the train. A reader that did not get the train whole and in order answers it with no span (`train_rx_close()`), and G1 acts only on two named units or the first or last. So a train answered in time with no span still waited the full 200 ms: g12b N4 fmtu r9, r22, r46 (wtc_ab_g12b2n4_20261212, WIRE_AB_2026-12-05.md section 29). Now only the span (train_est_bps set) ends the wait before the deadline; an ACKNACK about the train with no span leaves it armed. The 200 ms bound and the RTprop-not-known path are unchanged. Writer only, no wire change. Test: `test_an_unanswered_first_train_ends_its_wait` (a span-0 answer at 25 ms: on at 30 ms; one with a span: on at once, no timeout). Mutant: an ACKNACK with span 0 disarms it.

**K1+K2+K3, the steady-stream tail** (research, ab/wire-fp-echo-g12e; ADAPTIVE links only; each K has its own compile-time switch `TT_G12E_K1`/`_K2`/`_K3`, default 1, and a runtime bit in `tt_LargeState.g12e_off` the unit tests use). With the last sample excluded, g12c lost to Fast DDS on the tail in M2 and N4 (WIRE_AB_2026-12-05.md section 43). Its tails were: S, the first samples at the 8 Mbit/s start rate; H, lost resends in a row (netem's gemodel keeps a sparse retry in the bad state: 2nd resend lost 48 %, 3rd 53 %); D, a unit named late by the reader (WIRE_AB_2026-12-05.md section 43). Fast DDS asks every ~5 ms from +29 ms and floods (2.5-3.8x the bytes). K1 (`pace_charge()`): a context's first `TT_G12E_K1_UNITS` (96) full frames on an ADAPTIVE link go unpaced, under M2's 100-packet netem queue; counted into the estimator as sent (`k1_free_bytes`, `k1_free_datagrams`). K2: the reader of large samples retries every 10 ms with no back-off and names again what it named 10 ms ago (`acknack_retry_delay()`, `repair_in_flight_ns()`, the first retry in `maybe_arm_acknack_retry()`; `k2_reasks`); the writer answers a request for a unit it resent unless it resent it within `TT_G12E_K2_GAP` (about 8 ms), whatever G2, RACK or the timeout would hold (`g12e_resend_due()`; `k2_resends`). K3: a resend whose unit was first resent RTprop or more ago goes as 4 copies (`large_k3_stalled()`, `large_resend()`; `k3_data_copies`), and a reader retry whose watermark was first asked for longer ago than the repair transit (srtt + max(G, 4 rttvar)) goes as 3 ACKNACKs (`g12e_nack_copies()`; `k3_nack_copies`). Modelled (section 43): M2 p99 111, p99.9 151 ms; N4 111, 156 ms. No wire change; tt_VERSION 14; ETHERNET tickle.o unchanged (ad7f22d6).

Tests (K): `test_g12e_the_first_sends_go_unpaced`, `test_g12e_the_writer_answers_without_a_hold`, `test_g12e_a_stalled_resend_goes_as_copies`, `test_g12e_the_reader_asks_again_every_10_ms`; the tests written before run with every K off (`create_adaptive_with()`; `test_rate_control`'s paced-start test with K1 off). Mutants: K1 gone, no limit, the limit not ending it; the K2 writer gone, no gap, on any link; the reader's K2 gone, its back-off kept; K3 copies gone, whatever the age, the age from the last resend; ACKNACK copies before the transit time, for any proxy.

**A+B (+C4), the M2/N4 steady-state tail after K** (research, ab/wire-fp-echo-g12f on g12e; ADAPTIVE only; compile-time `TT_G12F_A`/`_B`/`_C4`, default 1; runtime bits `G12F_A_OFF`, `G12F_B_OFF` in `tt_LargeState.g12e_off`; C4 is off unless `tt_LargeState.g12f_on` has `G12F_C4_ON`, set by `TT_G12F_C4_DEFAULT=1` or the bench's `TT_G12F_C4=1`). With g12e, the M2 steady-state samples over Fast DDS's max were 18: 6 held by `acknack_retry()`'s busy-writer gate (K2's 10 ms skipped while the writer still sent: a reader whose first resend was lost asked again 40-112 ms later), 1 a new gap named late behind an open one, 6 startup residue, 3 lost-resend chains, 2 other; N4's two worst were a tail lost with its end-of-sample HEARTBEAT and found by the doubling chase 250-630 ms late (WIRE_AB_2026-12-05.md section 48). A (`g12f_reask_while_sending()`): a K2 reader is not held by the gate (`g12f_a_ungated`). B (`g12f_chase_wait()`, `large_ack_chase()`): the end-of-sample HEARTBEAT goes again every `TT_G12F_CHASE_NS` (10 ms) for `TT_G12F_B_FIXED_CHASES` (50) chases, then doubles as before (`g12f_b_chases`). C4 (`g12f_c4_tail()`, from `large_end_heartbeat()`): right after a sample's last original its last `TT_G12F_C4_UNITS` (4) units go through `large_resend()` once more to each ADAPTIVE reader, paced and each counted as its first resend (`g12f_c4_resends`). Modelled (section 48): A+B N4 p99/p99.9/max 109/139/149 ms, M2 p99 109, p99.9 147; A+B+C4 M2 p99.9 124 -> 119 at about +4 % bytes. No wire change; tt_VERSION 14; ETHERNET tickle.o unchanged (ad7f22d6).

Tests (g12f): `test_g12f_the_tail_is_chased_every_10_ms`, `test_g12f_c4_resends_the_tail_once`, `test_g12f_a_k2_reader_asks_while_the_writer_sends`; the tests written before run with A and B off (`create_adaptive_with()`). Mutants: B gone, no limit, the doubling from the first chase; C4 always on, the first units instead of the last, twice a sample; A gone, for any proxy, its switch ignored. Not covered by a unit test: `acknack_retry()` calling `g12f_reask_while_sending()` (the A/B's `g12f_a_ungated` counter shows it).

**A1+A2, the startup train's one-RTT wait** (research, ab/wire-fp-echo-g12g on g12f; ADAPTIVE only; no wire change; compile-time `TT_G12G_A1`/`_A2`, default 1; runtime bits `G12G_A1_OFF`, `G12G_A2_OFF` in `tt_LargeState.g12e_off`; the rig's g12g build also sets `-DTT_G12F_C4_DEFAULT=1`, the source default stays 0). On M2 the run's p99 is one sample a run: the link's first train goes in 3 ms, the rest of the sample waits about one round trip (46 ms) for the train's answer, then goes in 28 ms (WIRE_AB_2026-12-05.md section 51.1). With K1 that rest goes unpaced anyway, so the wait bought nothing. A1 (`g12g_a1_go_on()`, from `large_paced_count()`): while K1's free start covers the rest of the sample to the destination, the first-train wait ends at once; the answer still sets the rate when it comes. Past K1 (or with K1 off) the wait stands. The AUTO arm waited on sample 1, not 0: the hybrid transport sends a reader's first sample "alone" (one unit a call, its loss p measured on them) and `train_begin()` gave such a sample no train, so the link's first train came with sample 1 (section 52.2). A2 (`g12g_a2_alone_train()`): the alone sample carries the link's first train. Its k units go in one batch at one send time, as any train's, so the reader reads the link and not the spacing of the send calls; the rest go one a call, the same frames as before. Counters: `g12g_a1_unheld`, `g12g_a2_trains`.

Tests (g12g): `test_g12g_a1_the_first_train_is_not_waited_for_while_k1_covers_the_rest` (128 KiB: no wait, unpaced at once, the answer still applied; A1 off, and a 256 KiB sample past K1: the wait stands); `test_g12g_a2_the_alone_sample_carries_the_first_train` (ETHERNET, AUTO: one train; its 16 units one batch, one send time; every later unit one a call; the fragments identical in type, size and order to A2 off; still the alone sample; a 1 Gbit/s answer reads 1 Gbit/s within 2 %). The tests written before run with A1 and A2 off (`create_adaptive_on()`). Mutants (8, all killed): A1 never, the K1 budget not checked, its off bit ignored; A2 never, the train one a call, the whole alone sample batched, its off bit ignored, its counter.

**A, no start rate after an unanswered first train** (research, ab/wire-fp-echo-g12h on g12g with bec2b8bb; ADAPTIVE only; no wire change; compile-time `TT_G12H_A`, default 1; runtime bit `G12H_A_OFF` in `tt_LargeState.g12e_off`; C4 still only by the rig build's `-DTT_G12F_C4_DEFAULT=1`). In 3 of g12g's 48 M2 runs the link's first train got no usable answer (a unit of it lost: the reader cannot time it and answers with no span), so the train estimate stayed 0 and sample 1 went at the 8 Mbit/s start rate on the 30 Mbit/s link (114-255 ms; WIRE_AB_2026-12-05.md section 54). The receiver had timed the first sample, which K1 sent unpaced, at 30.6-31.1 Mbit/s (ADAPTIVE_MEASURE's blocks, `ap_note_measure()`'s `m_last_rx_bps`); the estimator dropped that reading because an application-limited round sets no BtlBw from nothing. A (`g12h_a_sample_begins()` from `train_begin()`, `g12h_a_seed()` from there and from `rate_acknack()`): once a sample after the link's first train has begun with no train estimate, the receiver's newest timed rate, if above the rate the writer was sending at (then the link set it, not the pacer), is applied as a train's estimate (`ap_train_apply()`), once; it is not entered in the train history, so the next train answered is read as the link's first. Waiting for the next train instead costs a round trip and fails the same way when that train loses a unit too (g12g fmtu r4 lost sample 1's fragment 0; section 55). Plain ADAPTIVE has no receiver-timed rate and is unchanged. Counter: `g12h_a_seeds`.

Tests (g12h): `test_g12h_a_a_first_train_with_no_usable_answer_leaves_no_start_rate` (two 128 KiB samples, K1 and A1; sample 0's train answered with no span and the receiver's rate 30 Mbit/s: sample 1 sent in 34 ms against 115 ms with A off, the estimate 30 Mbit/s; the reading 10 ms into sample 1: applied then; the first train answered, or a reading at or below the rate sent at: no seed; a reading before the first train: none until after it; a later train at 60 Mbit/s: the estimate 60, no rise limit). Mutants (8, all killed): never, at or below the rate sent at, over a train estimate, not on an ACKNACK, not at a sample's start, into the train history, its off bit ignored, before the first train.

**g12i F1, an end-of-send HEARTBEAT's answer names repairs in flight** (research, ab/wire-fp-echo-g12i on g12h; ADAPTIVE only; no wire change; compile-time `TT_G12I_F1`, default 1; runtime bit `G12I_F1_OFF` in `tt_LargeState.g12e_off`, which is 16 bits wide from here; C4 still only by the rig build's `-DTT_G12F_C4_DEFAULT=1`). g12h's two M2 samples over Fast DDS's 122 ms (AUTO r6 sample 10, 127 ms; fmtu r22 sample 2, 125 ms) each lost two units to the shaper early in the sample, and in both the reader's requests for them were lost on the reverse path for 50-60 ms: netem's Gilbert-Elliott chain steps per packet, and the reader's ACKNACKs, one every few milliseconds, stay in a bad run for tens of milliseconds. The repair then came one round trip (40.7 ms) after the first request that got through. In the AUTO sample four HEARTBEAT answers did get through in that time, all empty: the answer leaves out what a request named within the repair transit time (`repairs_in_flight()`, the K2 window, 10 ms), and the K2 request it trusted was the one lost. F1 (`g12i_f1_skips()` from `answer_ack_request()`): a K2 reader answering a HEARTBEAT that announced nothing past its highest unit received (the writer's send over, gaps aside) names every unit still missing, those in flight too. Expected on that sample about 98 ms; the fmtu sample, where no reader datagram got through for 54 ms, is not reached by any reader-side rule. Cost: the writer resends each unit an answer names (K2), so a lost unit draws up to one more copy per HEARTBEAT chase while it stays missing. A tail lost with its HEARTBEAT announced past it keeps the plain answer. Counter: `g12i_f1_answers` (answers F1 changed).

Tests (g12i): `test_g12i_f1_an_end_of_send_answer_names_repairs_in_flight` (100..102 missing and asked for a moment ago, 103..104 received: a HEARTBEAT announcing 104 draws an answer naming 100..102, counted; announcing 110, F1 off, not ADAPTIVE, K2 off: left out, uncounted; nothing asked: named, uncounted). Mutants (7, all killed): never, while the writer still sends, end of send off by one, its off bit ignored, not limited to a K2 reader, uncounted, not called.

**g12j P, the end-of-sample HEARTBEAT probed at +2/+4/+8/+16/+32 ms** (research, ab/wire-fp-echo-g12j on g12i, F1 kept; ADAPTIVE only; no wire change; compile-time `TT_G12J_P`, default 1; runtime bit `G12J_P_OFF` in `tt_LargeState.g12e_off`; C4 still only by the rig build's `-DTT_G12F_C4_DEFAULT=1`). After a sample's last original the only datagrams on the link are C4's four copies, the end HEARTBEAT and the 10 ms chase (g12f B). netem's Gilbert-Elliott chain steps per packet, so one bad run of 6-10 packets took the tail, its copies and those HEARTBEATs together, and the reader learned of the tail 4-88 ms late: 10 of 4,318 M2 samples and 16 of 8,640 N4 samples across the g12h and g12i A/Bs, 4 of the 12 M2 samples over Fast DDS's 122 ms (WIRE_AB_2026-12-05.md section 61). P (`g12j_tail_probe()`, armed by `large_end_heartbeat()`): the same end HEARTBEAT goes again at +2, +4, +8, +16 and +32 ms from it while the sample is unacknowledged; an acknowledged sample, or the next sample's end HEARTBEAT, ends them. Five datagrams close behind put the first that survives the run earlier; their spread over 32 ms is for links whose bursts are timed rather than counted. Replay of the section-61 events: the 4 M2 samples to 117-119 ms, N4's events over 122 ms from 13 to 10. Cost: five HEARTBEATs a sample (about 0.35 KB, 0.3 % of 128 KiB) and their answers; a unit still missing at the end may draw more K2 resends from those answers. Counter: `g12j_tail_probes`.

Tests (g12j): `test_g12j_the_end_heartbeat_is_probed_at_2_4_8_16_32_ms` (test_train.c: on an ADAPTIVE context a HEARTBEAT the same as the end HEARTBEAT at exactly +2, +4, +8, +16 and +32 ms, none at +64, counter 5; controls: `G12J_P_OFF`, rate control off, and acknowledged at +3 ms, which leaves the +2 probe only). Mutants (7, all killed): P not armed; no acknowledgement check; probes evenly 2 ms apart; a sixth probe; on without ADAPTIVE; the off bit ignored; uncounted.

**g12k S1, a reader keeps the units ahead of a writer's first** (research, ab/wire-fp-echo-g12k on g12j; ADAPTIVE contexts only; no wire change; compile-time `TT_G12K_S1`, default 1; runtime bit `G12K_S1_OFF` (1024) in `tt_LargeState.g12e_off`; C4 still only by the rig build's `-DTT_G12F_C4_DEFAULT=1`). A continuation names no endpoint, so `deliver_large_fragment()` hands it only to a Subscriber already tracking its writer, and a node with RELIABLE Subscribers only dropped it otherwise. On a writer's first sample with fragment 0 lost (and the match Heartbeat ahead of it), every unit before the reader's first HEARTBEAT of that writer was dropped, asked for and resent: M2 g12h r23 AUTO sample 0 (136 ms) and g12i r23 fmtu sample 0 (124 ms) had units 1-3 lost and 4-16 resent twice, with the repairs the sample still needed queued behind them (WIRE_AB_2026-12-05.md section 62). S1 (`g12k_s1_park()`): such a unit goes into a free large assembly - never one in use; none free, it is dropped as before (`g12k_s1_busy`) - marked parked (`tt_LargeAssembly.g12k_parked`, sub NULL, invisible to the best-effort path, evictable by any claim) for `TT_G12K_S1_HOLD_NS` (500 ms, let go at the next arrival past it: `g12k_s1_expired`). The RELIABLE Subscriber that starts tracking the writer takes the parked samples over (`g12k_s1_take()`) - at a HEARTBEAT's first contact (`inform_subscriber_of_heartbeat()`) or at fragment 0's (`large_accept_reliable()`) - and records their units at or past its watermark (`g12k_s1_record()`), so its first ACKNACK names only what is missing; a sample behind the first-contact baseline is freed. Counters: `g12k_s1_held` (units parked), `g12k_s1_adopted` (samples taken over), `g12k_s1_expired`, `g12k_s1_busy`. One RELIABLE Subscriber of the writer takes them; a second in the same context asks for them as before.

**g12k LOG** (`TT_G12K_LOG`, default 1; diagnostic only). A unit a reader asks for that has never been resent to it and does not go at once is counted by why - not sent yet (`g12k_unsent_not_sent`), waiting for pacing room (`g12k_unsent_paced`), not queued for pacing room and left to the reader's next request (`g12k_unsent_dropped`) - and logged at INFO, the first 200 a context. For M2 g12i r11 fmtu sample 0 (unit 79 named at once, its next resend seen 57 ms later): its four K3 copies at +106 ms say a resend had gone before them, lost on the forward path where the writer tap cannot see it; the counters tell the next such case apart from a unit that never went.

Tests (g12k): `test_g12k_s1_parks_units_of_an_untracked_writer_only` (test_large_sample.c: three continuations of an untracked writer parked; controls S1 off, not ADAPTIVE, a tracked writer - a sample after its first - and every entry busy; the timeout: still parked 1 ns short of it, let go past it), `test_g12k_s1_fragment_0_takes_over_the_units_parked_ahead` (watermark past units 0-3, control 0 only), `test_g12k_s1_a_first_sample_keeps_the_units_ahead_of_its_lost_first` (the sim: a first sample of 46 units with its match Heartbeat's datagram and fragment 0 lost - S1 resends 1 unit, off and not ADAPTIVE 46), `test_g12k_log_counts_a_first_request_not_resent` (test_train.c). Mutants (15): 14 killed; the survivor (LOG counting a request that is not a first) is equivalent - a unit not yet sent has never been resent.

**g12m T and F, the drop guard after a sample's tail** (research, ab/wire-fp-echo-g12m on g12k; ADAPTIVE links only; no wire change; in the estimator, `pacing_adaptive.h`; compile-time `TT_G12M_T` and `TT_G12M_F`, default 1 each in this branch, so a rig arm with one alone is a build with the other at 0; runtime bits `G12M_T_OFF` (8192) and `G12M_F_OFF` (16384) in `tt_LargeState.g12e_off`, which is 16 bits; 2048 and 4096 stay for section 66's g12l; `g12m_sync()` sets `ap_pacer.g12m_t` / `.g12m_f` before every ACKNACK and receiver block the estimator reads). On M2 the rate is right in 96-97 % of samples; the slow ones are pace: 79 % of g12k's M2 time over 118 ms. The last round of any sample with a loss is mostly repairs, so the drop guard's repair share tripped once a sample and halved BtlBw, and a sample whose train went unanswered kept the cut (g12k r21 adm: 31 -> 25 -> 20 -> 10 Mbit/s over three samples). N4 is under-paced throughout: median span pace 0.60 x the link (WIRE_AB_2026-12-05.md section 68).
T (`ap_g12m_share_counts()`): a round that sent fewer than `AP_LOSS_MIN_UNITS` (20) originals is no loss signal to the repair share. A full round mostly on repairs still trips it; START's cut, the low-delivery test and the queue guards are unchanged. Counter `g12m_tail_skips`.
F (`ap_g12m_floor_bps()`): while a train is fresh and confirmed (`train_delivered_bps`, `round_end_ns` before `train_fresh_until_ns`) and nothing shows a queue (no `m_queue` - whose target already holds the sample's head allowance - no drain, no `queue_over`), the drop guard's cut and `ap_clamp_rate()` stop at `AP_G12M_F_PCT` (75 %) of min(train, delivered), not AP_TRAIN_FLOOR_PCT's 25 %; never above the estimate cut from. A link that got slower builds a queue, which lifts the floor, and its next train lowers the estimate at once. Counter `g12m_floor_holds` (guard cuts held; the clamp is const and does not count). Both counters and both switches are logged per ADAPTIVE link at node destroy (`Node N link L g12m: ...`), which the rig reads (its harness lays its own large_sample_bench.c over the tree); the bench in this tree prints them too.
Section 68's replay: F at 0.75 takes g12k's M2 adm max from 205.1 to 113.5 ms and N4 adm p99 from 195.7 to 136.2 ms; T, 132.4 and 141.1 ms. Estimates; the rig A/B decides.

Tests (g12m, test_train.c): `test_g12m_t_a_samples_tail_of_repairs_is_no_loss_signal` (a CRUISE pacer at 30 Mbit/s, a round of 40 kB with 30 kB repairs: 5 originals trip with T off - 15 Mbit/s, one trip - and not with T on; 19 is still the tail, 20 trips; the low-delivery test still trips with T on), `test_g12m_f_the_guards_keep_three_quarters_of_a_fresh_train` (train 30, confirmed at 28: off 15 Mbit/s and a clamp floor of 7; on 21 for both, one hold; a cut above the floor and an estimate under it unchanged; no floor with a receiver queue, a drain, a writer-side queue, a stale train or an unconfirmed one), `test_g12m_switches_follow_the_off_bits` (each bit switches its own off at an ACKNACK, nothing switched before one; the bits fit 16 bits and touch no other). Mutants (21): 20 killed; the survivor (F without the confirmed-train test) is equivalent - with no round after the train, min(train, delivered) is 0 and so is the floor.

Test (F1): `test_a_lost_resend_at_the_acknack_base_goes_again` (resent at an echo 40 ms after the resend, the reorder window being 22 ms; held at one inside the window, and when the base is below the unit). Mutants: the rule gone; the window not kept.

#### 30.5 The climb after a cut (research; WIRE_AB_2026-12-05.md section 11)

**Why.** N2 1 MiB's two long samples, #33 (1,852-1,878 ms in all six PDIAG runs) and #42 (1,233-1,281 ms), each run about 1.1 s past the time the played schedule needs to carry 1 MiB. Traced on fix r2 #33 (pcaps and RATETRACE):
1. The sample went 264 ms into a 5.2 Mbit/s blockage at the rate before it (204 Mbit/s): all 723 units within 170 ms.
2. netem queued 500 and dropped the rest. It drained the 500 at 5.2 Mbit/s for 1.2 s. netem fixes a datagram's departure when it is queued, so the link's return to 200 Mbit/s at 719 ms did not speed them up: the rig's own, alike for every stack.
3. The ~210 units the queue dropped were repaired at 3.9 Mbit/s, 32 per 100 ms, for 600 ms more, on a link back at 200.

The rate stayed where the cut left it because nothing could raise it:
- the repairs were one 598 ms round, so no probe came due;
- the repairs are unstamped, so the receiver's queue reading stayed the one from the originals' wait.

The climb below takes on step 3 only, ~0.6 s of the 1.1 s.

**What.** `ap_measure_up()` acts at each receiver-timed reading (`ap_note_measure()`), and only on a link that measures (`tt_RATE_CONTROL_ADAPTIVE_MEASURE`). A guard that cuts BtlBw records where it cut from (`ap_note_cut()`: the drop guard, the writer's queue guard, the receiver queue trip). While all of these hold, the rate steps up:
- the writer is pacing-limited: it sent at least 80 % of what the rate allowed since the last reading;
- no receiver queue is known: none in the newest stamped block within 2 RTprop and a reading's span;
- the receiver timed at least 90 % of the rate.

The steps:
- by 1.25 x after two such readings;
- by 2 x on the first reading that shows the last step carried;
- never past where the cut began.

Only after a deep cut: BtlBw went under a quarter of where the cut began (`AP_UP_DEEP_CUT_DIV`), and the climb stays allowed while it raises the rate past that quarter. N2's blockage (204 -> 5.2 Mbit/s) is deep. A step of the link's own, P6's or P5's 30 -> 10, is not, and gets no climb (see "The first A/B" below).

A reading within RTprop and a reading's span of a step judges nothing, because it also times what went before the step. The first reading after that which falls under the step ends the climb and forgets the cut: the link is there. A receiver-queue trip ends it too. Until its readings come, a step holds against the rate the round would set (`ap_cruise_round()`).

**Why ProbeBW's steps and not START again.** START doubles every round until three rounds in a row do not grow. On N4's 200-datagram queue and M2's drops after a real rate fall, that is three rounds at up to twice the link: a full queue and the losses it brings. A round in a repair phase can also last 600 ms, so START would also be slow. The climb is judged per reading (every ACKNACK interval with 16 units and 20 ms of arrivals), not per round, so a real drop costs at most one step's queue. In the unit test of a 4 Mbit/s link cut from 200, that is one step of 1.25 x, then it stops.

**Default and other settings.** Everything is under `tt_LARGE_SAMPLES`, and the climb acts only on a measuring link. Plain ADAPTIVE and every other setting run as before; the ETHERNET object is byte for byte the same.

**The first A/B** (`wtc_ab_probe_20261208`, the climb after any cut, against echo; WIRE_AB_2026-12-05.md section 13): N2 1 MiB p99 / max fell ~100 ms (1,859 -> 1,751), but the cells with steps of the link's own lost more: P6 2.5 x the receiver-queue trips (82.5 against 32.5 a run) and 19 % more resends, P5a +15 % resends and a p99 / max of 988 / 1,483 against 924 / 1,292, S2 a p99 / max of 2,832 / 3,039 against 2,610 / 2,667. There a step goes over the new link before the receiver's queue shows the drop and ends in a trip, 11-30 climbs a run. Hence the deep-cut condition.

**Counter (RESULT):** `measure_up_steps` (`ap_pacer.m_up_steps`).

**Tests (`test_train`).**
- `test_measure_climbs_back_after_a_cut`: 4 -> 200 Mbit/s in at most 16 blocks of 50 ms on a 41 ms path, never past 200, and the cut is then forgotten.
- `test_measure_climb_stops_on_a_real_drop`: at most one step.
- `test_measure_climb_needs_room_and_a_cut`: no climb when application-limited in bursts, with a known receiver queue, or without a cut. A trip records the cut and ends a climb, also one that cuts nothing.
- `test_measure_climb_needs_a_deep_cut`: no step after a cut from 30 to 10 Mbit/s, on a 10 or a 30 Mbit/s link, nor from exactly 4 x; a cut from 41 to 10 climbs to 41.
- `test_measure_climb_n2_blockage_model`, a model of #33 (17 ms path; 5.2 then 200 Mbit/s; queue 500; repairs unstamped; rounds every 100 ms):
  - 260 repairs are through 148 ms after the link's return, against 385 without the climb;
  - with 3,000 repairs the rate passes 100 Mbit/s 258 ms (15 RTTs) after the return; without the climb it never does;
  - the link queue stays at 4 datagrams or fewer.

Each test fails on one of its mutants:
- the climb gone;
- no cap;
- the pacing-limited test gone;
- the queue test gone;
- no cut needed;
- the trip not ending it;
- the trip not recording the cut;
- the step not held at the round's end;
- no straddle skip;
- the step not judged by the reading;
- the climb after any cut.

**g12q, K2 and K3 wait for the repair round trip** (research, ab/wire-fp-echo-g12q on g12m T `86704ad8`; ADAPTIVE links only; no wire change; `tickle.c`; compile-time `TT_G12Q`, default 1 in this branch; runtime bit `G12Q_OFF` 262144 - `tt_LargeState.g12e_off` is 32 bits wide from this branch; counter `g12q_held` in the node's large log line). On P6's 30 -> 4 Mbit/s step every repair sits behind about 300 ms of netem queue (100 packets at 4 Mbit/s). Meanwhile K2's reader asks every 10 ms, the writer answers any unit resent more than `TT_G12E_K2_GAP` (about 8 ms) ago, and K3 copies a unit asked again one RTprop (11 ms) after its first resend. The rig's captures (WIRE_AB_2026-12-05.md section 91) showed the units the step's burst lost going 2 to 62 times each: 150-430 extra frames on a 721-unit sample, 0.45-1.3 s of the 4 Mbit/s link. The dip sample took 3.1-3.3 s, against about 2.3 s without them; S1 spends 12-17 % of each sample the same way. g12q: K2 answers a request for a unit already resent once max(`TT_G12E_K2_GAP`, srtt) has passed since its last resend (`g12q_k2_wait()`). K3 counts a resend stalled from max(RTprop, srtt) after the first (`large_k3_stalled()`). The srtt is the reader's smoothed repair round trip (`tt_PeerAck.repair_srtt_ns`, kept in the resend order by `large_order_times()`); with no order (a deferred repair), RTprop alone. Requests held, and K3 copy sets withheld, only because of the srtt are counted in `g12q_held`. Where srtt is under the gap or RTprop (an unloaded path), nothing changes.

Tests (g12q, test_train.c):
- `test_g12q_k2_waits_for_the_repair_round_trip`: srtt 100 ms - requests at 20 and 70 ms held and counted, at 110 ms answered, the wait from the last resend; srtt 2 ms - the gap as before, uncounted; switched off - answered at 10 ms.
- `test_g12q_k3_waits_for_the_repair_round_trip`: RTprop 10 ms, srtt 100 ms - not stalled at RTprop + 6 ms, and counted; stalled when switched off, with no order, with srtt under RTprop, and past the srtt; end to end, the request K2 answers at 110 ms goes as `TT_G12E_K3_DATA_COPIES` copies.
- The K2 / K3 tests of ab/wire-fp-echo-g12e run with g12q off.

**g12s, K2 and K3 wait for the repair timeout** (research, ab/wire-fp-echo-g12s-q on g12q `d6bab39d`; ADAPTIVE links only; no wire change; `tickle.c`; compile-time `TT_G12S`, default 1 in this branch; runtime bit `G12S_OFF` 1048576; counter `g12s_held` in the node's large log line). The diag94 runs on P6 (WIRE_AB_2026-12-05.md section 96) measured the dip. Successive copies of a lost unit passed the tap a median 242 ms apart (p90 313), the 4 Mbit/s queue's delay. Meanwhile the reader's repair srtt, which g12q waits, was a median 144 ms, and the repair timeout (RACK's 2 x srtt, `large_order.timeout`) a median 288 ms. About two thirds of the 130 leftover copies were K2's single answers, one third K3's sets. In two of the three dips over 3 s the srtt stayed at 18-34 ms throughout: no repair was timed. g12s: K2 answers a request for a unit already resent, and K3 counts a resend stalled, only once `large_order.g12s_wait` has passed as well (`g12s_wait_of()`, set by `large_order_adaptive()`). That wait is the repair timeout. Where the srtt has not moved for longer than its own value (`tt_PeerAck.g12s_srtt_at`, set where a repair is timed in `large_order_arrived()`), it is the link's newest round trip sample instead (`ap_pacer.recent_rtt`; with none, the timeout). It is never shorter than g12q's wait. Requests and K3 copy sets held only because of it are counted in `g12s_held`; g12q's own holds stay in `g12q_held`.

Tests (g12s, test_train.c):
- `test_g12s_wait_is_the_repair_timeout_or_the_newest_round_trip`:
  - srtt 100 ms moved half an srtt ago: the 200 ms timeout;
  - not moved for longer than the srtt: the newest round trip (300 ms); stale with no sample: the timeout;
  - switched off, or no srtt: none.
- `test_g12s_k2_waits_for_the_repair_timeout` (a request every 10 ms):
  - fresh srtt: answered at 200 ms; the holds at 100-190 ms in `g12s_held`, those at 10-90 ms in `g12q_held`;
  - stale srtt: answered at 300 ms;
  - switched off: g12q's 100 ms.
- `test_g12s_k3_waits_for_the_repair_timeout`: srtt 100 ms, wait 200 ms - not stalled at 150 ms (counted in `g12s_held`, not `g12q_held`), stalled with no g12s wait, and stalled at 210 ms.
- The repair tests before g12s run with g12s off: their srtt is set by hand, never timed, so stale to g12s.

**g12s2, g12s only where the path holds a queue** (research, ab/wire-fp-echo-g12s2 on g12s-q `eaf75cdf`; ADAPTIVE links only; no wire change; `tickle.c`, `g12s_wait_of()` only; no new switch: `TT_G12S` and `G12S_OFF` cover it). A hold trace (WIRE_AB_2026-12-05.md sections 115 and 117) logged the srtt and the link's RTprop (`ap_rtprop_ns()`) at every g12s hold. On N4 the holds came at an srtt / RTprop of 1.3-1.7. There the longer wait mostly delayed a resend that was needed after all, and the tail rose. On P6 they came at about 10 (2-3 in the dip), on S1 at 5.1, all at 2 or more. There it kept the extra copies off the queue. On M2 the srtt was never measured, so g12s did not act. g12s2 therefore gives g12s's wait only where the reader's srtt is at least 2 x the link's RTprop. Below that it returns none, and g12q's wait stands. In the traced runs a threshold of 2 removed 112 of N4's 117 delayed resends and kept 1659 of P6's 1755 saved copies and all 757 of S1's. A threshold of 3 would lose P6's dip and some of S1's.

Tests (g12s2, test_train.c):
- `test_g12s2_long_wait_only_with_a_queue` (srtt 100 ms, RTprop set as the seed with no sample):
  - RTprop 10 ms (10 x) and 50 ms (exactly 2 x): the timeout;
  - RTprop 51 ms (just under 2 x) and 70 ms (1.4 x, N4's case): none. Since g12s3 a stale srtt at 70 ms is judged on the newest round trip (300 ms) and gives it; with a newest round trip of 120 ms, also under 2 x, none;
  - stale srtt over the threshold (RTprop 40 ms): the newest round trip, as g12s;
  - no srtt (M2's case): none at an RTprop of 1, 10 or 100 ms.
- `test_g12s_k2_waits_for_the_repair_timeout` adds two cases. An RTprop of 60 ms gives g12q's 100 ms, with nothing in `g12s_held`. An RTprop of 40 ms, over the threshold, gives g12s's wait. It is answered at 210 ms, not 200, with 11 holds in `g12s_held`. The same test on g12s-q `eaf75cdf` gives the same 210 ms and 11 holds, so this does not come from g12s2. At this RTprop the 200 ms request falls just short of the timeout; the cause was not traced further. Its other cases run at an RTprop of about 10 ms, over the threshold, so they also cover g12s2 there.

**g12s3, the g12s2 threshold judged after staleness, and not on the first samples** (research, ab/wire-fp-echo-g12s3 on g12s2 `42b138a6`; ADAPTIVE links only; no wire change; `g12s_wait_of()`, plus a saturating `tt_PeerAck.g12s_srtt_n` counted in `large_order_arrived()` and cleared with the srtt; no new switch). Two hold traces on g12s2 (WIRE_AB_2026-12-05.md sections 119 and 120) showed two gaps. On P6 the dip's srtt stayed low (1.7-2.4 x RTprop) and stale while the link's round trip rose. g12s2 judged the threshold on that srtt first, so g12s fell back to g12q's short wait in the runs with the largest tails. On N4 every g12s2 run with g12s holds had them from the first srtt, a single repair timed during a delay step at 2-3.5 x RTprop. One of those runs held the fmtu tail. g12s3 therefore:
- reads staleness first, and judges a stale srtt on max(srtt, the link's newest round trip); the wait it gives is unchanged (the timeout when fresh, the newest round trip when stale);
- gives no g12s wait until the srtt holds `G12S_MIN_SAMPLES` (4) round trips. In the traces every P6 hold came after 5 or more srtt values, and 40 of N4's 62 after the first.
With g12s's wait 0 nothing changes from g12qt, as on g12s2. g12q's own K2 wait is not changed.

Tests (g12s3, test_train.c):
- `test_g12s3_no_wait_on_the_first_samples`: srtt 90 ms at 3 x a 30 ms RTprop gives none with 0-3 samples, fresh or stale, and the timeout with 4 or 255.
- `test_g12s3_stale_low_srtt_judged_on_the_newest_round_trip`: srtt 30 ms at 1.5 x a 20 ms RTprop, newest round trip 300 ms. Fresh: none. Stale: 300 ms. Stale with a newest round trip of 35 ms: none; of 40 ms (exactly 2 x): 40 ms. Stale with no round trip sample: none.
- `test_g12s_k2_waits_for_the_repair_timeout` keeps every case, RTprop 40 ms included (210 ms, 11 holds), with 4 samples in the srtt, and adds the fresh case with 3: g12q's 100 ms, nothing in `g12s_held`.

