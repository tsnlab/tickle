# TickLE design

**TL;DR**
- A small pub/sub and RPC middleware in C for controlled links and microcontrollers; `rmw_tickle` puts ROS 2 on it.
- Core never allocates, starts no thread, does not depend on ROS 2, and counts every drop.
- Own UDP wire (`tt_VERSION` 14), RTPS-like: per-datagram seq_nos, NACK repair, broadcast discovery.
- Same-host peers use a shared-memory ring; large samples use caller buffers, a shared region, or IP-fragmented runs.
- Every constant with its default and reason: section 15. Where this text and the code disagree, the code is right.

Older text: `git show 0a7926a0:docs/DESIGN.md` (and before the 2026-10-17 rewrite, section 16).
Figures: [RESULTS.md](RESULTS.md). ROS layer: [RMW.md](RMW.md). Tests: [TESTING.md](TESTING.md). Plans: [ROADMAP.md](ROADMAP.md).

## 1. Overview

TickLE targets controlled links (10BASE-T1S, TSN, one trusted L2 segment), on FreeRTOS and Linux.

| principle | what it means |
|---|---|
| The core never allocates | no `malloc` in `src/`; tables are compile-time sized or attached by the caller |
| No ROS 2 dependency | ROS concepts live in `rmw_tickle` |
| No threads of its own (the user's rule) | work runs on callers' threads, from the poll loop or in the kernel |
| Own wire, not DDS | UDP/IPv4, RTPS-like ideas, smaller framing, not DDS-compatible |
| Every drop is counted | a silent drop looks like network loss |
| Wire changes leave every test better (the user, 2026-09-26) | targeted metrics improve beyond 2xSE, none regress; each bumps `tt_VERSION`, except a reserved field given a meaning whose zero is the old one (section 3) |

## 2. Context, nodes, endpoints and the poll loop

**Contexts and nodes.**

| object | owns |
|---|---|
| `tt_Context` | sockets, scheduler, poll loop, discovery, liveliness, segment; its id is the wire's `source` |
| `tt_Node` | name, namespace, index (up to `tt_MAX_NODES`); index 0 is the default node `tickle_<id>`, made on first `tt_Context_create_*()` shorthand |
| `tt_Publisher`, `tt_Subscriber`, `tt_Client`, `tt_Server` | endpoint state, embedding `tt_Endpoint` and the node index |
| `tt_Topic`, `tt_Service` | the type: sizes, encode/decode |

`tt_Node_destroy()` refuses while an endpoint lives on the node.

**Context options** (`struct tt_InitOptions`, bundle 1 of ROADMAP "Context options", 2026-10-21). `tt_Context_create_with(ctx, &opts)`
copies the options into the context (`ctx->opts`, each zero resolved to its default, as in `tt_QosProfile`) and checks
them: a value this build cannot honour is `tt_RET_INVALID_ARGUMENT` with the field named in the log, where it used to be a
`static_assert` or a silent clamp. Grouped by subject; only `net` is filled so far - address, broadcast, port, context
id, the links (each with its unicast threshold), discovery range, segment slot size, hybrid mode, reassembly ceiling.
The other groups (discovery, reliable, service, qos, poll, socket, hybrid_transport, segment, capacity) are one-byte placeholders
each later bundle replaces. Every reader - core and both HALs - reads the context's copy, so two contexts in one process
can differ. `tt_Context_create(ctx)` is `tt_Context_create_with()` given the deprecated process-wide `_tt_CONFIG`, read
once; writing `_tt_CONFIG` is deprecated and goes when the last caller has moved. A default context is byte-identical on
the wire to one created before the options existed (`tests/wire_identity_initoptions.sh`).

**Service options** (`tt_InitOptions.service`, bundle 4): the call retry seed, count, granularity, ceiling multiple and
deadline per send, the kept-answer gap multiple and the deferred-response timeout, each 0 = its `config.h` default. A
Client's own `call_retry_*` still override seed and count. The old `static_assert`s between them are creation checks.
The client's schedule is interop-semantic (a server reckons it from its own options), so a non-default one is accepted
with a warning. rmw_tickle's client retry count is the context's deferred timeout / 100 ms. Default behaviour is
trace-identical (`tests/wire_identity_service.sh`).

**Discovery options** (`tt_InitOptions.discovery`, bundle 2). The discovery and liveliness timings of sections 5 and 9
are the context's own: cycle, update interval, tx interval, lease divisor, longest lease, list-request retry and
attempts, liveliness deferral and its cap, miss threshold (the silence is derived per context), the full-scheduler
warning interval. The config.h constants are their defaults. Checked at creation: every duration at most a day and the
tx interval at most the update interval (the silence against the segment's dead-reader time moved to bundle 8). The
summary carries the update interval and miss threshold (section 5), and the peers judge the context's silence by them,
so a context created with either different from the default logs one INFO line, not the WARNING it logged until
2026-10-22: only a peer built before then still judges it by its own. The lease floor (`lease_divisor` x tx interval) is the
context's at an endpoint's creation; `tt_QosProfile_resolve()` and `tt_*_storage_size()`, which have no context, keep
the default's. rmw_tickle reads its watchdog period, stall threshold, MANUAL_BY_TOPIC default lease and lease floor
from its core context.

**Reliable options** (`tt_InitOptions.reliable`, bundle 3): the timing of section 6 - `deadline`, `retry_interval`,
`retry_initial`, `retry_granularity`, `timer_lateness_initial`, `max_srtt_multiple`, `retry`, `backoff_shift`
(`tt_RELIABLE_NO_BACKOFF`: none), `stuck_warn_interval`, `idle_heartbeat_period` (for a Publisher whose own option is 0;
`tt_QOS_DURATION_INFINITE`: off) and `idle_heartbeat_retry_multiple`. Each zero is its section 15 constant. Refused at
creation: `retry` 255 (the saturating counters never pass it), `backoff_shift` above 16, a fixed or starting interval
that overflows 64 bits once backed off, a G above 32 bits. `tt_reliable_retry_interval_configured()` takes the context.
A default context sends the same bytes at the same instants on a lossy exchange that reaches every reader
(`tests/wire_identity_initoptions_reliable.sh`).

**Hybrid options** (`tt_InitOptions.hybrid_transport`, bundle 7): the estimator's and control law's 21 settings
(section 8), each 0 = its `tt_HYBRID_*` default. `tt_HYBRID_N_MAX` stays the build's largest run and `n_max` a runtime
bound under it; a reader below it advertises that many units. The slow start is a runtime `min()`
(`tt_HYBRID_SLOW_START_OFF`); `path_clean_ns` scales with `queue_lifetime_ns`. `tt_HYBRID_COLLAPSE_Z` stays compiled
(the 99.9% table assumes it) and the stale exposure is derived, `-ln(stale_false_forget)`. A build without the hybrid
transport refuses the group set, compared byte by byte (no soft-float on RV32). Cost: none measurable, 0 instructions per 1 MB
sample within spread, VERDICT=PASS on 2cf7d2d0's change before its rebase onto bundles 3 and 6
(`hybrid_options_insn.sh`: the halving threshold and the stale floor are copied into each estimate); default behaviour
is trace-identical (`tests/wire_identity_hybrid_estimator.sh`). On the rig (`rmw_keepall_rig.sh`, A ed1d3a2a, same
build): Array1m 30 Hz and Array4m 15 Hz reliable cross-host, 100% delivered and latency equal at 0, 0.1 and 1% loss; at 1%
CPU per run is bimodal on both arms (about 4.5 / 3.5 or 5.5 / 4.5 ms per MB, sub / pub), and 10 reps per arm gave 2/10
runs in the high mode on each (Fisher p 0.71) and low-mode CPU +0.77% sub, -0.04% pub.

**Segment options** (`tt_InitOptions.segment`, bundle 8; section 10). The ring's bytes and slot size (`slot_bytes`, moved
from `net.segment_slot_bytes`, which no release carried), the fence hold, the dead-reader time, the drain bound per poll,
the reader's re-measure bound, the stall report, the attach-retry and the revalidation times; each 0 = its config.h
constant. `bytes` sets the slot count (largest power of two that fits, 4 to the build's `tt_SEGMENT_SLOTS`, which sizes
the reader's per-slot state); 0 keeps `tt_SEGMENT_SLOTS` slots at any slot size, as before. `dead_reader_ns` 0 is derived
at creation from the context's discovery timing (one update interval; `tt_SEGMENT_DEAD_READER_NS` at the defaults).
Checked: slot holds a datagram, 4 to `tt_SEGMENT_SLOTS` slots, fence hold < dead reader < silence, `probe_every_max` a
power of two (the window is a mask; no 64-bit modulo on rv32). `tt_PUBLISHER_CLAIMS` and `tt_SEGMENT_FENCES_SEEN` stay
compile-time. The attach-retry and revalidation times are read only by the summary tick. Cost, corrected: this
paragraph said "per-record
cost unchanged" for the first build, and the rig's same-host gate v2 A/B (A fab14fd9, B that build before its rebase,
`ab_samehost_initoptions8_segment_20261022-003748`, placement control held) read +0.6% to +1.7% server and +0.6%
client user instructions a sample on BE p1/p3, reliable p3 and latency p1/p3. The drain compared every record against the runtime bound, one live value too many on aarch64: drain_own_segment +7.8
instructions a call, the only function that moved (`aarch64_insn/samehost_qemu.sh`, exact counts). Each lock chunk now
folds the bound into its own count, one compare a record: -15 a round trip against main there, and on the PC
(`initoptions8_segment_insn_pc.sh`, A 05118219, B e93346b4 before its rebase, n 6/6/6 a cell) latency p1/p3 -0.17% client and -0.36%
server, BE p1/p3 and reliable p3 clients -0.04% to -0.30%. Its pre-registered verdict is FAIL all the same, on the
BE p1/p3 and reliable p3 servers only: their count on this PC is bimodal - a reader that catches the writer mid-copy
polls the claimed head, 0.13-0.34 head stalls a sample against 0.03-0.04 - and the placement arm itself moved +16% to
+68% there; within one mode B is at or below A. The unfixed build failed on the latency cells (+5 a round trip, server),
which the earlier PC run (user plus kernel instructions, other cells) could not see. The rig decides: same-host gate
v2 A/B of the fixed build (A 05118219, B 8b2f69ed's tree before its rebase, `ab_samehost_initoptions8v2_segment_20261022-050502`,
REPS 4, sentinel control held at -0.20%) reads IMPROVED: 6 comparisons better, 28 held, none worse.

**Capacity** (`tt_InitOptions.capacity`, bundle 9): how much of a fixed table a context uses - `ack_entries` (readers a
Publisher tracks), `peers` (a Publisher's or Client's peers, a Subscriber's writer proxies), `request_history`,
`publisher_claims`, `large_retained`, each at most and by default its compiled size (`tt_MAX_ACK_ENTRIES`,
`tt_MAX_PEER_COUNT`, `tt_RELIABLE_REQUEST_HISTORY`, `tt_PUBLISHER_CLAIMS`, `tt_LARGE_RETAINED`). The arrays keep that
size, so no struct and no `tt_*_storage_size()` changes (the six bytes fill padding: `tt_Context` is the same size on
Linux and RV32); memory is bundle 10's. A limit is read only where an entry is taken, never on a walk - the entries past
it stay empty - so the per-sample peer scans and the large ring's index are untouched. A full table refuses as it did at
the compiled size. `peers` must exceed every link's unicast threshold, so a full table still means broadcasting.
`tt_DISCOVERY_PENDING_REQUESTS` stays compiled: a full table only skips retries. Cost: none measurable - user instructions per sample, client, B vs A with A+P the placement control, every
row EQUAL: p1 +0.02% (P -0.01%), p3 +0.01% (-0.01%), t1 +0.01% (+0.02%), t3 0.00%, 1% loss l1 +0.01% (0.00%), l3 0.00%
(-0.01%) (`initoptions_insn_pc.sh`, A 05118219, B 64bcbd1c's tree before its rebase, 3 reps). Default behaviour is
wire-identical (`tests/wire_identity_initoptions_capacity.sh`). Rig, A 05118219: core gate v2 PASS (0 CPU/latency
WORSE; 1 of 88 listed, c3 client user instructions +0.04%); Array1m 30 Hz reliable cross-host, KEEP_LAST 10 and
KEEP_ALL, 0 and 1% loss (`rmw_keepall_rig.sh`, 5 reps, pre/head/aa): 100% delivered, latency equal, CPU equal at 0%
and on the same bimodal levels at 1%.

**Traffic classes and send time** (network profiles items D and E, 2026-10-22; `tt_InitOptions.socket.tx_class[]`,
`.txtime`, Linux HAL; FreeRTOS ignores them). Every datagram is of one class, read from what it carries
(`tt_tx_class()`): CONTROL when nothing of it is a user's (discovery announce, summary and list request, HEARTBEAT,
ACKNACK, a segment's fence and bell), REPAIR when it is a call's retry (the header's retry count) or core is resending
(the NACKed-resend and durability-backlog loops mark `ctx->tx_class`; a resent DATA is byte-identical to the original),
else DATA - so a summary or match HEARTBEAT riding with a sample is DATA. Per class an SO_PRIORITY (a qdisc band;
a VLAN PCP through the interface's `egress-qos-map`, which the user sets) and a DSCP; 0 sets nothing. All classes
share the data socket, so, measured on Linux 7.0 (`tests/test_socket_marks.c`):

| what | how it goes |
|---|---|
| DATA's priority and DSCP | on the socket at bind: `IP_TOS`, then `SO_PRIORITY` (IP_TOS alone sets the priority from the TOS) |
| another class that differs | per datagram: `IP_TOS` and `SO_PRIORITY` control messages; a sendto() becomes a sendmsg() |
| `SO_PRIORITY` per datagram | asked at bind with `MSG_PROBE`; a kernel without it (EINVAL) keeps the socket's priority, the TOS still per datagram |
| priority 7 and above | `SO_PRIORITY` needs CAP_NET_ADMIN; refused (EPERM), the class keeps the socket's, with a warning |
| all classes equal | per socket only, nothing per send |

`txtime` on puts SO_TXTIME (CLOCK_TAI, deadline mode off) on the data socket - CAP_NET_ADMIN, else one warning and no
times; `tt_Publisher_publish_at(pub, data, tai_ns)` then sends that publish's datagrams with SCM_TXTIME. An ETF qdisc
releases them at their time and drops an untimed or late datagram of the socket, so only the DATA class should be
mapped into an ETF queue. With every option 0 the HAL tests one byte per send and the syscalls are those of before
(`test_socket_marks.c`; 41 mutants, `tests/mutants_socket_marks.py`, all killed). Cost at the defaults: user instructions
per round trip, B vs A with A+P the placement control, every row EQUAL (`initoptions_insn_pc.sh`, A 6c355fa2, B 4a1fbda5
before its rebase, 3 reps, ~/rig_results_safe/socket_marks_insn_pc_20261022-144615): client p1 +0.09% (P 0.00%), p3
+0.20% (+0.06%), t1 +0.07% (+0.12%), t3 +0.07% (-0.03%); server p1 +0.12%, p3 +0.23% (bound 0.30%), t1/t3 within their
10-13% spread. A p3 rerun with perf record (2 reps) read -0.05% client and +0.03% server, and no function moved beyond
its sampling noise. netns, the kernel's own counters (`socket_marks_netns.sh`, 400 samples at 2 ms,
~/rig_results_safe/socket_marks_netns_20261022-144525, 4a1fbda5 before its rebase): with DATA (5, DSCP 46), REPAIR (3,
16), CONTROL (2, 8) and 10% loss on DATA's band, the sender's prio bands carried exactly the HAL's counts (DATA 400 = 364
sent + 36 netem drops, CONTROL 8, REPAIR 36) and the receiver saw those TOS bytes in those numbers; with the defaults
every datagram went with priority 0 and TOS 0. A send time 2 ms ahead: under pfifo the sample arrived 1977 us before it
(p50, sent at once), under ETF (delta 200 us) 182 us before (min/p99 192/156 us; software ETF dequeues delta ahead of
the time), 0 ETF drops.

**Link profiles** (`tt_LinkOptions.profile`, network-profiles phase 0 items B and G, 2026-10-22). A link names its
medium, and the profile fills the link's zero fields; an explicit field always wins. ETHERNET (0) is every value a
context had before. WIFI is ETHERNET's values but for discovery ("Wi-Fi discovery" below, 2026-10-23) and its
readers' retry estimate ("Wi-Fi repair timing" below); the update
interval does not change per profile (each context's summary carries its own timing since 2026-10-22).

| field | ETHERNET, WIFI | T1S | TSN | applied |
|---|---|---|---|---|
| `mtu` | 1500 | the interface's (1500 if unknown) | the interface's | context: the smallest |
| `link_rate` | 1 Gbit/s | 10 Mbit/s | 1 Gbit/s | T1S's retry floor |
| `retry_floor_ns` | none | 2 PLCA cycles: 2 x 8 nodes x one MTU frame at `link_rate` (19.7 ms at 1500) | none | context: the longest |
| `batch` / `batch_tick_ns` | off / context's | on / context's (1 ms) | off | context: on only if every link is |
| `idle_heartbeat_ns` | context's (250 ms) | 1 s | context's | context: the shortest |
| `piggyback_divisor` | none | 8 (every window/8 samples) | none | context: the most frequent |
| `unicast_threshold` | 2 | always broadcast | 2 | **per link**, on the send path |
| `large_fragmentation` | context's | MTU units | context's | context: MTU if any link is |
| `pacing_rate` / `pacing_burst` | off | 75% of `link_rate` / 4 MTU frames | off | **per link** ("Send pacing" below) |
| `summary_unicast` | off; **WIFI on** | off | off | **per link**: copies to the peers on it |
| `announce_repeats` | none; **WIFI 3** | none | none | context: the most |
| `discovery.miss_threshold` (context's, where 0 or default) | 3; **WIFI 6** | 3 | 3 | context: WIFI's if any link is WIFI |
| `repair_timing` | off; **WIFI on** | off | off | context: on if any link is |
| `repair_reveal` / `repair_reveal_pace_ns` | OFF / 0 (least transit) | OFF / 0 | OFF / 0 | context: the most / the longest any link sets |

Only the unicast threshold is per link: the send path already resolves each destination to its link. Everything else
is one value for the context, because a datagram is encoded once for all the links it goes to and a sample is cut once
and cached for repair; a reader's retry timer does not know its writer's link either. Each is combined in the direction
that is safe for the most demanding link - the smallest MTU, the longest floor, the shortest idle HEARTBEAT - and
written where the context already kept the setting: the tick into `discovery.tx_interval_ns`, the idle HEARTBEAT into
`reliable.idle_heartbeat_period` (each only where the context left it at 0 or its default; a contradicting explicit
pair is refused), the floor under the measured G at its least and its cold start (a fixed `retry_granularity` is the
caller's and stays), the batching and piggyback period into a Publisher whose options leave them to the context
(`tt_PublisherOptions.batching`, `heartbeat_piggyback_every` 0). So no retry, publish or receive path reads a new field
for these.

The MTU (item G): below 1500 it cuts every datagram built from more than one submessage, every announce part and every
fragment (`tt_Context.control_max`); `tt_CONTROL_MAX_LENGTH` stays the ceiling. Compatible with every reader: a reader
learns a sample's continuation length from its fragments (`frag_learn_cont_length()`, the fast path's). Not cut: a
large sample's units (`FRAG_*_L`; the reader places them by index at the full length, so a shorter unit is a wire change),
a service request or response (they never fragment), and anything in a build that does not fragment (core's default,
1472 B), which keeps sending whole what it accepted. A context cut short sends MTU units only, since a run's units are
full-length. An MTU at which `tt_MAX_SAMPLE_LENGTH` needs more than `tt_FRAG_MAX_COUNT` fragments is refused; from
the interface, it falls back to 1500. The zero-copy publish's direct unicast (`publish_zerocopy()`, for an in-place
encoder) compared with the compiled `tt_UNICAST_PEER_THRESHOLD` until 2026-10-22, and unicast on a T1S link; it now
takes each link's share as a flush does (`test_link_profiles.c`, the zero-copy case).

Cost: none measurable - the publish path reads `control_max` where it compared with a constant. User instructions per
sample, client, B vs A (A+P the placement control), 3 reps, every row EQUAL: p1 -0.04% (P -0.04%), p3 +0.04% (-0.01%),
t1 +0.03% (-0.01%), t3 +0.05% (-0.01%), 1% loss l1 +0.02% (0.00%), l3 +0.11% (+0.10%) (`initoptions_insn_pc.sh`,
A 6c355fa2, B 329c7481 before its rebase, `linkprofiles_insn_pc_20261022-141720`). Default behaviour wire-identical
(`tests/wire_identity_link_profiles.sh`, core and fragmenting builds). T1S over a 10 Mbit/s tbf veth of MTU 1000 in two
namespaces (`t1s_profile_netns.sh`, PASS): 907 broadcast datagrams of at most 972 bytes for 6000 samples, none
IP-fragmented, against ETHERNET's 6007 unicasts; ETHERNET batching on that link IP-fragmented 600.
Rig core gate v2 (A 6c355fa2, the branch before its rebase): PASS, 0 CPU/latency WORSE; 7 of 88 rows listed, client
user instructions +0.1% to +3.4% on the p4 cells (c4, c15), server +0.1% to +1.0% (c10, c11, c17).

**Wi-Fi discovery** (network-profiles phase 3, local values, 2026-10-23). The baseline (RESULTS `WB`) found every false
peer death between nodes that exchange no data, whose liveliness rests on the broadcast summary; Wi-Fi sends a broadcast
at the basic rate with no ACK or retry, a unicast with MAC retries. Discovery stays broadcast (the user, 2026-10-06);
WIFI adds three things, each for one failure:

- **Unicast copies of the summary** (`summary_unicast`): each summary also goes by unicast to every peer known on the
  link - list applied, address from its latest summary - one round per update interval, at most 16 copies a round,
  later rounds taking the peers in turn (`send_summary_copies()`). A second path for the loss that hits broadcast
  alone. Not on a link that broadcasts to one peer (`unicast_threshold` always-broadcast): a copy would be a broadcast.
- **A miss threshold of 6** (silence 6.5 s, carried by the summary): for the loss that hits both paths. A GE model of
  the WB arms (idle sender, 1 summary/s, bursts per packet as netem counts them) put false deaths per pair-hour, copies
  on, at 3.8 (threshold 3), 0.61 (5), 0.29 (6), 0.05 (8) at 10%B4 and 1.4 / 0.77 / 0.45 / 0.23 at 5%B8; without
  copies 6 leaves 48 at the `bc` arm's 30% broadcast loss. 6 keeps detection under DDS's default leases (10 s, 20 s).
- **Announce repeats** (`announce_repeats`): a change's broadcast announce goes 3 more times, 100, 200 and 400 ms apart
  (`arm_announce_repeats()`); a later change restarts them. A peer that has the list ignores a repeat; one that missed it
  answers it as the change (first contact). A join waited one summary interval for one lost announce (WB R6: 1.0-1.1 s).

Off the per-sample path: one round a second, a scheduler entry per change, the summary's source address recorded.
ETHERNET's wire is unchanged (`tests/wire_identity_link_profiles.sh` and `_discovery_timing.sh`, the former with a
mutant giving every link WIFI's copies and repeats, which differs).

**Wi-Fi repair timing** (`repair_timing`, network-profiles phase 3, local values, 2026-10-23). Which recoveries a
reliable reader times for its retry interval (section 6). The default times those answered within `tt_RELIABLE_RETRY`
retries, none the back-off reached, and waits `retry_initial` (1 ms) until the first. On the WB Wi-Fi arms a recovery
takes 6-50 ms, so every one reached the back-off, none was ever timed, and the reader asked every 1 ms for good: 2-3
resends per lost datagram, copies after delivery of 18-36% of samples under the time-varying arm. With `repair_timing`
the first recovery is timed whatever the back-off (with no estimate the waits were `retry_initial`'s, not an interval
the back-off doubled), and after it only one its first request answered (Karn's rule): a retried recovery spans its
retry's wait, and timed (the default rule once seeded) it grew the interval with the loss and put a doubly lost
sample's second round late - one-way p99 38-40 ms against 22-23 ms at 5% loss, bursts of 4. A busy recovery (the
writer's large sample still arriving) seeds nothing, and a writer of large samples keeps the default rule past the seed:
its gaps wait behind the rest of the send, nearly every recovery has a retry, and under Karn's rule its estimate stayed
at the seed (one 1 MiB rep resent 208,479 units against 6,000-9,000). Read on the recovery path only (`end_watermark_probe()`); the
retry, publish and send paths are unchanged, and ETHERNET's recoveries are timed as before. Measured in RESULTS `WR`.

**The least-transit floor** (2026-10-27, every link, both timing rules). `path_recovery_sample()` folds no recovery as
faster than `tt_WriterProxy.transit_min_ns`, the least repair transit the proxy has timed (from the oldest remembered
ACKNACK naming a missing unit to a targeted copy's arrival). A probe whose repair was already on its way gave samples
of ~0.1-0.2 ms; folded as they were they collapsed the reader's retry estimate for the rep (22 of 840 PC reps on main,
0 with the floor). The cost is latency, which the user accepted: main's short samples made it ask sooner (`tv` median
rep p50 74.3 against 68.5 ms). 4 B in existing padding, no wire change. RESULTS `RLC`, `RLF`.

**Repair reveal** (`repair_reveal`, `repair_reveal_pace_ns`, C11, 2026-10-30). TL;DR: ALL_MISSING by default on WIFI
(the user's call, 2026-10-31), OFF on every other profile. On Wi-Fi it halves large RELIABLE samples' p50 for ~15-35%
more resends; that cost is an accepted trade, not a NO WORSE regression. Set OFF on a Wi-Fi link whose datagrams cost
more than latency, or that carries only small samples (no latency gain there). A context takes the most any link asks,
so an Ethernet link sharing a context with a WIFI link re-asks too; to keep it OFF, set the WIFI link OFF or use two
contexts.

When a repair arrives above the watermark while a gap is open, a reader can ask again at once instead of on its retry
timer. On a path that keeps the writer's order, every unit asked for before that repair and still missing had its
repair sent first, so that repair is lost. Any sample size, any profile.

| mode | asks again for | when to set it |
|---|---|---|
| OFF (default but WIFI) | nothing: the retry timer and the HEARTBEAT chase only | wired links; any link where datagrams cost more than latency (T1S, a shared medium) |
| REVEALED | only the units the arrival proves lost | a lossy link where copies are costly: few extra copies, a lower p50 at moderate loss (ge5b2, `tv`), but not at ge10b4 |
| ALL_MISSING (WIFI default) | everything missing, repairs still on their way included | a lossy link (Wi-Fi) carrying large RELIABLE samples where the p50/p99 matters. Costs resends and duplicates |

`repair_reveal_pace_ns`: the least time between two reveals to one writer. The default 0 is the least repair transit the
reader has timed. Nothing can come back sooner, and without a pace a run of arriving repairs sends one ACKNACK each
(test_large_sample: 326 reader datagrams against 584 unpaced, 4 x 1 MiB at 10%).

Measured on the PC netns Wi-Fi emulator (PROFILE=wifi, 1 MiB RELIABLE at 5 Hz, 6 reps a cell, against main with an
A/A control; RESULTS `RVL`, run `c11p`):

- **ALL_MISSING:** fixes R4 at ge10b4, one-way p50 111.6 -> 56.1 ms (limit 74.2) and p99 498 -> 259 ms. Under `tv`,
  p50 66 -> 52 ms and p99 539 -> 396 ms. Delivery stays 100% and CPU is equal. The prototype measured the same
  (56.5 ms).
  - The cost: 15-34% more resends and 3-9x the duplicates (962-2,969 a rep against 134-703). The writer's RACK time
    rule resends repairs that were still in flight.
  - On 100-byte samples at 100 Hz: 12-14 reveals a rep, and no latency gain (ge5b4 p99 69.9 against 72.4 ms, A/A
    65.7). Resends rose at ge5b4 (418 against 327 a rep); `tv` was unchanged.
- **REVEALED** (prototype run `c11o2`): ge10b4 p50 116.0 ms, not fixed. ge5b2 p50 76.6 -> 55.6 ms and `tv` 68.7 ->
  55.1. Duplicates stay near main's; 3 arms are above the noise band (ge5b2 244 against 152 a rep).
- **OFF** sends what the parent sent, byte for byte and to the nanosecond, in a lossy sim, large and small
  (`tests/wire_identity_repair_reveal.sh`). In netns it sat within the A/A spread (4 rows off the floor against A's 3).

A small-sample writer has no resend order, so ALL_MISSING's extra requests on small samples are all resent.
Unit tests: `test_a_small_reader_reveals_as_its_mode_says` (test_reliable_pubsub), `test_a_reveal_names_only_what_it_reveals`
and `test_a_repair_shown_lost_by_a_later_one_is_asked_for_at_once` (test_large_sample). Code: `maybe_reveal_lost_repairs()`.

**Send pacing** (`tt_LinkOptions.pacing_rate`, `pacing_burst`; network-profiles phase 0 item F, 2026-10-22). A paced
link averages at most `pacing_rate` bits per second on the wire (IP, UDP and Ethernet framing counted, a datagram's
frames by the link MTU), through a token bucket of `pacing_burst` bytes. T1S paces at 75% of `link_rate` (7.5 Mbit/s):
the plan's 70-80%, the middle, leaving a quarter of the bus for the other nodes' PLCA turns and for what this node sends
unpaced; a burst of 4 frames of the link MTU (6152 B at 1500) is a few PLCA turns' worth, the large-run cap. ETHERNET,
TSN and WIFI are off (`tt_PACING_OFF`), and so is a context with no links configured.
The library applies no margin to a rate you set; the guideline for choosing one (about 95% of the expected bandwidth) is in section 14, "Wi-Fi tuning".

| rule | detail |
|---|---|
| where | one bucket **per link** (`tt_Context.pacers[]`, as `links[]`): unlike B's combined values, every paced send is addressed to one destination, which the send path already resolves to its link (`link_of_ip()`); a T1S bus and an Ethernet uplink do not slow each other. Kept as the time the link's sends so far finish at the rate (`until_ns`); the backlog `until_ns - now` is the bucket's emptiness |
| counted | every datagram that leaves over UDP, whatever sent it, where it leaves: the seam (`seam_send*()`) and `large_send_batch()`; a same-host segment's records are not |
| waits | a **large sample's units**: the send cursor sends what the bucket holds (`pace_units()`) and stops with `pace_at_ns`; `large_pump()` then schedules `large_send_resume` for when one unit fits (`large_wait_for_pace()`, `pacing_waits`) - the machinery a full socket buffer uses, never a wait or a sleep in the publish. What the publish has not encoded yet is encoded first, as for a full buffer. A datagram longer than the whole burst (a unit IP-fragmented on a narrow link, a hybrid run) goes alone from a full bucket |
| repairs | a **retransmission** (`retransmit_one_sample()`, `large_resend()`) goes while the backlog stays within two bursts: it is answered ahead of the large send, which waits for it, by at most a burst. Past that it is not sent, not marked resent and not gone: the reader's next ACKNACK asks again (`pacing_repairs_deferred`) |
| not held | ordinary DATA, announces, HEARTBEATs, ACKNACKs and a small sample's fragments go at once and are counted. They are what pacing protects - a periodic sample's latency - and core has no queue to hold them in; holding them would add latency where the large send is what fills the bus. On T1S they are already batched on the 1 ms tick |
| off | `tt_Context.pacing` false: each send site pays one branch on it, nothing else |

**Rate control** (`tt_LinkOptions.rate_control`, `rate_min_rate`, `rate_queue_ns`; 2026-11-19, opt-in). How the link's rate is
set: `tt_RATE_CONTROL_OFF` (0, the default) means what `pacing_rate` says - FIXED at it when set (T1S's 75 % profile
rate included), not paced otherwise - so a program that sets only `pacing_rate` is unchanged; `tt_RATE_CONTROL_FIXED`
is that, asked for by name (it needs a `pacing_rate`); `tt_RATE_CONTROL_ADAPTIVE` finds the rate the link delivers from
what its readers report, holds the queue short, and never goes above `pacing_rate` (the cap; 0 = `link_rate`) or below
`rate_min_rate` (0 = `tt_RATE_MIN_DEFAULT`, 100 kbit/s, or the cap if lower). ADAPTIVE needs a build with
`tt_LARGE_SAMPLES`. One estimator per link, fed by every reader on it: the readers' delivered bytes are pooled, the
round trip is the least over all of them. It reads each ACKNACK's advance in units held, and a large send on an
adaptive link solicits a report (a HEARTBEAT) now and then, at most once per round trip and per two units of send time,
so that a clean stream answers. The round trip is read from the send time of the newest unit a report shows received. Since 2.2.0
the link's capacity is also measured from a **packet train**: the first 16-40 datagrams of each large sample go back to back, and the reader
reports their arrival span (section 3, "Reserved bytes given a meaning"); the rate is set to what the span says, and the estimator above keeps the
queue short between trains (experiments/adaptive_pacing/DESIGN.md section 28). Small samples, discovery,
HEARTBEATs and ACKNACKs go at once and are counted, as above. No wire change. **Status: EXPERIMENTAL, opt-in; the default is OFF, the WIFI profile stays unpaced and nothing on the wire changes.** Measured only on `tc`/netem links, not on Wi-Fi; the numbers are in "Wi-Fi tuning" (section 14) and RESULTS section 5. With a `pacing_rate` set it is a prior and the cap: the rate starts at 95% of it, and a prior larger than the real link is harmful. Design, model and the plan to validate it: `examples/perf_hil/experiments/adaptive_pacing/DESIGN.md`.

Refused at creation: a `pacing_rate` below `tt_LINK_RATE_MIN` or above the link's `link_rate`, a `pacing_burst` below
`tt_PACING_BURST_MIN` (one full 1500-byte frame on the wire) or on a link that is not paced. An EPOLLOUT wake for
another Publisher resumes a paced send early; it finds the bucket and waits again.

Cost: none measurable. User instructions per sample, client, B 839eb9cb vs A 9c0b1040, both before their rebase (A+P the
placement control), 3 reps, every row EQUAL: p1 +0.03% (P -0.01%), p3 +0.06% (+0.03%), t1 +0.07% (+0.00%), t3 +0.07%
(+0.00%), 1% loss l1 +0.07% (-0.01%), l3 +0.05% (-0.00%); 8,202 round trips a p run, 1.1-1.3 M samples a t or l run, 0
void (`initoptions_insn_pc.sh`, `pacing_insn_pc_20261022`). Rig core gate v2 (A 9c0b1040, B e64d5a93, both before their
rebase onto D+E and the discovery timing, `coreAB_3f5d210b_20261022-203136`): PASS, 0 CPU/latency WORSE; 5 of 88 rows
listed, user instructions +0.08% to +0.12% (client c2, c3, c10; server c10, c16). Wire- and time-identical when off
(`tests/wire_identity_send_pacing.sh`: core, fragmenting and large builds, parent-vs-parent control identical, ETHERNET
paced at 10 kbit/s differs in each). T1S over a 10 Mbit/s tbf veth (burst 16 kB, latency 100 ms) in two namespaces, a
256 kB RELIABLE sample every 500 ms and a 100-byte sample every 10 ms for 15 s (`t1s_pacing_netns.sh`,
`t1s_pacing_netns_20261022-run2`, PASS): pacing off, the shaper dropped 2,528 datagrams with up to 140 kB queued, the
writer resent 5,047, and the small stream's p99 was 108.3 ms (1,498 of 1,500 received); on, 0 dropped, nothing queued,
no resend, p99 0.21 ms (1,500 of 1,500); every large sample delivered in both. The control - the small stream alone -
p99 0.44 ms off, 0.16 ms on: the 1 ms batch tick's phase against the publish period, which differs run to run (`-run3`,
PASS: control 0.21 ms off, 0.60 ms on; off 2,496 dropped, p99 108.3 ms; on 0, p99 0.68 ms). Again on e81c9ddf before its
rebase (`-run4`, PASS): off 2,505 dropped, 141 kB queued, p99 108.3 ms; on 0, 0 B, p99 0.29 ms; control 0.28 / 0.65 ms.

**The poll loop.** One thread at a time calls `tt_Context_poll(ctx, timeout)`; a second poller gets `tt_RET_BUSY`.

| rule | detail |
|---|---|
| `timeout = 0` | one non-blocking pass; a high-rate publisher calls it between sends |
| `timeout < 0` | wait for the next scheduler entry, a datagram or `tt_Context_interrupt()`; nothing scheduled = wait forever |
| the wait | `epoll_pwait2()` over both sockets, an `eventfd`, the segment bell and a deadline `timerfd`; `ppoll()` fallback (relative timeout) |
| **a wait for a scheduler entry ends at its deadline** | over `TT_RX_TIMER_LONG_NS`: the slack-free `timerfd` at the absolute deadline; shorter: the thread's timer slack is lowered to `TT_RX_TIMER_SLACK_NS` |
| receive check | due entries run back to back until `poll.rx_check_ns` (default `poll.receive_timeout`) has passed since the poll last looked at its socket - a check or a wait, kept across calls (`rx_looked_ns`) - and an entry has run since; then one non-blocking peek, so ACKNACKs are not starved (section 10, "Counts made times") |

**Threading (concurrency).** `tt_THREAD_SAFE=1`: any `tt_*` call from any thread. One re-entrant state lock per
context; callbacks run inside it and may call core. Nothing is held while the poll waits; the lock is taken per
datagram (or per `tt_RX_LOCK_CHUNK`) and per scheduler entry. Timers from other threads go through a lock-free inbox
and wake the poll if earlier. `tt_Context_lock()` gives consistent compound reads.

**Receive path (Linux HAL).**

- `recvmmsg()` of up to `tt_RX_BATCH`; the two sockets alternate first refusal; the clock is read once per `tt_RX_CLOCK_REFRESH` datagrams.
- Both sockets `O_NONBLOCK`: the checksum is then made during the copy, not in a cold pass (`TT_RX_NONBLOCK`).
- **Lazy deadline timer:** after 8 data-ended waits in a row the deadline stays in the `timerfd` and the wait has no
  timeout (`TT_RX_LAZY_TIMER`, `TT_RX_LAZY_ADAPT`).
- **Wait ring** (`TT_RX_URING_WAIT`, default the build's `tt_RX_URING_WAIT`, 1): the wait set held as io_uring polls and
  the data socket's read as a recvmsg submitted with the wait - one `io_uring_enter()` for a datagram that wakes the
  reader, where epoll took two calls. The ring is `SINGLE_ISSUER | DEFER_TASKRUN`: the first waiter owns it, a thread
  whose waits read 2 data-socket datagrams while the owner reads none takes it over at its next wait (each move doubles
  that run; idle waits count for neither), and every other wait uses epoll. A recvmsg left in flight reads only inside
  its owner's next wait, which keeps it (same buffer) or cancels it first, so no datagram is lost or reordered across owners (`wr_check`). Linux 6.1; refused, the epoll path.
  Rig A/B (2026-10-22, base 6c355fa2, `rig_queue_rx_uring_wait.sh`): core gate v2 PASS (0 CPU/latency WORSE; user
  instructions +2% to +6% on 16 of 88 rows, listed); rmw BEST_EFFORT cross-host, 5 reps of 100 round trips, the pong's
  tap to receive return p50 -2.59 us (14.9-16.7 against 17.9-18.6 us epoll, libc builds), wire control equal, round trip
  not slower; a two-thread executor's round trip not slower.
- **io_uring receive hint** (`tt_HAL_RX_HINT`): a busy loop reads a completion queue instead of an empty `recvmmsg()`.
  AUTO (0): used if allowed, else one warning (see "Containers: allowing io_uring"); READ (1): compiled out; URING (2):
  required, else `tt_RET_UNSUPPORTED`.

**Receive path (FreeRTOS HAL).** lwIP netconn (`tt_HAL_FREERTOS_NETCONN`). Netconn callbacks count arrivals
(`RCVPLUS`/`RCVMINUS`) and give a semaphore; the hint is "no" only when both counts are 0 (queued before counted, so
none is missed). `tt_receive()` waits on the semaphore, which `tt_wake_signal()` also gives.

**Time.** Two clocks, so a date step moves no deadline.

| HAL call | Linux / FreeRTOS | used for |
|---|---|---|
| `tt_get_ns()` | `CLOCK_MONOTONIC` / CLINT | every deadline and duration |
| `tt_get_wall_ns()` | `CLOCK_REALTIME` / same counter (or SNTP) | DATA timestamp, source timestamp, per-launch id draws |

Dates are the monotonic reading plus `wall_offset_ns`, re-read every second. A publish reads one clock, and the first publish of a scheduler
entry none: it takes the reading the poll ran the entry at, so its stamp is early by the entry's own work before it, as
a received sample's is by the callbacks before it. The 32-bit
stamp is rebuilt within a 71.6-minute span, so clocks must agree within +-35.8 min. rmw_tickle's lifespan takes a
sample's age once on arrival, then counts on the monotonic clock.

## 3. Wire format (`tt_VERSION` 14)

**Transport.** Two sockets per context: the **well-known socket** (wildcard, `_tt_CONTEXT_PORT` 8282, + ROS domain id)
receives broadcasts; the **data socket** (own address, ephemeral port) sends everything and receives unicast. A peer's
address is its datagrams' source. Broadcast goes to `_tt_CONTEXT_BROADCAST` (set the link's directed broadcast);
discovery is broadcast, never multicast (the user's decision). Up to `tt_MAX_LINK_COUNT` links. A datagram is at most
`tt_MAX_BUFFER_LENGTH` (1472: no IP fragmentation except as section 8 says).

**Datagram layout.**

```
classic: tt_Header        magic[2] "KT"/"TK" | version | source
         tt_SubmessageHeader  type | receiver | length (bytes, header included)
         body ...         (repeat, 4-byte aligned)
single:  tt_SingleHeader  marker 'k'/'t' | version | source | type
         body ...         (to the end of the datagram)
```

Native byte order; the magic tells the receiver whether to swap. Another `tt_VERSION` is dropped and logged once per
source. `source` is the context id (1-254); `receiver` an id or `tt_SUBMESSAGE_ID_ALL` (0xff). Padding is zeroed.

**Submessages.**

| type | name | body header | purpose |
|---:|---|---|---|
| 1, 7 | *retired* (UPDATE, UPDATE_PART) | - | never reused |
| 2 | `DATA` | `tt_DataHeader`: endpoint_id, seq_no, timestamp (u32 us), entity_id - 16 B | one sample in one datagram |
| 3 | `ACKNACK` | endpoint_id, entity_id, sender_entity_id, seq_no, bitmap_words, reserved (u16: a packet train's arrival span in 8 us units, 0 = none; below), bitmap[] - 20 + 8/word B | reader's cumulative ack + missing bitmap |
| 4 | `CALLREQUEST` | endpoint_id, seq_no (u16), retry, client_tag - 8 B | service request; client_tag: which Client of its context (0 = untold) |
| 5 | `CALLRESPONSE` | endpoint_id, seq_no, retry, return_code - 8 B | service response |
| 6 | `HEARTBEAT` | endpoint_id, first_available_seq_no, last_seq_no, entity_id, flags, summary_interval (2 B), summary_miss_threshold - 20 B | writer's range; `tt_HEARTBEAT_FLAG_LIVELINESS` = manual liveliness assertion; `tt_HEARTBEAT_FLAG_TRAIN` (bit 2) = the first K datagrams of a large sample just went back to back, `last_seq_no` is the last of them, FINAL clear (below); the last 3 B are the sender's discovery timing on a summary (section 5), zero elsewhere |
| 8 | `FRAG_FIRST` | `tt_DataHeader` + frag_count (u8) - 17 B | first fragment of a sample |
| 9 | `FRAG_CONT` | entity_id, seq_no, frag_index, frag_count (u8) - 10 B | later fragments |
| 10 | `SHM_DATA` | - | reserved for good; nothing produces it; refused from a socket |
| 11, 12 | `FRAG_FIRST_L`, `FRAG_CONT_L` | as 8 and 9 with u16 index and count - 18 B, 12 B | large samples (section 8) |
| 13 | `LARGE_REF` | `tt_DataHeader`, incarnation, generation, cdr_len, chunk, frag_count - 32 B | same-host large sample by reference; segment only (section 8, "Step B") |
| 14 | `FRAG_RUN_L` | `tt_DataHeader`, frag_index, frag_count, run_count (u16), 2 B zero - 24 B | hybrid run, large geometry (section 8) |
| 15 | `FRAG_RUN` | `tt_DataHeader`, frag_index, frag_count, run_count (u8), 1 B zero - 20 B | hybrid run, 8/9 geometry |

**Announce** (a DATA or FRAG_FIRST/FRAG_CONT of the discovery endpoint, section 5): `tt_AnnounceHeader` - entity_count
(u8), ip_reassembly_max, loss_p, `marks` (u16: the announce's tag in the low byte, the tag it answers in the high one;
0 = none) - 7 B; then per endpoint or node a `tt_UpdateEntity` record and two strings
(type, name):

| offset | field | bytes | meaning |
|---:|---|---:|---|
| 0 | endpoint_id | 4 | as DATA's |
| 4 | entity_id | 4 | the instance |
| 8 | kind | 1 | `tt_KIND_*`; node index bits 4-7 in spare bits (v11) |
| 9 | qos | 1 | RELIABLE, DURABLE, MANUAL liveliness, KEEP_ALL; node index bits 0-3 |
| 10 | tracking_words | 2 | a Subscriber's ACK window, 0 = default |
| 12 | deadline_duration_ns | 8 | 0 = infinite |
| 20 | liveliness_lease_duration_ns | 8 | 0 = infinite |
| 28 | lifespan_duration_ns | 8 | v14; 0 = infinite. A writer's is applied by its readers (section 9) |
| 36 | history_depth | 4 | v14; the depth `tt_*_get_actual_qos()` reports. Graph only |

40 B a record (28 before v14); each string is `u16 length` (with the NUL) + bytes, unpadded. KEEP_ALL is a RELIABLE
writer's blocking promise, which its readers act on; since v14 a Subscriber's or a BEST_EFFORT writer's KEEP_ALL history
sets it too, for the graph. A 1,472 B datagram holds ~13 endpoints with 63 B of names (15 at v13).

**Identifiers.** `endpoint_id`: FNV-1a hash of the type and endpoint names. `entity_id`: one endpoint instance;
(source, entity_id) names a writer. `seq_no`: per writer and **per datagram**, compared modulo 2^32. `timestamp`: low
32 bits of the sender's date in us. A lone sample costs 20 B of framing (24 B with rmw's psn).

**Payload encoding (TickLE CDR-4, the interface serialization).** Not OMG CDR. Native byte order; primitives aligned to
`min(size, 4)` (so batched payloads stay aligned); variable arrays `u16 count` + elements; nested messages inline.
**Strings:** `u16 length` (with the NUL) + bytes + pad to 4; decoded strings alias the receive buffer, valid only in the
callback. Structs use `#pragma pack(push, 4)`, so fixed-size messages decode in place. rmw writes a sequence count of
65,535 or more as 0xFFFF plus a uint32.

**Versions:** 5 wider ACKNACK bitmap; 6 per-subscriber ack identity; 7 discovery as DATA; 8 summary + pulled list;
9 liveliness flag; 10 32-bit timestamp, rmw psn, single header; 11 nodes announced; 12 types 11/12; 13 runs (14/15),
`ip_reassembly_max` and `loss_p` in the announce; 14 lifespan and history depth in each announce record (+12 B), the
KEEP_ALL bit on Subscribers (QoS D1, D8, D9: announce only, nothing per sample). `LARGE_REF` never crosses the network.
Mixed versions refuse each other's every datagram (`tests/version_mix.sh`).

**Reserved bytes given a meaning, without a version** (the user's decision, 2026-10-22, network-profiles item C). The
rule above has one documented exception: a field that was reserved - written zero by every build and read by none, on
every receive path, Linux and FreeRTOS alike (both run the same `process_heartbeat()`) - may be defined so that zero
keeps the old meaning. An old peer then sends zero, which a new one reads as before, and ignores what a new one sends;
the two interoperate and a default context's bytes do not change, so the version stays. Used so far: the summary's
timing (section 5) in `tt_HeartbeatHeader`'s 3 reserved bytes; the precedent is `client_tag` (a zero pad byte until
2026-10-09). `tt_AnnounceHeader`'s 2 reserved bytes became `marks` on 2026-11-05 by the same rule: every announce carries a tag
(1-255, wrapping past 0), and a reply carries the tag of the announce it answers, so the sender times that announce's
round trip exactly (`tt_Context.announce_rtt_ns`) however many were outstanding. An older peer sends 0 and ignores what it
reads, so nothing is timed with it and nothing else changes. Not byte-identical to the parent's for a default context:
the wire identity tests mask these two bytes and compare the rest.

The same rule gives the **packet train** (2.2.0, `rate_control = tt_RATE_CONTROL_ADAPTIVE`, experiments/adaptive_pacing/DESIGN.md sections 27 and 28):
`tt_AckNackHeader.reserved`, written 0 by every build and read by none (`tickle.c` writes it at its two encoders and no receive path reads it; checked
for v2.1.0 and the 2.2.0 head by `tests/compat_train.sh`), carries the arrival span of a train in 8 us units, and bit 2 of `tt_HeartbeatHeader.flags`,
which receivers test only for FINAL and LIVELINESS, marks the HEARTBEAT that closes it. A writer sends a train, and reads `reserved`, only on an ADAPTIVE
link and only while it has a train outstanding to that reader; a reader writes a nonzero `reserved` only in the ACKNACK that answers a TRAIN HEARTBEAT whose
train it stamped whole and in order. A context that is not ADAPTIVE sends today's bytes, byte for byte, and an older peer on either side answers or ignores
as it always did.

## 4. Sending: flush, batching and unicast peers

| rule | detail |
|---|---|
| RPC flushes at once | a caller is waiting |
| publish flushes at once by default | `pub->batch = true` coalesces until the `tt_CONTEXT_TX_INTERVAL` tick |
| shared datagrams are small | a batch or announce never exceeds `tt_CONTROL_MAX_LENGTH`, so any core build can receive it, nor the smallest link MTU (section 2, "Link profiles") |
| **unicast to a few, broadcast to the rest** | per-endpoint `peers[]` (`tt_MAX_PEER_COUNT`); more than `tt_UNICAST_PEER_THRESHOLD` peers, or a full table, means broadcast. A Server answers unicast; a Client with no known Server broadcasts |
| **a Publisher with no matched reader sends nothing** (the user, 2026-10-15) | BEST_EFFORT drops (`tx_unmatched_dropped`); RELIABLE/durable keep it in history (`tx_unmatched_kept`). Matched by announce or, for RELIABLE, by ACKNACK. Covers every send path and unprompted HEARTBEAT; not local delivery, discovery or ACKNACK answers. Wait for `tt_Publisher_matched_count()` to keep first samples |
| one system call | datagrams ready together go in one `tt_send_batch()` (`sendmmsg()`) |
| **batched broadcast-only content leaves as broadcast** | a batched announce or summary goes out first, on its own, where its flush tick would send it, before an unbatched publish, a call, every reliable HEARTBEAT and a solicitation sent to peers (`flush_pending_before_unicast()`, `heartbeat_unicast_count()`, `tt_Publisher_request_ack()`). Not yet before a retransmission or an initial/eviction HEARTBEAT to one reader, which carry it to their peers alone (rare: RESULTS `LRF`); a reader's ACKNACK rides it broadcast, confined by its receiver field |

**Large-sample resend order** (2026-10-23, RESULTS `LRF` item (a); `tt_LARGE_SAMPLES` only). A reader names every
unit still missing at each request; on a path that queues, the repair of a unit it names may still be on its way, and
resending each named unit each time made the repairs the queue. So a large-sample unit already resent to a reader's
context goes again only when that reader has shown the resend lost:

| condition | how the writer knows it, from one ACKNACK |
|---|---|
| **it received something sent after that resend** (RACK's order rule) | each resend, and each large sample's first send, takes the context's next `repair_serial`. Shown received: units below the watermark (the resends it passed; the sample of the unit just below it) and units it leaves out between its lowest request and its highest request or known unit - every bitmap word but the last lies below the highest unit it knows of (a pending resend's own serial; the sample of the highest other one). On a path that keeps order, the resend would have arrived first |
| **or a repair timeout passed with nothing shown** (the tail) | RACK-TLP's probe timeout, 2 x srtt (RFC 8985 7.2), srtt over this reader's own repairs: resend to the ACKNACK whose watermark passed it, units resent once and never left out (Karn; RESULTS `TVS`). Before the first sample: how long the reader took to ask for the unit after its sample began to go. **Counted from the resend or from the reader's last progress, whichever is later** (RESULTS `EWS`): progress is an ACKNACK showing a later large send received than any before it. **Doubled for each resend of the unit in a row with no progress between, at most x64** (RESULTS `EWF`); progress since the resend clears it |

Otherwise the request goes unanswered (`resend_held`) and the reader asks again. A unit never resent to that reader
is answered at once, as before; with nothing pending in the context nothing is read.

**The tail: RACK's time rule** (2026-10-24, branch ab/large-resend-order-tail). Instrumented first (RSTATS `lro`,
PC netns ge1b1, 2 reps of 900 samples): 12 and 14 held units a rep were released by the timeout, 8 and 12 of them with
nothing at all sent after their resend; each had been asked for again within a fraction of a millisecond of its
resend and then waited 4-16 ms more, the timeout itself (2 x srtt = 4-16 ms: most repairs queue behind a sample's
8 ms burst, so srtt is a drain-length round trip). 12-14 late samples of 900 are the rep's p99 (16.0, 19.7 ms). A
third condition, RFC 8985 6.2's time rule, now answers such a request:

| condition | measured quantity |
|---|---|
| **or the reader still names it, asking later than RACK.rtt + reo_wnd after its resend** | RACK.rtt: the round trip of this reader's most recently resent repair shown arrived (Karn: one resend), so it follows the path's queue now - short after a drain, long during one - where srtt averages over both. reo_wnd: a quarter of the least such round trip seen (RFC 8985 6.2's min_RTT / 4) |

It answers a unit's first resend only (`resends` 1): a copy it sends early, into a queue longer than RACK.rtt said,
costs that one datagram, and the unit then waits for the order rule or the timeout as before - a unit goes at most
twice before a timeout, so no storm can grow from it. No wire change; 12 B more in each ack entry (rack serial,
RACK.rtt, min). **Falsified by:** the queued-path sim (`test_large_sample`) resending more than its samples carry at
any seed, or the 40 ms tail case more than twice per tail; the netns A/B (PHASE=order) storming at ge0.1b1 or ge1b1,
or ge1b1's median rep p99 not lower than the base's by more than the control's band; the instrument's timeout
releases at ge1b1 not falling.

- **No fixed time.** The order is a counter; the timeout is measured on the path it guards, like the reader's retry
  interval (section 6). Each estimate errs one way: a sample's first send bounds when its units went from below, so
  "sent after" is never claimed for a copy that went earlier. What a skipping ACKNACK leaves out may still be on its way (a reader
  leaves out repairs it reckons in flight); read as received, it ends a hold early - one resend, as before the rule.
  **It is never timed into the timeout's srtt** (2026-10-25, RESULTS `TVS`): such an ACKNACK can have gone before the
  resend could reach the reader, and a run of those microsecond samples took srtt from ~40 ms to under 128 us on the
  PC's tv arm; the timeout then released every held unit at every request and the resends filled netem's queue
  (525,319 resent in a 30 s rep). The left-out unit's slot stays, marked untimed, until the watermark passes it; its
  round trip still goes to RACK's, whose rule releases a unit's first resend only.
- **The timeout waits while the reader progresses** (2026-10-26, RESULTS `EWS`). On ETHERNET's amp cell a reader
  whose receive drain overran asked for a whole sample (722 units) at once; the loaded link took ~9.5 ms to carry the
  resend batch, longer than the 1.5-3.3 ms timeout, and every ACKNACK read meanwhile released every unit it named
  again. Every unit then went twice, Karn took no sample, the timeout could not grow, and the copies filled netem's
  queue (30 of 2,400 census reps; up to 5.7 M resent in one). While each ACKNACK still shows sends received that went
  before a resend, the resend is queued behind them on a path that keeps order, not lost; so the timeout runs from the
  reader's last progress if that came after the resend. A stalled path - the rest of a burst dropped at a full socket
  - shows none, and the timeout runs as before. Considered and not taken: a per-unit back-off (RFC 6298 5.5, x2 a
  resend, at most x64). It broke the forced loop as well, but in the sim it slowed a socket-dropping reader's repairs
  from 2 s to 8 s and drew a "still waiting" warning; one Karn sample per ACKNACK and srtt + 4 x rttvar change the
  steady-state timeout of every rep, which the storm did not need. 8 B more in each ack entry (progress serial, time).
  **Measured** (RESULTS `EWF`): the forced, pinned loop 0 of 20 against main's 10 of 20; no registered cell WORSE.
  **Not covered:** a stall in which the reader shows no progress at all - one rep where every bench on the PC
  stormed at once - still loops through the plain timeout (8.5 M resent). Hence the next item.
- **The timeout backs off while the reader shows nothing** (2026-10-27, RESULTS `EWF`). A reader that stops reading
  while a whole sample's resend is pending shows no progress, and its ACKNACKs keep naming the sample: each timeout
  released every unit again into a socket nobody read. RFC 6298 5.5's back-off, per unit and only in a stall: x2 for
  each resend of the unit after an ACKNACK showing no progress since its last, at most x64; any progress since a
  resend clears it, so a reader that drops part of each burst at its socket - its repairs keep arriving - is repaired
  at the plain timeout, as before (the per-unit back-off kept through progress, EWS's candidate F, slowed it from 2 s
  to 8 s). Sim (`test_a_stalled_reader_does_not_storm`): 80 ms stalls on a 1.5 ms timeout sent each unit 30 times,
  now 6. **Measured** (RESULTS `EWB`): a forced 100 ms reader stall, STORM in 2 of 20 reps against G's 14 of 20; LAND
  no by the rules on one R4 row (one rep of 8 delivered 129 of 150). 3 bits in each slot (`stalls`); the slot stays 24 B. Judging an ACKNACK by when it arrived (EWS item 4) was
  not taken: the HALs give no receive time, and a stalled reader's ACKNACKs arrive on time anyway.
- **State.** Per context `tt_LARGE_REPAIR_SLOTS` (the widest reader window, 8,192) slots of 24 B - seq_no, Publisher,
  reader context, serial, time, seed, resends, left-out and untimed marks, stall count - 192 KiB, indexed by seq_no; a slot another unit took makes that unit
  resend at its next request, as before. 8 B in each large record and each ack entry (256 B a Publisher). **FreeRTOS
  RV32: nothing** - large samples compile out there (section 8, "scope"). Send-call marks, to show a resend lost by a
  later part of the same sample, were built and taken out: every `test_large_sample` case read the same without them.
- **Wire: none.** Without loss no unit is named, so nothing changes: the default context's bytes are the parent's.
- **Falsified by:** the queued-path sim (`test_large_sample`) still resending more units than its samples carry, at any
  of its seeds, while the parent's control does; the netns A/B (`large_repair_followups_netns.sh`, PROFILE=ethernet
  and wifi) showing no fewer resends or duplicates in the storm cells, or worse delivery or p99 latency than the
  parent outside the control's spread; or any wire difference in a lossless run.
- **Measured** (RESULTS `LRO`): no storm in the sim at any seed or in 12 netns reps (the parent: 3 of 11 at 0.1%);
  WIFI NOT WORSE. The cost: a lost repair that is the last of its burst has nothing after it to show it lost and
  waits the timeout - ETHERNET 1% loss median rep p99 11.0 -> 17.2 ms. With RACK's time rule (RESULTS `LRT`):
  19.6 -> 14.1 ms against the order's 11.3 parent in the same run, two thirds of the cost back, no storm; 0.1% loss
  10.6 -> 11.0 ms, a COST as registered. The rest is RACK.rtt itself: a drain-length round trip, 1-4 ms after the
  reader's request.
- **Small reliable DATA** keeps its count-then-interval suppression (section 6): a sample of at most 45 datagrams does
  not build a queue-deep burst, and `LRF` measured no storm there. The same rule fits it if one is ever measured.

**UDP offload (Linux).** On by default (the user, 2026-10-12); `TT_UDP_OFFLOAD=0` turns it off; needs `tt_LARGE_SAMPLES`.

- **Send, `UDP_SEGMENT`:** a run of a large sample's MTU fragments (types 11/12) to one destination goes as one
  message of at most 64 datagrams / 65507 B. Not for runs of two (costs more).
- **Receive, `UDP_GRO`:** where the buffer is 65507 B, one read may return a run, handed to core a datagram at a time in
  place. On from a large fragment until 128 reads without one; off only when both queues are empty; off for good on
  refusal or `EIO`.
- Never for hybrid runs (IP fragments bypass GRO) or a lone MTU tail.

## 5. Discovery

Ordinary traffic on a built-in endpoint (`tt_DISCOVERY_ENDPOINT_ID` 0, `tt_DISCOVERY_ENTITY_ID` all ones). Steady state:
one ~28-byte summary per node per second.

| role | submessage | addressed | contents |
|---|---|---|---|
| summary, every `tt_CONTEXT_UPDATE_INTERVAL` or a sixth of the shortest own lease | HEARTBEAT | broadcast | the context's **generation**, and its update interval and miss threshold |
| request for the list | ACKNACK | unicast to the summary's sender | the generation wanted |
| the list (announce) | DATA, or FRAG_FIRST + FRAG_CONT | unicast to the requester | `tt_AnnounceHeader` + `tt_UpdateEntity` records |
| a change | the list | broadcast, after `tt_CONTEXT_TX_INTERVAL` of quiet | the new generation |

- The generation changes exactly when the endpoint list does, and across restarts. A known generation is liveliness only.
- **The summary carries the sender's timing** (2026-10-22): `summary_interval`, 2 bytes, most significant first - 0 = the
  default, else 3 bits of unit (1, 10, 100 us, 1, 10, 100 ms, 1 s, 100 s) and a 13-bit count, rounded up, so a step is
  at most 1.2% of the value and never shortens it, up to a day - and `summary_miss_threshold`, 1 byte, 0 = the default.
  A receiver judges that sender's silence by them, (2 x threshold + 1) x interval / 2, from every summary; until the
  first one, and again after the sender is presumed dead, by its own. So contexts on different intervals (a T1S or
  Wi-Fi profile beside Ethernet) do not presume each other dead. Default contexts send zeros: their bytes are the
  parent's (`tests/wire_identity_discovery_timing.sh`). A peer built before the change sends zeros, judged as the
  default, and judges by its own as it always did. Two contexts at 1 s and 4 s over a veth pair for 30 s: no death
  either way; with the receiver's use of the value removed, the 1 s side presumed the 4 s side dead 7 times, 3.5 s
  after each summary (`examples/perf_hil/experiments/discovery_interval_netns.sh`, x86 PC, 2026-10-22). Off the hot
  path: user instructions per sample on the PC, p1 p3 t1, 3 reps, against 6c355fa2 with a placement control, every
  row EQUAL (client -0.01%, -0.01%, +0.00%; `initoptions_insn_pc.sh`).
- An unknown generation draws a request, retried after RTT + `tt_CONTEXT_TX_INTERVAL` (seed `tt_DISCOVERY_REQUEST_RETRY`),
  up to `tt_DISCOVERY_REQUEST_ATTEMPTS`, in `tt_DISCOVERY_PENDING_REQUESTS` slots.
- Up to `tt_UNICAST_PEER_THRESHOLD` requests per tick are answered unicast, more by one broadcast.
- **A reply never waits for room:** with a full send buffer (a large sample draining) the announce reply and the list
  answer are skipped and counted (`discovery_replies_skipped`); the peer asks again.
- **A large list is fragmented at entity boundaries**, each part applied on arrival (no reassembly memory), at most
  `tt_UPDATE_MAX_PARTS`; a context needing more is invisible.
- **Nodes are announced** (v11) as `tt_KIND_NODE` entries; every entry carries its node index in spare bits of `kind`/`qos`.
- **The discovery table** (`tt_MAX_DISCOVERED_ENTITIES`, 568 B an entry; indexed above 64) feeds RxO, leases and the
  rmw graph. RxO **fails open** for an entity with no room: size it to what a context will see (`entities_dropped`).
- **Discovery range** (`tt_DISCOVERY_OPTIONS`): `SUBNET`, `LOCALHOST`, `OFF`, static `peer` links. Same-host discovery
  stays UDP on Linux and FreeRTOS (the user, 2026-10-09).

## 6. Reliability

As DDS/RTPS: the writer keeps what it sent, the reader NACKs gaps, the writer resends. Repair is per datagram. Timers
are measured, not fixed.

**Writer side.**

| rule | detail |
|---|---|
| history | caller-owned `reliable_cache` (index + arena), one record per datagram; `capacity`/`arena_size` are its RESOURCE_LIMITS; `sample_depth` makes KEEP_LAST count samples |
| no resend cap | the first `tt_RELIABLE_RETRY` resends answer at once, then at most once per retry interval (nack suppression); a large sample's units follow the resend order instead (section 4) |
| evicted seq_no | answered with a HEARTBEAT carrying the real `first_available_seq_no` |
| repairs go to the asker alone | matched or not; an ACKNACK matches a reader only to a writer with history (`claim_from_acknack()`) |
| ack state per remote reader | `tt_MAX_ACK_ENTRIES` entries (24 B, + 40 B hybrid); the next reader is not matched (logged) |

**Reader side.**

| rule | detail |
|---|---|
| window | received bitmap per writer proxy, `tt_RELIABLE_BITMAP_BITS`, attachable up to `_MAX_BITS`; out-of-order datagrams wait in a caller reorder buffer; delivery in order |
| NACK | at once on a gap; repeated on the retry timer |
| retry interval | `srtt + max(G, 4 x rttvar)` (RFC 6298 over request-to-recovery), at most `tt_RELIABLE_RETRY_MAX_SRTT_MULTIPLE` x max(srtt, G); `tt_RELIABLE_RETRY_INTERVAL` non-zero fixes it |
| **G, measured timer lateness** | how late retry-timer waits return past deadline, RFC 6298 gains, `G = mean + 4 x deviation`, floored at timer resolution; `tt_RELIABLE_RETRY_GRANULARITY` non-zero fixes it |
| a busy writer is not the path | `recovery_srtt_ns` (Karn-like) apart from `sending_srtt_ns`; during a send, ask only what a repair could have answered |
| no give-up on a count | a gap ends on arrival, on HEARTBEAT eviction (`gap_evicted`) or with the writer; window overflow jumps (`gap_abandoned`) |
| back-off | only from a writer gone quiet: after the plain retries, doubling up to 2^`tt_RELIABLE_RETRY_BACKOFF_SHIFT`; KEEP_ALL keeps the plain interval |
| stuck warning | every `tt_RELIABLE_STUCK_WARN_INTERVAL` |

**KEEP_ALL flow control.** Never evicts unacknowledged data: the write returns `tt_RET_WOULD_BLOCK` (nothing sent) and
`writable_callback` says when to retry. Bound: `min(cache depth, narrowest announced reader window)`.

**ACK solicitation.** Readers ACK only on gaps, so a KEEP_ALL writer sends a non-FINAL HEARTBEAT at half the bound and
each further half, one in flight; a refused write solicits and `keep_all_resolicit()` repeats every retry interval.
Others opt in (`ack_solicit_watermark_pct`, `ack_solicit_period_ns`).

**Idle HEARTBEAT** (the user, 2026-10-16; `tt_IDLE_HEARTBEAT_PERIOD`). While a matched RELIABLE reader has not
acknowledged everything and nothing told it everything for P, send a non-FINAL HEARTBEAT, and every P after. One
scheduler entry per writer, postponed by a publish past P/2, so a burst's last sample gets its HEARTBEAT P/2 to P
later. Silent with nothing unacknowledged, no matched reader, or BEST_EFFORT readers. P is floored at 4 retry intervals.

## 7. Services (RPC)

| rule | detail |
|---|---|
| calls per Client | up to `tt_CLIENT_MAX_OUTSTANDING` (the user, 2026-10-16), each in its own slot, answered in any order; call N + 1 gets `tt_RET_ILLEGAL_STATUS` |
| seq_nos | from the context's one counter; each Client of a service has its own `client_tag` (1..255) |
| retry | `call_retry_interval` if set; else first wait `srtt + max(G, 4 x rttvar)`, doubling, each at most `tt_CALL_RETRY_MAX_SRTT_MULTIPLE` x max(srtt, G), and after the last send that ceiling; seed `tt_CALL_RETRY_INTERVAL`; G is twice the reliable one (`tt_CALL_RETRY_GRANULARITY` fixes it). srtt/rttvar sample only calls never resent (Karn); a resent call's doublings carry to the next call's first wait until a clean answer (`tt_CALL_BACKOFF_MAX`) |
| give-up | after `2^(count+1) - 1` first waits, never later than `(count + 1) x tt_CALL_DEADLINE_PER_SEND`; a timeout doubles srtt once |
| BEST_EFFORT Client (D6) | sends each request once; a lost call ends with `tt_CALL_TIMEOUT` at the RELIABLE give-up, so a late answer still lands. Decided in `call_retry()`: the call path compiles unchanged. `tt_Client_end_oldest_call()` frees a slot for the next call |
| response cache | `tt_MAX_SERVER_CACHE_COUNT` slots keyed by (source, `client_tag`, seq_no): a retry never runs the callback twice. Kept by a BEST_EFFORT Server too: the retries come from RELIABLE clients |
| call window | a Server keeps `tt_CLIENT_CALL_WINDOW` (2 x outstanding) answers per Client; a Client makes no call while one is that many calls old; both ends must agree |
| answer lifetime | the longer of the client's horizon (auto: its deadline + one `tt_CALL_DEADLINE_PER_SEND`, 1.25 s; explicit: `(count + 1) x call_retry_interval`) and `tt_SERVER_CACHE_GAP_MULTIPLE` x its longest response-to-retry gap; dropped for a new incarnation; with every slot live, a new request is turned away before its callback (its client retries) unless its Client holds a full window of its own; a deferred answer still evicts the oldest-sent |
| launch identity | a request's source port (no wire field): every send leaves the data port, bound afresh per launch, and a same-host record carries it. An answer kept for another port under the same context id is a predecessor's: it answers nothing and is not the new launch's own; port 0 is unknown and keeps the old rule. A launch's first seq_no is drawn with its entity_id base, so a predecessor's late answer rarely names one of its calls. Limits: Linux may hand a restart its old port (about 1 in 28,000); on FreeRTOS lwIP's first port comes from `LWIP_RAND`, here the boot timer, so a board that boots in the same ticks rebinds its port (a TRNG there closes it); both still fall back to discovery and the farewell (2026-10-23) |
| deferred | `tt_CALL_DEFERRED`, then `tt_Server_send_response()` from any thread; reclaimed after `tt_SERVER_DEFERRED_RESPONSE_TIMEOUT` |
| turned away | `tt_CALL_IGNORED` keeps nothing; the retry asks again |
| size | never fragmented: bounded by `tt_MAX_BUFFER_LENGTH` |

**Sizing a server's kept answers** (the user, 2026-10-22). A smaller cache never runs a callback twice: a request that
finds every slot live for other calls is turned away before its callback, and its retry asks again. It only lowers
how many calls a server takes. With an answer kept L (1.25 s on the auto path), N slots take N / L calls/s summed over
Clients that hold fewer than `tt_CLIENT_CALL_WINDOW` (8) answers each, and any rate from N / 8 Clients, since a server
keeps at most 8 per Client. Each slot must hold the CallResponse as sent, 4 + 8 bytes of headers plus the encoded
answer, rounded to 8; an answer larger than its slot is sent and not kept, and its retry runs the callback again.

| build | slots x entry | `struct tt_Server` (RV32) | takes |
|---|---|---|---|
| core default | 64 x 2,944 B | 191,672 B | 51 calls/s, or 8 Clients at any rate |
| FreeRTOS default | 16 x 2,944 B | 48,008 B | 12.8 calls/s, or 2 Clients at any rate |
| FreeRTOS examples (`set_bool`, `ping_pong`) | 8 x 24 B, caller storage | 576 B + 192 B | 6.4 calls/s, or 1 Client at any rate; they make 2 |

The struct sizes are `sizeof(struct tt_Server)` from riscv64-unknown-elf-gcc at `-march=rv32imac -mabi=ilp32`; since
2026-10-23 each slot also keeps its request's source port (+2 B a slot: 191,544, 47,976 and 560 B before).

A slower answer lifetime lowers the rate in proportion: an explicit `call_retry_interval` keeps answers `(count + 1) x`
it, and a server that has seen late retries keeps them `tt_SERVER_CACHE_GAP_MULTIPLE` x the gap (up to ~4 s on a lossy
auto path: 16 slots then take 4 calls/s). The client's default stays: its four slots must fit any request
(`tt_CLIENT_MAX_OUTSTANDING` must match the servers'), and they are 11.8 KB, not 188. The examples cut it too
(`max_request_bytes`, 64-96 B). `tests/test_service_small_cache.c` runs the examples' build: one Client at 2 and at 200
calls/s with answers lost, each call run once and none turned away; 3 Clients at 6 calls/s, none turned away; 4 at 8
calls/s, 32 of 160 calls turned away and timed out, none run twice; with 7 slots the 6 calls/s arm turns calls away
too, and with 16 the 8 calls/s arm does not, so the limit sits where the arithmetic puts it.

## 8. Fragmentation and large samples

TickLE splits, not IP, so fragments are repaired one at a time. Up to 65507 B: the small path. Larger: stage 2,
step B (same host) and the hybrid transport. Pre-registrations (L1-L4, B1-B2): section 16.

**Sizes:** `tt_MAX_BUFFER_LENGTH`, `tt_CONTROL_MAX_LENGTH`, `tt_MAX_SAMPLE_LENGTH`, `tt_FRAG_ENABLED`,
`tt_LARGE_SAMPLES` (section 15). At core defaults fragmentation compiles out and an oversized sample is refused.

**Small-path rules.**

| rule | detail |
|---|---|
| wire | fragments alone in their datagram, unpadded; all full but the last; fragment 0 is `tt_FRAG_FIRST_SHORTFALL` (7) bytes shorter, so no offset field; at most `tt_FRAG_MAX_COUNT` |
| **every datagram takes its own seq_no** (the user, 2026-09-26) | a k-fragment sample uses k seq_nos, named by its first; a lost fragment is resent alone; KEEP_LAST evicts whole samples; KEEP_ALL admits a sample only if all of it fits |
| sender | encode once in `tx_buffer`, one `sendmmsg()` |
| RELIABLE receiver | in-order fragments assemble in `frag_scratch` (`frag_fast_take()`); others go to the reorder buffer; never torn (`reorder_abandoned`) |
| BEST_EFFORT receiver, and RELIABLE with no reorder buffer | its own reassembly slot, then the node's pool: "Reassembly slots" below |

### Reassembly slots: one per Subscriber, the node pool as overflow

TL;DR (the user, 2026-10-27): a Subscriber's delivery depends only on its own QoS, the network and its own reading.
Every Subscriber that puts fragmented samples together in slots - BEST_EFFORT, or RELIABLE with
`tt_QOS_REORDER_NONE` - owns one slot in its caller storage. The node's `tt_FRAG_REASSEMBLY_SLOTS` (8) are shared
overflow. No wire change. A RELIABLE Subscriber with a reorder buffer is unchanged: its fragments wait in its buffer.

| rule | detail |
|---|---|
| key | (owner, source, entity, sample seq_no). Each local Subscriber of a writer puts the sample together in its own slot |
| cost of k local Subscribers of one writer | k copies of every fragment and k slots, against one shared copy before |
| claim order | 1 the slot it already holds for the sample (or a pool slot no Subscriber has taken holding it, which it takes over); 2 its own slot, free or spent; 3 a free pool slot; 4 the pool slot whose spent sample is oldest; 5 abandon the oldest unpinned reassembly it holds itself, own slot or pool; 6 abandon the oldest unpinned one in the pool held by another; 7 none: dropped (`frag_dropped`), a RELIABLE Subscriber asks again |
| spent | free, or a whole sample its owner has had: BEST_EFFORT on completion, RELIABLE once its watermark passed it |
| never taken | another Subscriber's own slot (no code path reaches it); a pinned slot: one holding a datagram its no-buffer RELIABLE owner recorded and has not been handed (`frag_slot_pinned()`, asked of the owner only) |
| BEST_EFFORT | a newer sample of the same writer takes the own slot; the older partial moves to a free or spent pool slot or to the place of its own oldest there, else is abandoned. Step 5 never gives up a newer sample for an older one. A fragment of a sample older than the last one delivered from that writer claims nothing |
| no-buffer RELIABLE | a sample ahead of the watermark takes a pool slot before the own slot: free or spent, else the oldest unpinned of any owner (the pool's age order, as on main); the own slot only when every pool slot is pinned. It is recorded ahead only in the pool, while 2 pool slots stay unpinned. Its own slot is pinned only by the sample its watermark is in, so the next watermark sample always has a slot it can count on. Without the step a sample ahead sat unrecorded in the spent own slot and was asked for again: runs 1 and 2 of the PC A/B lost RELIABLE samples at 4 streams, 5% (2026-10-27) |
| no Subscriber named yet | a continuation ahead of its FRAG_FIRST, from a writer no Subscriber tracks, goes to a pool slot with no owner. It never displaces an owned reassembly. The first Subscriber the FRAG_FIRST reaches takes it over; a second Subscriber of it misses that one sample (a writer's first sample only) |
| too large for the own slot | a bound the binding under-stated: the sample moves to a pool slot and completes there |
| storage | `tt_Subscriber_storage_size()` adds `ALIGN8(16 + cdr + 4)`: cdr = the type's bound, or `tt_MAX_SAMPLE_LENGTH` when unbounded or `max_encoded_size_estimated`; 0 when the largest sample goes whole on a `tt_LINK_MTU_MIN` link, and for a buffered RELIABLE Subscriber. Not touched at creation |
| rmw_tickle | sizes `max_encoded_size` by its reorder slot, so it marks it estimated when the type is unbounded or larger than one slot (the own slot then holds the largest sample). `RMW_TICKLE_KEEP_ALL_HEADROOM` + 1. Storage per subscription in the table below |
| destroy | its pool slots are freed with it |
| scope | the DATA_FRAG small path; stage 2's `tt_LARGE_ASSEMBLIES` are unchanged. One own slot per Subscriber: a Subscriber with several fragmenting writers shares it among them and relies on the pool for the rest |

**Memory: what the own slot adds per Subscriber**, measured (`test_storage_budget` prints the rmw rows,
`test_data_frag`'s `test_own_slot_storage_size` the core ones). Caller storage, untouched until a fragment lands:
virtual until the subscription receives a fragmented sample.

| build, type | BEST_EFFORT | RELIABLE, no reorder buffer | RELIABLE with a buffer |
|---|---|---|---|
| rmw_tickle (65,507 B), unbounded | +65,528 B | +65,528 B (rmw's shape for it) | - |
| rmw_tickle, bounded 30,000 B | +65,528 B (rmw passes a slot's size, marked estimated) | +65,528 B (by the rule; not rmw's shape) | +0 B (rmw's shape for it) |
| rmw_tickle, bounded 1,400 B | +1,432 B | +1,432 B (by the rule; not rmw's shape) | +0 B (rmw's shape for it) |
| rmw_tickle, bounded 76 B (whole on any link) | +0 B | +0 B | +0 B |
| core, `tt_MAX_SAMPLE_LENGTH` 16,000, unbounded | +16,024 B | +16,024 B | +0 B |
| core default (no fragmentation) | +0 B | +0 B | +0 B |

Plus `sizeof(struct tt_FragSlot)` header in every `struct tt_Subscriber` of a fragmenting build, and the node pool's 8
slot headers gain an owner, a pointer and a capacity; the pool's bytes are unchanged.

Measured in `tests/test_data_frag.c` (sim, 40 rounds of 3-datagram samples, shuffled per round), BEST_EFFORT samples
whole on the wire that were delivered, before -> after: beside 8 no-buffer RELIABLE streams at 5% loss 152/265 ->
all; 16 BEST_EFFORT Subscribers beside buffered RELIABLE ones, clean link, 154/640 -> 640/640. No-buffer RELIABLE,
16 streams at 5%: 16.87 -> 5.45 datagrams a sample, 4,201 -> 0 fragments dropped with every slot pinned.

### Stage 2: samples above 64 KB

User decisions: per-datagram seq_no at this size, wire types 11/12, 8 MiB default, ~11.3 MiB ceiling (2026-10-09).

| rule | detail |
|---|---|
| bounds | the reader window (8192 bits) must hold one sample: max 1,446 + 1,452 x 8,191 B (~11.3 MiB); rmw default 8 MiB (`RMW_TICKLE_MAX_SAMPLE_BYTES`) |
| wire (v12) | types 11/12 = 8/9 with u16 index/count (shortfall 6), used for **every sample above `tt_MAX_SAMPLE_LENGTH` and only those**; a node without stage 2 skips them (`frag_large_skipped`); different control sizes drop (`large.dropped`) |
| storage | caller callbacks `large_acquire`/`large_release` (`tt_Context_set_large_buffers()`); `NULL` = no room |
| publisher | encodes into its buffer and sends from it (two iovecs a datagram); **retains by reference** (`tt_LARGE_RETAINED`), released after the last fragment (BEST_EFFORT), all acks (VOLATILE) or KEEP_LAST eviction (DURABLE) |
| **Send cursor** | on `EAGAIN` the rest goes from the poll when the socket reports half free (`EPOLLOUT` on a dup), with `tt_LARGE_SEND_WRITABLE_FALLBACK_NS`; without that, a timer `tt_LARGE_SEND_RETRY_NS` doubling to `_MAX_NS`. On a paced link it also stops when the link's bucket is empty and resumes from the scheduler when a unit fits (section 2, "Send pacing") |
| a publish during a send | waits without seq_nos (`large_pending`); a newer one replaces it (`large.tail_abandoned`); KEEP_ALL gets `WOULD_BLOCK`; the sample in flight is never abandoned |
| **End-of-sample HEARTBEAT** | `tt_LARGE_END_HEARTBEAT`: non-FINAL after the last fragment, chased (one retry interval, doubling to 100 ms) while unacknowledged, with the match HEARTBEAT ahead of it while owed |
| **Subscriber** | the first fragment acquires `frag_count x 1452` B in one of `tt_LARGE_ASSEMBLIES`; each fragment copied to its offset; no buffer: RELIABLE leaves it unrecorded, BEST_EFFORT drops (`large_no_buffer`) |
| lending | `tt_LEND_LARGE`: the sample stays in its buffer while retained; blocks no ring |
| **Flow control** (KEEP_ALL) | a reader window smaller than one sample fails the publish with `tt_RET_TOO_LARGE`; rmw gives unbounded types the 8192-bit window (1 KiB per tracked writer) and at least two max samples of KEEP_ALL budget |
| scope | only with `tt_LARGE_SAMPLES` (rmw; not FreeRTOS); not services above 64 KB or a local durable backlog |

#### Step B: the same-host large path

The sample is encoded once into a chunk of a **Publisher-owned shared region**; each same-host reader gets one
`LARGE_REF` descriptor whose `seq_span` is the datagram count, so the seq space matches the socket path.

| rule | detail |
|---|---|
| region | `tt_Publisher_set_large_region(pub, chunks, chunk_bytes)`, at most `tt_LARGE_REGION_CHUNKS_MAX`; rmw: `min(depth, tt_LARGE_RETAINED) + tt_LARGE_REGION_SPARE` chunks (off with `RMW_TICKLE_LARGE_REGION=0`) |
| file | `/dev/shm/tickle-large-<ip>-<port>-<context id>-<entity id>`, made through the HAL with the owner's `flock()`, unlinked with its Publisher |
| layout | 64 B header (`TKLG`, version, owner, `incarnation`, geometry), 64 B per chunk (`generation`, `readers` bits), chunks |
| writer | takes the lowest free chunk (no record, `readers` 0), bumps `generation`; none free: evict KEEP_LAST, else fragments (`large_ref.region_full`); sets the reader's bit, then publishes the descriptor; full ring clears it |
| **dead reader** | when liveliness removes a peer, its bits are cleared; not before |
| reader | `LARGE_REF` only from the segment (`rx_shm_only_on_socket`); maps up to `tt_LARGE_PEER_REGIONS`; checks header, owner, incarnation, range, generation, its bit (`large_ref.ref_refused`); clears its bit when nothing references the chunk |
| compatibility | segment header bit `tt_SEGMENT_FEATURE_LARGE_REF`; readers without it get fragments; no version bump |
| accepted limits | an unmappable reader holds its bit until liveliness removes it; a durable backlog gets fragments |

### Encoding while sending

A large publish encodes each part just before the send call that carries it: one whole-sample copy leaves the latency
path; the wire is byte-identical.

- `tt_Topic.data_encode_range(data, payload, offset, len)` (`tt_DATA_ENCODE_RANGE`) writes a byte range of what
  `data_encode` writes. rmw offers it for serialized messages and `inplace_bytes` types.
- Each send call (up to `LARGE_BATCH`, 64 units) first encodes through its last byte; on `EAGAIN` the rest is encoded at
  once, so the record is whole when the publish returns.
- Encoded whole when it waits behind a send, goes by descriptor or is delivered locally. A failed encode drops the
  sample (`large.encode_failed`); nothing torn is delivered.

### Hybrid transport for multi-datagram samples

Per peer, the writer puts `n` MTU fragments (**units**) into one IP-fragmented datagram (a **run**), from the loss the
reader measures. The user lifted the IP-fragmentation park for this (2026-10-11), set the objective to wire bytes, and
required every input to be measured by TickLE. Scope: every sample over one datagram, types 8/9 and 11/12; each unit
keeps its seq_no. `n_max = min(45, peer's reassembly bytes / unit)`.

**The objective and the control law (the user, 2026-10-11).**

1. *Network only.* RELIABLE minimises `Cost(n) = (u + h / n) + (1 - q(n)) (u + h)`, `q(n) = (1 - p)^n`, `h` = 26 B
   (`n*` 45, 13, 4, 1 at `p` 0, 0.01%, 0.1%, 1%). BEST_EFFORT takes the largest allowed `n`.
2. *Only what TickLE measures.* The reader measures `p`, owns the cap, advertises both in the announce.
3. *The control law*, at the reader each announce interval: (a) on a collapse at `n_fail`, cap `max(1, round(0.7
   n_fail))`; (b) re-probe above it only on time (`2 tau`, doubling to `16 tau`), growing back to `n_fail - 1`; (c) scale
   `n_fail` when `R p` moves by `tt_HYBRID_SCALE_AT` for three ticks; (d) loss consistent with `(1 - p)^n` never moves
   the cap; (e) a path that drops IP fragments goes to `n = 1` at once.

| term | rule |
|---|---|
| **What the reader measures** | it rebuilds the writer's layout; a skipped unit is loss, a repair counts for nothing; whole lost samples come from seq_no jumps (at most 8). Per writer, in `tt_HYBRID_RX_WRITERS` (16) entries, the least recently active replaced: past that many writers at once a writer met anew at its tail has no gap behind it and its lost runs go uncounted (`rx_writer_evictions`); with 8 entries, 9 writers starved a BEST_EFFORT stream (2026-10-27). A whole body lost while the writer's layout is unknown (no run of it seen since the cap moved) counts as lost runs of `min(cap, body)`, rule (e)'s guess, so the collapse test sees a writer whose runs the reader host's reassembly refuses; a partial gap of unknown layout is one event in p only. Reordering is not loss: a first transmission (not addressed to the reader, so not a repair) that fills a counted gap takes back exactly what that gap counted - its run in p and both run windows, its MTU unit in p and `p_mtu`, a body's `body_lost` - for the last 8 gaps counted with no receiver drop (`reordered=` on the hybrid line); a window or estimate emptied since keeps what it has, and a halving can leave one event. Until 2026-11-03 a +-5 ms jitter link with no loss read p = 0.98 (netns T1 at dc45d3d9, arm s_j5, rel_large) and sent every large sample as MTU units. `p_mtu`: MTU-unit loss; `q(n)`: run survival; `R`: units/s; `D_s`: run datagrams/s per source |
| **Estimating p** | `p = (events + 1) / frames` (a lost run is one event on `n` frames); halves at `tt_HYBRID_WINDOW_FRAMES` |
| none seen | no event in `tt_HYBRID_NONE_SEEN_FRAMES` advertises `n_max`; until then a RELIABLE AUTO writer sends MTU units, one datagram a call |
| stale events (the user, 2026-10-15) | up to `tt_HYBRID_STALE_EVENTS` forgotten once `(1 + C / F)^k >= 1e4` or `C >= 9.21 / p_min` clean frames |
| **The collapse test** | over >= 16 runs: `z >= 3.09` against `L0` at `p_mtu`'s 99.9% bound, and `X >= 4`, `X >= 2 R L0` at the 95% bound (amended 2026-10-17); **clean** if `X <= R L0`; else gather up to 1,024 runs; `n_fail = max(2, min(n, ceil(n q / q0)))` |
| rule (e), reader | all runs of a sample lost (below 1e-6 by frame loss) and none through for `tau`: one unit, re-probe after `2 tau` |
| rule (e), writer | all runs first-NACKed but not the tail: MTU units for `tt_HYBRID_PATH_CLEAN_NS`, then one re-probe |
| `tau` | `min(tt_HYBRID_QUEUE_LIFETIME_NS, 65536 / D_s)`: reassembly lifetime, or the IP ID wrap |

**Settings** (not QoS; `tt_InitOptions.net`, section 2):

| setting | values | default |
|---|---|---|
| `large_fragmentation` | `tt_LARGE_FRAGMENTATION_AUTO`, `_MTU` (`n = 1`), `_IP` (`n = n_max`) | `AUTO` |
| `ip_reassembly_max` | largest datagram accepted from IP reassembly, advertised; 0 = none | Linux 65,507; FreeRTOS 0 |
| `reassembly_cap_off` | 1: advertise uncapped (forced arms) | 0 |
| publisher `large_fragmentation`, `ip_datagram_max` | override or inherit (0) | inherit |

`n = 1` for an undiscovered peer, a segment peer, every repair and backlog. rmw's forced-arm variables:
`RMW_TICKLE_LARGE_FRAGMENTATION`, `RMW_TICKLE_REASSEMBLY_CAP_OFF`, `RMW_TICKLE_RUN_UNITS`.

**Wire (v13).** Types 14/15 carry units concatenated; a lost run is repaired as MTU units. **The last unit always goes
alone** (runs only when `k >= 3`), so a reader sees its runs were lost. `loss_p`: 0 = none, else `(256 + m) / 2^(e + 9)`.
Unicast peers get their own `n`; broadcast the minimum.

#### Announcing p: when the writer's n would change (2026-10-24)

**TL;DR.** The reader re-announced `p` only when it moved by a factor of 2 (`loss_p`'s exponent). At 1% loss the
n = 1 / n = 2 boundary, `p(1 - p) = h / 2(u + h)`, is **p = 0.886%**, inside 1%'s band [0.781%, 1.5625%): whichever
side the estimate was on when it entered the band, the writer kept for the rest of the stream. Now the reader also
re-announces when `n*` at the measured `p` differs from `n*` at the announced one. No wire change.

- **Evidence.** Rig, Array1m 30 Hz RELIABLE 1% (LRF, LRO, LRT, HMR: 93 reps over 4 builds): 41 switched from n = 1
  to n = 2 once, at the first tail or an announce tick, and never back, while their readers measured 0.94-1.05%
  (n* = 1); within a mode CPU and p99 were equal across builds (HMR IP-run sub/pub ~5.4/4.4 ms/MB, MTU ~4.6/3.45).
  Netns (announce trace):
  the first tail's `p` (5 events / 723 frames, 0.830%) or a GSO-burst dip below 0.781% (netem drops a whole
  `UDP_SEGMENT` skb) is announced; the estimate then sits at 0.95-1.02% for the rest of the rep, unannounced.
- **Rule.** At each announce: `loss_moved || n*(decode(measured)) != n*(decode(advertised))`, `n*` from
  `hybrid_n_star()` with the writer's `u`, `h` and `tt_HYBRID_N_MAX`. `Cost(n)` is unimodal over `1..45` wherever
  `n* > 1` (`n < 2(1 - p) / p`), so a writer's `n` under any smaller `n_max` changes only when this one does.
- **Cost.** At most one announce per interval, only while `n*` moves; at 0% loss nothing changes ("none seen" is `n_max`
  both ways). Near the boundary `n` may follow the estimate across it: equal wire cost by definition. Reps that cross
  it cost ~0.2 ms of median p99; the user chose to leave this as it is (2026-10-26), with no hysteresis and no change
  to how a burst's losses are counted.
- **Pre-registered** (`hybrid_mode_netns.sh`, written before the change's first run): SHOWN when the parent has >= 3
  IP-run reps (runs carry more first-transmission units than MTU units) of 16 and the change none, and no rep's writer
  ends on the other side of 0.886% from its reader. FALSIFIED by any change rep in runs at a measured `p >= 0.886%`.
  The LOSS=0 control must be in runs on every tree. Rig A/B (lead): `~/rig_jobs/hybrid_announce_ab.sh`.

#### Train losses and the stale rule (2026-10-25; changed 2026-10-26, the user's options (a) + (e))

**TL;DR.** With GSO on at 1%, a reader sometimes forgot its first sample's real events after 2-5 clean samples of
trains and announced "none seen"; the writer sent runs of 45 until the reader host's IP reassembly refused every
fragment, and its rule (e) then sent MTU units for 60 s. Since 2026-10-26 a stale forget empties the estimate and the
reader announces **no estimate** (`loss_p` 0): the writer re-measures one sample one datagram a send call, as for the
first p, so "none seen" rests on frames again. The writer's rule-(e) warning names the reader host's IP reassembly
memory as a possible cause. No wire change.

1. **The forget.** The stale rule's 1e-4 assumes the clean stretch after k events is one more gap at the same rate. The
   first sample goes one datagram a call; later MTU samples go as trains of ~31 units, and a loss above the segmentation
   (netem; a queue that drops one GSO packet) takes a train whole. That is the same p per frame with a thirtieth of the
   chances. After k <= 8 first-sample events the ratio forgets at C >= 1,563 (k = 8) to 3,840 (k = 5) frames, which
   trains (1% each, 50-124 of them) leave clean 29-60% of the time; a later train loss brings ~31 events (k > 8) and ends the exposure.
2. **The runs died in reassembly, not in the drain.** At n = 45 and 1% a run is lost 36% of the time. Each lost run
   leaves an incomplete queue (~97 KB truesize) for `ipfrag_time`, 30 s: 43 of them, about 7 samples' lost runs, fill
   `ipfrag_high_thresh` (4 MiB). Above it the kernel refuses every fragment (`ReasmFails`) until they expire. The reader's
   socket and drain lose nothing. At n = 2 memory stays below 2.6 MB, likely because the IP ID wraps every ~6 s and
   recycles stale queues (inferred).
3. **Rule (e) on the writer** is right to go to MTU units there (for up to tau the reader host drops every fragment, and
   at 1% MTU is n* anyway); its warning named only the path. Giving the writer the reader's guard (runs through within
   tau: leave it to the collapse test) would keep runs going into a host that refuses them: forced n = 45 there repairs
   every sample whole, p99 43 ms.

- **The change** (`loss_estimate_forget_stale()`, `hybrid_rx_first_estimate()`): a forget restarts the estimate (no
  events, no frames), so the code is 0, and the reader announces it at that tail. The writer reads 0 as unmeasured
  (`hybrid_peer_unmeasured()`): the next sample goes one MTU unit a send call, and its tail announces the new first
  estimate - its losses, or "none seen" over its own >= 500 frames. Forgets happen at a tail only, no longer at an
  announce interval: inside a sample the new estimate would start with the rest of that sample's trains.
- **Cost.** One sample of MTU send calls per forget. On a train-losing 1% path that is a forget every few samples (the
  re-measured sample's events are forgotten again after a clean stretch of trains). At 0% loss with a few early events,
  `n_max` one sample later (`test_a_few_early_events_are_forgotten`: 13 samples below `n_max`, was 12). If the reader's
  announce of 0 is lost, the writer keeps its old p until the next announce reaches it.
- **Not taken**: (b) forget only at the floor (9,210 clean frames; a real early burst then waits 13 samples below
  `n_max`); (c) exposure in send calls (needs a wire field); (d) MTU units always one a call (GSO and GRO off together:
  2.2x the reader's CPU per MB, HMA).
- **Evidence** (before): `hybrid_forget_netns.sh` (registered first): 4 of 16 auto reps CHAIN, each a stale forget of 7-8
  events, then "none seen", 8-10 samples at 45, reassembly FULL with 676-1,116 `ReasmFails`, receiver drops 0; forced
  n = 45 at 1% FULL 4 of 4; the control (n = 45, 0%) peaks at 99 KB with no failure. Archive: 12 of 37 GSO-on reps,
  0 of 44 GSO off. Cost then: p99 16.3-19.2 ms in the chain against 10.6-13.4 without; delivery equal.
- **Tests**: `test_train_losses_outlast_the_stale_rule` (8 events forgotten; before: 4 samples at `n_max`; now each
  forget re-measures one sample one a call, "none seen" never heard, 0 at `n_max`; rule off: 0), mutants in
  `tests/mutants_hybrid_send.py`.
- **PC A/B** (RESULTS.md `HSF`): CHAIN 0 of 79 reps against 14 of 79 on main; registered verdict FAIL on CPU per MB at
  1% (sub +8-9%, pub +16-18%), mostly because main's CHAIN reps sit in MTU units under rule (e) for the rest of the rep
  and so never send the boundary noise's runs of 2; p99, p50, delivery and the 0% cell not WORSE.

#### Saturation: where I4s lost its samples, and the receive drain

With no receive thread, the socket overflows while a callback decodes a large sample. The **receive drain**
(`tt_rx_drain_start()`; Linux, io_uring, `tt_LARGE_SAMPLES`) has the kernel read for us.

- While core is away in a large stream, an io_uring multishot `recvmsg` per socket fills HAL buffers as task work of the
  polling thread. No thread of ours.
- Buffers `tt_RX_DRAIN_BYTES` (2,048 x 1,536 B or 64 x 65,600 B), doubling up to `tt_RX_DRAIN_BYTES_MAX` after an overrun.
- Datagrams are handed out oldest first. Too long for a buffer: dropped, drains held off 100 ms. No io_uring
  multishot (before 6.0): unchanged, said once.

**Receiver drops are not path loss:** the HAL's drop count (`tt_rx_receiver_drops()`) excuses that many gaps from `p`,
the run window and rule (e). **An excused gap is not clean:** before the first `p` it restarts the estimate; after, it
is a doubt point for "none seen" and the stale rule.

#### Receiving runs in place

After a run lands, core hints the next (`large_direct_aim()`), and the HAL reads it with one three-piece `recvmsg()`:
framing to the receive buffer, payload straight into the assembly (`direct_read()`).

- Only over units not landed, never across threads; misses back off 2..64 runs; native-endian writers only;
  `TT_RX_DIRECT=0` turns it off. A run is recorded as one span (`rx_seq_span`).

#### UDP checksum 0, on by default

No NIC checks an IP fragment, so a run's checksum costs the receiver a pass. On by default (the user, 2026-10-15): a
`sendmmsg()` carrying a datagram above 1472 B sets `SO_NO_CHECK`, cleared before a `UDP_SEGMENT` batch (the kernel
refuses both). The Ethernet CRC still covers frames. `TT_UDP_CSUM0=0` keeps checksums: use it through a router or a
link without frame CRC. Not on FreeRTOS.

## 9. QoS

**TL;DR.** rmw's QoS in core: a profile at creation, zero = rmw's default (RELIABLE, KEEP_LAST 10), depth in
samples under a byte cap, compatibility judged on announce, a reader's lifespan the shorter of its writer's and its own.

**API** (2026-10-18). QoS is given at creation and only then: `tt_Node_create_publisher(node, pub, type, topic, qos,
options, storage, size)`, and `_subscriber`, `_client`, `_server` alike. `struct tt_QosProfile` holds one struct per
policy (history, reliability, durability, deadline, lifespan, liveliness): the rmw fields, then TickLE's extensions
(`history.bytes`; `reliability.tracking_words`, `reorder_slots`, `max_blocking_ns`). Not ROS's struct: core has no
ROS dependency, and rmw_tickle converts. Named profiles: `tt_QOS_PROFILE_DEFAULT`, `_SENSOR_DATA` (BEST_EFFORT,
KEEP_LAST 5), `_SERVICES_DEFAULT`. `tt_*_get_actual_qos()` returns the resolved profile.

| rule | detail |
|---|---|
| zero field | the computed default, `rmw_qos_profile_default`: RELIABLE, KEEP_LAST 10, VOLATILE, AUTOMATIC, infinite. A zero depth, `history.bytes` or `max_blocking_ns` takes the creating context's default (`tt_InitOptions.qos`, bundle 5), unless set config.h's |
| resolution | `tt_QosProfile_resolve()`: SYSTEM_DEFAULT, BEST_AVAILABLE (from the discovery table), and out-of-range values refused, not adjusted |
| reorder buffer | a RELIABLE Subscriber's `reorder_slots`: 0 = its window, else at least the window less one or `tt_QOS_REORDER_NONE`; fewer are refused, since they storm with re-requests under loss (16 of 256 at 20%: 65 of 2,000 samples after 21 M DATA, `tests/test_reorder_window.c`); writers share the buffer: with 4 or more writers on one Subscriber above about 10% loss, `reorder_slots` of 1,024-2,048 cuts the re-sent DATA (4 writers at 20%: 1.39 to 1.27 per sample); see `tests/test_reorder_window.c` |
| hot path | the resolved profile is written into the endpoint's existing fields; only what none held is appended |
| storage | the caller's, `tt_*_storage_size()` bytes - `tt_*_storage_size_for(ctx, ...)` on a context whose `qos` raises a default: the former keep config.h's, and short storage is refused with the size and the raising field named, never overrun or answered with a smaller history; a profile that needs it fails without it, never falls back to BEST_EFFORT. A Publisher's: the cache, an index ring of depth samples' datagrams, an arena of (depth + 1) records on a 64 B boundary. Creation clears only what holds anything (a reorder slot: its header) |
| per sample | nothing the hand-built caches did not pay: a KEEP_LAST cache whose ring and arena keep the depth for samples of its type's largest shape skips the sample count (`depth_assured_*`) until a sample falls outside it |
| depth | counts samples; `history.bytes` caps a Publisher's cache: a warning at creation, the depth kept in `tt_*_get_actual_qos()`. An unbounded type (`max_encoded_size` 0, or a size its binding chose: `max_encoded_size_estimated`) keeps the depth asked for; a sample that does not fit is counted at publish (`depth_shortfalls`) |
| not QoS | `tt_PublisherOptions`, `tt_SubscriberOptions`, `tt_ClientOptions` (call retry), `tt_ServerOptions` |
| services | default `tt_QOS_PROFILE_SERVICES_DEFAULT` (RELIABLE, VOLATILE, KEEP_LAST 10); a Client's reliability decides resending (section 7). TRANSIENT_LOCAL and MANUAL liveliness are refused: no call is retained for a late server, and nothing asserts a service's liveliness |

`tt_Topic` is now `tt_TypeSupport`. Deprecated until callers move: `tt_Context_create_*()`, `tt_Node_create_*_legacy()`,
and QoS written into endpoint fields.

**RxO matching.** `tt_UpdateEntity` carries `qos` bits (reliable, durable, manual liveliness), deadline and lease;
DATA from an incompatible writer is dropped (`rxo_drops`). Compatibility is judged when an announce is applied and when
an endpoint is created, by the same rule: each incompatible pair counts once per endpoint (`tt_QosIncompatibleStatus`,
first failing policy) and fires `tt_Context_set_qos_incompatible_callback()` (D2, 2026-10-19). rmw_tickle's
`rmw_qos_profile_check_compatible()` answers OK, WARNING or ERROR by rmw's rules.

**Liveliness** (v9): a lease runs from the last sign of life.

| rule | detail |
|---|---|
| sign of life | AUTOMATIC: any datagram from the context; MANUAL_BY_TOPIC: that writer's DATA or a liveliness HEARTBEAT (`tt_Publisher_assert_liveliness()`) |
| timer | one `check_liveliness()` entry at the earliest expiry; a lapsed entity is tombstoned and revives on its next sign |
| context silence | the sender's 3.5 summary intervals as its summary says (`tt_LIVELINESS_SILENCE_NS` at the defaults; our own before its first summary), or the longest announced lease up to `tt_CONTEXT_MAX_LEASE_NS`; its state is then dropped |
| summaries | every interval or lease / `tt_LIVELINESS_LEASE_DIVISOR`; extra ones skipped when every peer heard us |
| descheduled host | the check defers up to `tt_LIVELINESS_MAX_DEFERRALS` x `tt_LIVELINESS_DEFER_NS` while datagrams wait |

**Deadline:** announced for RxO; rmw_tickle enforces it (D4): one miss per period P with no activity, the timer re-armed
at the last activity + P (a timestamp store per sample, no scheduler call). **Lifespan:** a writer's older cached sample is neither
resent nor replayed. A reader is held to the **shorter of the writer's lifespan and its own** (D1, v14): the writer's
travels in its announce, and `tt_Subscriber_delivering_lifespan()` answers inside the delivery callback. Core delivers
on arrival and keeps no queue, so it drops nothing itself; rmw_tickle drops a queued sample when its age reaches it.
No lookup unless a writer with a lifespan has been seen (`tt_Subscriber.writer_lifespans`). The age is the reader's date
minus the writer's source timestamp, so **across hosts it is off by their clock offset**, as in DDS: a writer clock
behind the reader's shortens a sample's life, one ahead reads as age 0 (`test_lifespan_writer`). **Durability (TRANSIENT_LOCAL):** a durable Publisher unicasts its cache to a new Subscriber, once per
(context id, generation); a durable Subscriber refuses a VOLATILE writer. **Local delivery** (`tt_LOCAL_DELIVERY`):
in-process delivery under the same rules; otherwise own DATA is dropped.

## 10. Shared-memory transport

A second carrier, not a protocol: a ring slot holds the datagram that would have gone on the wire, through the same
acceptance path. Chosen per peer. `tt_SEGMENT_ENABLED`: on by default on Linux, between processes; off by default on
FreeRTOS, where `-Dtt_SEGMENT_ENABLED=1` puts it between the contexts of one image (below).

**The segment.**

| rule | detail |
|---|---|
| one per receiving context | `/dev/shm/tickle-seg-<ip>-<data port>` (unique per network stack; the context id it carried until 2026-10-29 added nothing), written by every same-host peer |
| the header is the authority | magic, `tt_SEGMENT_VERSION` (6), owner, `incarnation`, geometry, `features`; any mismatch: UDP, counted |
| discovery vouches for it | the name is unique per network stack, not across namespaces sharing `/dev/shm` (two lo-only namespaces are both 127.0.0.1; `shm_netns_collision.sh`, 2026-10-29: forced, 20/20 rounds cross-delivered on 4a7a4beb, 0/20 with this check, and the non-colliding control on shm in 20/20). `incarnation` is the owner's `entity_id_base`, so a writer attaches only if an entity id the peer announced from that port lies within `tt_SEGMENT_VOUCH_SPAN` (2^20) above it; else `WRONG_OWNER`, or `UNVOUCHED` until the announce arrives (`segment_vouched()`) |
| slots | power of two, 16 B header (`length`, sender, `seq_span`, `sequence`) + payload; claim by CAS, publish `index + 1` with release, free with `index + slots`; no wrap straddle |
| geometry | `tt_SEGMENT_BYTES` / (16 + `tt_SEGMENT_SLOT_BYTES`) rounded down; runtime `segment.bytes` and `segment.slot_bytes`; too large: UDP (`segment_oversized_to_udp`) |
| `seq_span` | seq_nos a record covers; only from a slot, never the network; `tt_SEGMENT_SPAN_FENCE` marks a fence |

**Lifecycle (lazy).** Built when the first same-host peer appears, released when the last goes. **No writer uses a dead
owner's segment:** the owner's mapping holds a `flock()`; `tt_segment_attach()` refuses an unheld file
(`tt_SEGMENT_ORPHANED`); writers never unlink. Writers re-ask a missing segment after `tt_SEGMENT_ATTACH_RETRY_NS`, an
attached one after `tt_SEGMENT_REVALIDATE_NS` (both kept by the summary tick, below). **A revalidation does not remap**
(2026-10-23, `ab/revalidate-no-remap`): `tt_segment_identify()` (HAL) opens the name, fstats it, takes the shared
`flock()` look and closes; the same file (device and inode, recorded before the attach) with its owner alive keeps the
mapping and the bell (`segment_revalidated`), and a file gone, replaced by a successor's or orphaned gives them up and
attaches again, counted by reason as before. FreeRTOS answers the region's address from its table. A reader idle for
`tt_SEGMENT_DEAD_READER_NS` with records waiting is given up (UDP until recheck); a peer presumed dead is unmapped at
once (`release_peer_segment()`; before 2026-10-22 a 10 Hz writer kept a killed reader's ring mapped for as long as it
ran). A wedged head warns after `tt_SEGMENT_STALL_PASSES`. **A dead owner's files are swept:** a context building its
own segment unlinks every segment at its address that nobody holds the flock on, with its bell
(`sweep_orphaned_segments()`). The name carries the ephemeral data port, so no successor ever replaced them: until
2026-10-22 every SIGKILLed context left 768 KiB and a FIFO in `/dev/shm`. Shown across processes by
`rmw_tickle/rmw_tickle/test/test_shm_kill.c` (subscriber or publisher SIGKILLed mid-stream at 500 and 10 Hz, each
against a run that is not killed; `test/mutants_shm_kill.py`).

**Counts made times** (ROADMAP 5a; designed 2026-10-22, landed 2026-10-23 from `ab/segment-time-limits`). Three counts
stood in for times, so each bound was the sender's rate. The first attempt (`ab/hotpath-split`, 2026-10-06) checked
each deadline where the count was kept, against a 64-bit `tx_clock_ns` stamped by every poll and every publish: the
attach backoff cost the rig's c10 (P1 cross-host latency) +2.7% RTT (t 5.0), its relaxed 64-bit atomic did not link on
RV32 FreeRTOS, and the timed receive check cost c6 (P4 5% loss) +2.0% CPU and +0.6% wire bytes, again 10 against 10.
This design reads no clock on any path the old counts did not, keeps no 64-bit atomic, and leaves every struct the
hot paths read at its size:

| piece | bounds today | the time rule | where the time comes from | falsified by |
|---|---|---|---|---|
| attach backoff | a "no" (`missing`) re-asked every `tt_SEGMENT_ATTACH_RETRY_SENDS` (256) `peer_segment()` calls: one failed `open()` per 256 sends, and a late binder kept off shared memory for 256 sends - under 1 ms at max rate, four minutes at 1 Hz | due at the first summary tick `segment.attach_retry_ns` (`tt_SEGMENT_ATTACH_RETRY_NS`, one update interval) after the tick that first saw it (at most that plus two summary intervals); an announce from a peer at our address still makes it due at once (`note_same_host_peer()`) | the summary tick (`node_update()`, every summary interval) ages every cached answer with the poll's reading it is handed (`segment_recheck_sweep()`); the send reads one byte, `recheck_due`, where it decremented a count. Deadline: 32 bits in 2^20 ns units, in padding the entry already had | a test that asks at a standing clock more than once in 10,000 sends, or not at the deadline tick; rig c10 RTT or any cross-host cell's CPU WORSE (core gate v2) |
| revalidate | a "yes" (attached) re-attached by name every `tt_SEGMENT_REVALIDATE_SENDS` (4096) calls: ~70 a second at 300 k datagrams/s, and a dead owner's ring written for over an hour at 1 Hz; a load, a decrement and a store per call | due at the first summary tick `segment.revalidate_ns` (`tt_SEGMENT_REVALIDATE_NS`, one update interval) after the stamp; the next send re-attaches, or waits while a claim holds the mapping (as before) - since 2026-10-23 it asks `tt_segment_identify()` and re-attaches only when the file is not the one mapped, owned (above) | the same sweep; the send's fast path is one load of `recheck_due` and no store | a test that re-attaches before the deadline or misses it; same-host cells' instructions per sample WORSE beyond the placement floor (PC `initoptions8_segment_insn_pc.sh`, rig same-host gate v2) |
| receive check | a busy poll peeks at the socket after `tt_SCHEDULER_IO_INTERLEAVE` (8) due entries back to back: 8 times an entry's cost - ~16 us on the PC, ~40-80 us on a Pi - so the ACKNACK delay it bounds was the hardware's | the poll peeks once `poll.rx_check_ns` (0 = the context's `poll.receive_timeout`, 100 us) has passed since it last looked - a peek or a wait - remembered across calls (`tt_Context.rx_looked_ns`), so a run of short polls looks too and a busy negative-timeout poll looks once per slice; and only after an entry has run since the last look, so a check never follows a check | the loop's own reading, which it already takes after every step (`time`); one store per look, in the field added at the end of `tt_Context` (no field moves) | a test whose look comes before or after `rx_check_ns` of entries, or never across short polls; rig c6 wire bytes or CPU, or c1/c8 throughput, WORSE (core gate v2) |

Measured on the PC (`initoptions8_segment_insn_pc.sh`, user instructions per sample, A P B B P A, 6 runs an arm, 6
cells, 2026-10-23; the harness first FAILed a positive control - a 4-iteration loop on the attached send path - on
lat_p1, +2.3% client and +0.5% server, `stl_posctl_insn_pc_20261023`). Pieces 1+2 (A the design commit, B piece 2;
`stl_segment_insn_pc_20261023`): every client and every latency server PASS - latency cells -0.10% to +0.05%, be_p4
client -1.02% (floor 0.23%), throughput clients' kernel instructions -55% to -97% a sample (no re-attach every 4096
sends: 0.0002-0.0005 attaches a sample to none) - and the pre-registered verdict FAIL, on the be_p3, be_p4 and rt_p3
servers. Read as the harness says, from the runs: be_p3 and rt_p3 servers are bimodal in head stalls (B had 5 and 4 of 6
runs in the stalling mode, A 3 and 2; within a mode B is at or below A, except rt_p3's stalling runs, whose writer sent
6% more and stalled the reader 0.54-0.90 times a sample against 0.20-0.27); be_p4's server paid less per ring record
(948 against A 975, P 1008) and more per delivered sample because the faster writer dropped more fragments at the full
ring (2.55 records per delivered sample against 2.11). Piece 3 (A piece 2, B piece 3; `stl_rxcheck_insn_pc_20261023`):
throughput clients -4.2% to -6.4% (floors 0.4-5%; one peek per 100 us instead of per 8 entries), latency clients +0.7%
and +0.9% inside their floors (this run's A spread 2.8-4.4%), latency servers -0.1%, and every row PASS but be_p4's
server, FAIL +12.8% for the same reason (937 per record against 951, 2.88 records per delivered sample against 2.52).
The rig decides: the same-host gate v2 for pieces 1 and 2 (A, B and C the design commit, piece 1 and piece 2;
`ab_samehost.sh`, the bundle 8 cells, B-A and C-B) and the core gate v2 with c6 added for pieces 1 and 3
(`rig_queue_core_ab.sh`, `CORE_CELLS` with 6).

On the rig, 2026-10-23 (A c4c7e194, the design commit; pieces 1, 2, 3 bbe395b6, 66d74ed4, 2fa07cc9, each before its
rebase). Same-host gate v2 (`ab_samehost_segment_time_limits_20261023-063521`, A P B C C B P A, 8 runs an arm, control
held): formally WORSE. B-A (piece 1) 3/34, user instructions on the latency cells: reliable_latency p1 client +0.03%
and server +0.06%, p3 server +0.05% (floors 0.00-0.01%); every other row held. C-B (piece 2) 2/34: reliable_throughput
p3 client user instructions +0.03% and reliable_latency p3 server kernel instructions +1.95% (floor 0.36%); 22 rows
better, among them received throughput +7.6% (be p1) to +17.0% (be p4) and +12.0% (rt p3), CPU per sample -5.8% to
-12.8%, and throughput servers' kernel instructions -21% to -79% a sample (no re-attach every 4096 sends). The +1.95% is
the other side of the same rule: at the latency cells' 1,000 sends a second, 4096 sends was one re-attach every ~4 s
and the time is one every ~2 s (the client's `shm_attach_attempts` 5 against 9 a run, 3 re-attaches against 7), each
an `munmap()`, `open()`, `fstat()`, `flock()`, `mmap()`, a bell FIFO reopened and the ring's pages faulted in again
(read from the code, not instrumented): about 1.4 M kernel instructions per extra re-attach on the server (+417 a sample over 13,034 samples), its user
instructions unchanged (+0.00%), so not the sweep. Break-even is about 2,000 sends a second. Core gate v2 with c6:
piece 1 (A c4c7e194, B bbe395b6; `coreAB_bbe395b6_20261023-091236`) PASS, 0/96, c10 RTT +1.24% held; piece 3 (A
66d74ed4, B 2fa07cc9; `coreAB_2fa07cc9_20261023-105010`) PASS with 3/96 listed, not blocking - client user
instructions on c4 (p4) +0.29%, c6 (p4, 5% loss) +0.11%, c15 (p4, Q1) +0.31% - and c6 wire bytes -0.15%, c6 CPU held,
c1/c8 throughput held. Piece 2 alone, run after landing (A bbe395b6, B 66d74ed4;
`coreAB_66d74ed4_20261023-184819`): PASS with 2/88 listed, server user instructions +0.21% (c4 p4) and +0.25% (c15
p4). Landed on the user's overall judgement (2026-10-23) despite the formal same-host WORSE: the
times do not depend on the testbed, and the costs are small against what they remove.

**Revalidation without remapping** (2026-10-23, `ab/revalidate-no-remap`). The +1.95% above is removed at
its cause: a revalidation asks `tt_segment_identify()` and keeps the mapping when the same file is there, owned (the
lifecycle paragraph above). Shown by `tests/test_segment_owner.c` on the real HAL with real SIGKILLs: three
revalidations of a live owner attach nothing (on the parent each re-attached: 4 attaches where 1 is expected), a
successor's file whose owner is alive is attached at its incarnation, a removed file is left, and an orphan is left
(the existing test); seven mutants in `mutants_segment_owner.py` and two in `mutants_segment_time_limits.py` die. PC
(`revalidate_insn_pc.sh`, `revalidate_insn_pc_20261023`, A the parent, P its placement build, B the branch; A P B B P
A, 6 runs an arm, lat_p1 and lat_p3 at 20 s, about 26,000 round trips a run): the treatment held (client
`shm_attach_attempts` 17 a run in A and P, 2 in B), and the pre-registered verdict is **FAIL**. Kernel instructions per
round trip: lat_p1 client +9.6% and server +8.2% WORSE, lat_p3 client -1.0% IMPROVED, server -0.5% HELD. Read from the
runs: kernel counts on this PC fall in two modes (client ~17.3 k or ~20-21 k a round trip) with every path counter a
round trip identical across arms (sleeps 2.006, bells 1.000), and the high mode clusters by block (lat_p1 block 4, all
three B runs) rather than by arm, so the kernel half cannot resolve the expected ~1% (15 re-attaches over 26,000 round
trips). User instructions: lat_p1 server +0.078% (+3.2 a round trip, floor 0.6, A spread 0.085%) and lat_p3 client
+0.36% (A spread 2.8%) FAIL against the +0.05% bound - not explained; the kept revalidation runs less user code than
the re-attach it replaces. The rig decides, and its same-host gate v2 reads **IMPROVED**
(`ab_samehost_revalidate_no_remap_20261023-203536`, A abd86689, P its placement build, B d9e862b2 before its rebase,
A P B B P A, 8 runs an arm and cell; 11 better, 23 held, none worse): client user instructions -0.09% to -0.28% in all
six cells, server user -0.19%/-0.20% on lat_p1/lat_p3, kernel instructions a round trip client lat_p3 -1.87% and server
lat_p1 -1.08%, lat_p3 -3.14%, each beyond the placement floor; the sentinel control held (+0.05%, t +0.21). The PC's
user-instruction FAIL does not reproduce on the rig.

**One path per peer, and drop on full.** Once attached, every datagram to the peer goes through the ring; a full ring
**drops** (`segment_full_dropped`), since rerouting to UDP would overtake queued records. UDP still carries broadcasts,
oversize datagrams and pre-attach traffic. The reader drains at most `tt_SEGMENT_DRAIN_PER_POLL` per poll.

**The switch from UDP is fenced.** On attach after UDP, the writer sends a 3-byte fence to the peer's socket and puts the
same bytes in the ring (`seq_span = tt_SEGMENT_SPAN_FENCE`) first. The reader does not pass the ring fence until the
socket one arrives (remembered `tt_SEGMENT_FENCES_SEEN`), or after `tt_SEGMENT_FENCE_HOLD_NS`.

**Doorbell: a FIFO, rung once per reader sleep.** The sleeping owner publishes a sleep generation in `reader_waiting`
and drains again; a writer checks it after publishing (full fences) and rings `<segment>.bell` once per generation
(edge-triggered; level before Linux 5.14; a zero-length UDP datagram for peers without a FIFO). Spinning instead of
sleeping is chosen per epoch by measured cost.

The ring cannot be the RELIABLE retention cache: its memory is the receiver's.

**Receive-buffer lending** (`tt_Sample_retain` / `tt_Sample_release`). A callback keeps its sample without a copy.

| rule | detail |
|---|---|
| what is lent | the ring slot (left unreleased until release), the receive buffer (`rx_buffer` plus a pool, `tt_Context_set_rx_pool()`, `tt_RX_POOL_MAX`), or a large buffer; buffers 8-aligned |
| not lent | samples from small fragments, a reorder buffer, local delivery or a backlog (`tt_RET_UNSUPPORTED`; copy) |
| handles | at most `tt_SAMPLE_RETAIN_MAX`, with generations; a bad release is refused and touches nothing; release from any thread |
| a held slot is passed over | see "Held slots" below; a ring under 4 slots keeps the old rule (full one lap later) |

**Held slots** (2026-10-20). A slot whose record is still in use after it was read carries a held mark instead of
"published": free for index i is `i`, published `i + 1`, held `p + 2` (p: the last index it was published or passed
at). A writer that meets a held slot at index i moves the mark to `i + 2` by CAS, moves `write_index` past i and claims
the next; the reader meets `i + 2` (or `i + slots`: passed, then released) and moves past it, moving `write_index`
first if the marking writer has not. The release CASes `p + 2` to `p + slots`, free for the next index at that
position. Hot paths unchanged: marks are looked at only where a writer or reader used to give up
(`shm_held_passed` counts the reader's passes). Tests: `test_segment_held.c` (control: byte-identical to the old ring
with nothing held), `tests/mutants_segment_held.sh`. Cost with nothing held (PC, `heldslot_samehost_insn_pc.sh`,
2026-10-20, 6 runs an arm, A P B B P A): PASS 16/16 on instructions per sample, writers -0.08..+0.38%; the be readers'
count follows the reader's wait mode (sleeping ~890, watching ~1,500-1,700 a sample), not the build. The two slow paths
are cold and out of line: inlined, the writer's claim carried 3 more instructions (+0.3-0.5% a sample). Rig: pending.
Since 2026-10-21 the reader passes a head marked `i + 2` by CASing it to `i + 3` ("passed by the reader"), a held mark
like `p + 2` everywhere else (writers pass it, the release frees it, a reference may name it), so that a claim's
publish can tell whether the reader got there first (below).

**Claimed-slot publish** (`tt_Publisher_claim` / `_publish_claimed` / `_abandon_claim`): the caller builds the CDR in
the subscriber's slot.

| rule | detail |
|---|---|
| when | a lone DATA to one attached same-host peer whose segment has `tt_SEGMENT_FEATURE_HELD_REF`; otherwise refused with a reason (`UNSUPPORTED`, `OUT_OF_BUFFER`, `WOULD_BLOCK`, `ILLEGAL_STATUS`), meaning "publish ordinarily" |
| in place when it still can be | nothing claimed in the ring after it (`write_index` = its index + 1) and the reader not past it: the publish CASes the mark `i + 2` to `i + 1`, against the reader's `i + 2 -> i + 3`; read at its own index, one ring index and no pass (`shm_claims_in_place`). Why: by reference every claim cost two indices, a pass and an out-of-order read - rig ab_loans slots 2026-10-20 (A `04c71310`, B f588b101 of ab/slot-loans before its rebase onto main, here `b3bcfb62`), loans on, rtt array1k block +2.6 us best effort and +1.85 us reliable, `shm_held_passed` = `shm_refs_read` = claims in every B run. PC (`slotloans_cost_pc.sh`, back-to-back array1k, 6 runs an arm): user-mode instructions a round trip on each side, A 14.9-17.2k, B +~410 (+2.5%), in place +~120-135 (+0.8%), every claim in place; the pre-registered user+kernel reading is SAME for both (bimodal wake-up costs) |
| held, by reference | otherwise: the claimed slot is held at once (the ring passes it); the publish writes a `tt_SEGMENT_SPAN_REF` record (`struct tt_SegmentRef`: index, length) in the next free index, and the reader reads the datagram in the held slot there, then gives it back (`shm_refs_read`; a malformed or foreign one: `shm_refs_refused`). No room for the reference: dropped as a full ring drops |
| several per publisher | up to `tt_PUBLISHER_CLAIMS` (4); ordinary publishes go on meanwhile; the seq_no is taken at the publish, so samples are read in publish order (until 2026-10-20: one claim, other publishes refused, the ring stopped at it) |
| re-checked | if the destination changed since the claim, the bytes are copied and published ordinarily (`shm_claims_copied`); KEEP_ALL is checked at the claim and at the publish (`WOULD_BLOCK` keeps the claim) |
| RELIABLE | still copies into its cache; destroy abandons every outstanding claim |

**The segment on FreeRTOS** (the user, 2026-10-20; off by default, 2026-10-21). Contexts in tasks of one image share an
address space, so the HAL
(`hal_freertos.c`) gives the ring as RAM it finds again by name; core's ring, header checks, fence, incarnation and
sleep generations are unchanged. Discovery and matching stay UDP.

| HAL part | FreeRTOS |
|---|---|
| region | a table of `tt_HAL_FREERTOS_SEGMENTS` names: create / attach (counts a user) / identify (the region's address) / detach / unlink, memory returned with neither name nor user; never `ORPHANED` |
| memory | `tt_freertos_set_segment_memory()`: the application's region, else the FreeRTOS heap; 24 KiB default (`tt_SEGMENT_BYTES`, 16 slots); none: UDP |
| doorbell | a ring sets the owner's flag and gives the semaphore `tt_receive()` waits on, reported as a zero-length datagram; netconn build only (sockets: UDP doorbell) |
| reader | always sleeps (`tt_SEGMENT_READER_WAITS` 0): one core, no time slicing, so spinning would stop the writer |
| same image | one netif address, and lwIP loops back only unicast to it: each broadcast is also sent to every other bound context's data port (`tt_HAL_FREERTOS_LOCAL_CONTEXTS`), arriving as a unicast would |
| cost | 12.8 KB RAM per context (`segment_peers[]`), ~16 KB code (RV32); a poll task's stack peak 4.1 KB, 3.7 KB without (QEMU) |

Shown by `platform/freertos/main_segment.c` in `make test-freertos`, built with `-Dtt_SEGMENT_ENABLED=1`: RELIABLE and
BEST_EFFORT, 200 samples each, all over the ring with no unicast over lwIP; with no memory, and compiled out (the
default), the same samples over UDP. The `freertos link` gate links an RV32 image both ways.

## 11. Memory model

- **Embedded:** server and client caches, scheduler (`tt_MAX_SCHEDULER_LENGTH`; full: refused, `sched_full`), peer and
  ack tables, per-id tables (`tt_MAX_CONTEXT_IDS`).
- **Caller-attached:** `reliable_cache`, reader window and reorder buffer, server/client storage, the lending pool, the
  large-buffer callbacks. Core holds pointers only.
- rmw_tickle allocates with the application's `rcl` allocator.

### What a context writes at creation

A context lives in the caller's storage, which need not be zeroed, so `reset_node_state()` must leave each field either
set or never read. Since 2026-10-22 (bundle 10 item 2) it no longer writes the large tables in full: a page of storage
becomes resident when it is first written, and writing a whole table made all of it resident in every context. Each
table is now written where it is used, and read only there:

| Table | Read only | First written |
|---|---|---|
| `tx_buffer`, `rx_buffer` | up to `tx_tail` / what a receive put there | as a datagram is built / received |
| `scheduler` | below `scheduler_tail` | by the heap's push |
| `endpoints` | below `endpoint_count` | by the endpoint's creation |
| `endpoint_index` | below `endpoint_index_mask` + 1 | by the rebuild, O(slots in use + endpoints) |
| `update_part_received[source]` | while `update_part_count[source]` is set | zeroed when that count is set |
| `frag_slots` | below `frag_slots_used` | when a slot is first claimed; the claim order is unchanged |

The endpoint index uses the smallest power of two of slots at least twice its endpoints (16 at least), NULLed by the
rebuild, and every lookup masks with that size. The mask doubles as the staleness flag, so a lookup loads one field and
a probe is one load and a NULL test; a probe ends at an empty slot (the slots always outnumber the endpoints), and
`for_each_endpoint()` reads the mask again after each visit rather than holding it across the visit's calls. The
change's first form, an occupancy bitmap tested on every probe, cost the rig's core cells +0.4..+0.8% user
instructions per sample (core gate v2); counted exactly on aarch64 (`aarch64_insn/crosshost_qemu.sh`), this form takes
35 fewer per received sample than the full-table index did, in `dispatch_submessage()`. On the rig (core gate v2, A 71ed68f4,
B 064de602 before its rebase, `coreAB_064de602_20261023-012715`) it PASSes with 1/88 rows listed: c15 p4 server user
instructions +0.55%. `platform/linux/garbage_ctx_check.c`
(test-linux) runs contexts created in storage holding a pattern, and again reset over their last state, through
pub/sub, reliable under loss, fragments, a service and the same-host path; its `_msan` builds run it under
MemorySanitizer from unwritten storage, and `bundle10_rss/msan_mutants.sh` shows that a read of each table put back
is reported. Resident, measured with `bundle10_rss/before_after.sh` (its scenarios, 2 reps each, on this PC): an
rmw_tickle context fell from 369-441 KiB to 70-150 KiB in every scenario (tx_buffer 128 -> 36 KiB at most, rx_buffer
128 -> 68, frag_slots 32 -> 4, endpoint_index 32 -> 4, endpoints 16 -> 4, scheduler 12 -> 4, fragment bitmaps 8 -> 4).
A core default context stays at 38.7 KiB: its tables share pages with fields that are written anyway.

## 12. Context ids and same-host peers

Per-peer tables are indexed by the 8-bit context id, unique per link.

- Without claiming: the address's last octet, or `tt_InitOptions.net.context_id`.
- **`tt_CONTEXT_ID_CLAIM`** (Linux): claimed in a registry under `/dev/shm` per network; a datagram is our own only from
  our data socket; our id from elsewhere is a collision and the newer context moves (an explicit id never does).

## 13. Security model

No cryptography: safe only on a controlled link. What it does:

- rmw_tickle refuses `ROS_SECURITY_ENFORCEMENT=Enforce` and warns once in permissive mode.
- `SHM_DATA` (10) and `LARGE_REF` (13) from a socket are refused (`rx_shm_only_on_socket`). A zero-length datagram only
  wakes the reader. Lengths and ACKNACK word counts are bounds-checked.

**Parked** until the user says so ([ROADMAP.md](ROADMAP.md)): SROS2-file-compatible security on MACsec, with a core
**TickLE Security** module (authentication at association, authorization at creation and match, protection inside the
acceptance path); keystore parsing in rmw.

## 14. Wireless and zenoh-pico notes

- **Wireless is parked.** No congestion control, NAT traversal or encryption: no internet paths. Run-header merge and range NACKs
  stopped at stage 0 and FEC was dropped (the user, 2026-11-11; ROADMAP "Now").
- **zenoh-pico** does not retransmit over UDP; its reliable p2-p4 cells are not measurable.

### Wi-Fi tuning (link options)

The options already exist and change no default: `tt_LinkOptions.pacing_rate` (bit/s on the wire, at least `tt_LINK_RATE_MIN`, at most `link_rate`;
`tt_PACING_OFF` = off, the WIFI profile's value), `pacing_burst` (bucket depth in bytes on the wire, at least `tt_PACING_BURST_MIN`; 0 = 4 frames of
the MTU) and `large_fragmentation` (`tt_LARGE_FRAGMENTATION_AUTO`, `_IP`, `_MTU`). Set them on the link ("Send pacing", "Link profiles" in section 2):

```c
struct tt_InitOptions init = {0};
init.net.links[0].broadcast = "192.168.1.255";
init.net.links[0].profile = tt_LINK_PROFILE_WIFI;
init.net.links[0].link_rate = 54000000;      // pacing_rate may not exceed it; the link's nominal or measured rate, bit/s
init.net.links[0].pacing_rate = 28500000;    // bit/s: 95% of the 30 Mbit/s the link is expected to sustain (see below)
init.net.links[0].pacing_burst = 0;          // 0 = 4 frames of the MTU
init.net.link_count = 1;
tt_Context_create_with(&ctx, &init);
```

**Guideline: set `pacing_rate` to the bandwidth you expect the link to sustain, less 5%.** The library applies no margin of its own:
the bucket runs at exactly the `pacing_rate` you give it (only the T1S default is derived, 75% of `link_rate`; the WIFI profile stays
unpaced, `tt_PACING_OFF`). So set `pacing_rate` to about 95% of the expected sustained bandwidth (30 Mbit/s expected: 28,500,000), counted on the wire.
The expected bandwidth is the rate the link carries in practice, not its nominal PHY rate: the nominal rate is an upper bound, not a
target, and a rate above what the link carries is harmful (below). Measure it with an unpaced UDP flood that you count at the
receiver. Pacing helps where a link or its queue drops back-to-back bursts (a large sample is sent as one burst, and every repair round is
another); it cannot help where the link carries less than the sample rate offers. Keep `pacing_burst` at the default unless you measure
otherwise; leave `large_fragmentation` at AUTO (IP and MTU modes can each be worse); and test your own link at your own sample size.

**Which mode.** For a link whose rate you know and that stays put, use the fixed rate above (`rate_control` left OFF, which means FIXED at `pacing_rate`).
For a link whose rate changes, `rate_control = tt_RATE_CONTROL_ADAPTIVE` is available, **experimental and opt-in** (default OFF; no wire version change; it needs a
build with `tt_LARGE_SAMPLES`), and **without a prior**: leave `pacing_rate` 0 (and `link_rate` at its default) and it measures the link's capacity from a packet
train at the head of each large sample, paces at it, and holds the queue short between trains. A `pacing_rate` set under ADAPTIVE is both the prior and the cap (the rate starts at 95% of it and never goes above it). Give one only when it is
the sustained bandwidth, as for the fixed rate; `rate_min_rate` and `rate_queue_ns` stay at their defaults unless you measure otherwise.

**A prior larger than the real link is harmful**, with a fixed rate and with ADAPTIVE. On the emulated 4 Mbit/s links, ADAPTIVE with a 30 Mbit/s prior delivered 1-11 of 15
1 MiB samples on S2 and 4-15 of 15 on S1 (p99 12-27 s, rate swings of 148-266x), where the same build without a prior delivered 15 of 15; in the rate-step run (30 -> 4 -> 30 Mbit/s)
a 30 Mbit/s prior delivered 27 of 33 samples in the 4 Mbit/s phase (p50 8.8 s, against 2.3 s without a prior).

**Evidence, and its limits.** Everything here comes from `tc`/netem emulation on the two-Pi rig, **not real Wi-Fi** (netem has no airtime contention, MAC retries or rate adaptation;
no real wireless hardware was used). Links: M1 30 Mbit/s, 5 ms each way, 1% loss; M2 30 Mbit/s, 20 ms each way, bursty loss; S1 and S2 the same at 4 Mbit/s. Full tables: RESULTS section 5.
- Fixed pacing at 95% of the carried rate scored **65 WIN / 31 TIE / 0 LOSE / 16 VOID** against Fast DDS and CycloneDDS (112 verdicts); the unpaced default had LOSEs. 95% is the top of the
  range tested (75-95%), not a found optimum.
- **ADAPTIVE as 2.2.0 ships it (packet-train capacity estimation, library `519fd93f`; RESULTS section 5, 180 runs, 0 undelivered)**: over 15 workloads (rate step,
  5G-like N1-N4, varying P3-P7, static M1 M2 S1 S2), WIN / TIE / LOSE against CycloneDDS 14/1/0 and 13/2/0 at 1 MiB (AUTO / forced MTU), 8/5/2 at 128 KiB;
  against Fast DDS 15/0/0 at 1 MiB, 9/6/0 at 128 KiB; against the fixed 95% rate 3-7 WIN and 3-6 LOSE per arm and size; against the estimator before the
  packet train (`448b685f`) 5-10 WIN, one LOSE (S1 1 MiB, +1%). 5G-like N2 1 MiB p50 66-73 ms against 221 before. **It does not win in all cases against the
  DDS stacks, and that is not claimed** (128 KiB N2 and P7 lose to CycloneDDS); it repairs more than the 95% build on some lossy links (1 MiB S2, N4, RS, P4);
  under AUTO fragmentation the first train comes with the second sample (about 4 s at 0.25 Hz). **The fixed rate at 95% of a known bandwidth is still the best
  choice when the bandwidth is known.** Emulation only, one reader, 3 runs per cell. The bullets below are the estimator before the packet train (`448b685f`).
- ADAPTIVE without a prior, on the static links, did not beat the fixed rate (54 / 32 / 1 / 25). On a link stepped 30 -> 4 -> 30 Mbit/s (library `448b685f`, 12 runs at 1 MiB) it followed the change:
  1 MiB p50 338 / 2,269 / 327 ms by phase (CycloneDDS 818 / 2,541 / 818; Fast DDS 1,086 / 23,727 / 1,948; the fixed rate set for the fast link 324 / 6,062 / 324), which no single fixed rate does.
- **Six time-varying patterns, 144 runs** (RESULTS section 5): against CycloneDDS 8 WIN / 3 TIE / 1 LOSE, against Fast DDS 10 / 0 / 2 (both together 18 / 3 / 3 of 24), **against the fixed 95%: 1 / 2 / 9: the fixed rate is the best
  choice when the bandwidth is known.** "ADAPTIVE wins in all cases against the DDS stacks" is **not** claimed: it loses 128 KiB P7 to CycloneDDS and 128 KiB P5a and P5b to Fast DDS.
- Its limits: it follows slow changes within +-30% of the capacity 72-77% of the time, a 20 s sawtooth 31-49%, and it is over the capacity 33-66% of the time in every pattern; the worst 1 MiB tails are 12-22 s; after a step down it
  needs 17 s to recover at 1 MiB (CycloneDDS 3 s), after a step up 24 s at 128 KiB (the DDS stacks 2 s, the fixed rate 4 s); the rate swings widely; one flow and one reader, one loss pattern, 3 to 12 runs per cell. **Faster
  tracking of bandwidth changes is deferred** (not in 2.2.0; the causes found in the traces and the candidate designs are in `examples/perf_hil/experiments/adaptive_pacing/DESIGN.md`, section 26). An emulation; not Wi-Fi, not 5G.
- On the synthetic 5G-like links N1-N4 the `448b685f` estimator was not competitive (against CycloneDDS 0 / 4 / 4, Fast DDS 3 / 1 / 4); that finding is
  about that estimator, and 2.2.0's packet train is the answer to it (first bullet).

## 15. Configuration reference

Compile-time `-D` overrides unless noted; blank rmw column = core default. The reliability timing
(`tt_RELIABLE_DEADLINE` to `tt_IDLE_HEARTBEAT_RETRY_MULTIPLE`, but for the request history) is the default of a
context's `tt_InitOptions.reliable` (section 2).

| knob | default | rmw | meaning, and why this value |
|---|---:|---:|---|
| `tt_MAX_BUFFER_LENGTH` | 1472 | 65507 | largest datagram; 1472 avoids IP fragmentation |
| `tt_CONTROL_MAX_LENGTH` | 1472 | 1472 | shared datagram and fragment size; any build can receive it |
| `tt_MAX_SAMPLE_LENGTH` | = buffer | = buffer | largest small-path sample |
| `tt_FRAG_ENABLED` | derived | 1 | fragmentation, when sample > control; 0 forces IP fragmentation (benchmark arm) |
| `tt_FRAG_MAX_COUNT` | 64 | | fragments per small-path sample |
| `tt_FRAG_REASSEMBLY_SLOTS` | 8 | 8 | best-effort reassemblies in flight |
| `tt_LARGE_SAMPLES` | 0 | 1 | stage 2, offload, drain (widens window arrays) |
| `tt_LARGE_RETAINED` / `tt_LARGE_ASSEMBLIES` | 16 / 4 | | large samples retained per Publisher / assembled per context |
| `tt_LARGE_END_HEARTBEAT` | 1 | | lost tail NACKed one round trip later |
| `tt_LARGE_SEND_ON_WRITABLE` | 1 | | send cursor waits for writability (0 = timer) |
| `tt_LARGE_SEND_RETRY_NS` / `_MAX_NS` / `_WRITABLE_FALLBACK_NS` | 50 us / 1 ms / 20 ms | | cursor timers; 20 ms exceeds half a buffer at 1 GbE |
| `tt_LARGE_REGION_SPARE` / `tt_LARGE_PEER_REGIONS` | 3 / 8 | | one sending, one waiting, one in a callback / regions a reader maps |
| `tt_LARGE_REGION_CHUNKS_MAX` | 64 | | chunks per region |
| `tt_HYBRID_QUEUE_LIFETIME_NS` | 30 s | | `tau` default = kernel `ipfrag_time` |
| `tt_HYBRID_NONE_SEEN_FRAMES` | 500 | | clean frames before "none seen" |
| `tt_HYBRID_STALE_EVENTS` / `_FALSE_FORGET` / `_P_MIN` | 8 / 1e-4 / 1e-3 | | forget a real loss rate at most 1e-4 of the time |
| `tt_HYBRID_SCALE_AT` | 1.9x | | `R p` change that rescales `n_fail` |
| `tt_HYBRID_PATH_CLEAN_NS` | 60 s | | MTU-only after a failed path (2 tau) |
| `tt_HYBRID_WINDOW_FRAMES` | 2^20 | | loss window halving |
| `tt_RX_DRAIN_BYTES` / `_MAX` | 4,352 KiB / 4x | | drain buffers; per context `socket.drain_*`, with `_BUFFERS`, `_HOLDOFF_NS` |
| `tt_THREAD_SAFE` | 1 | 1 | locks; 0 for a single-task MCU |
| `tt_CONTEXT_TX_INTERVAL` | 1 ms | | batch flush tick |
| `tt_CONTEXT_UPDATE_INTERVAL` | 1 s | | discovery summary interval |
| `tt_UNICAST_PEER_THRESHOLD` | 2 | | peers reached by unicast per link; more = one broadcast |
| `tt_MAX_PEER_COUNT` | 8 | | peers table per Publisher/Client |
| `tt_MAX_ACK_ENTRIES` | 16 | | RELIABLE readers per Publisher (rmw: `RMW_TICKLE_MAX_RELIABLE_READERS`) |
| `tt_MAX_LINK_COUNT` | 4 | | links per context |
| `tt_MAX_CONTEXT_IDS` | 256 | | per-id tables: the 8-bit context id |
| `tt_MAX_ENDPOINT_COUNT` | 256 | 2048 | local endpoints |
| `tt_MAX_NODES` | 16 | 256 | nodes per context |
| `tt_MAX_DISCOVERED_ENTITIES` | 16 | 2048 | remote entities; RxO fails open past it |
| `tt_UPDATE_MAX_PARTS` | 32 | 255 | announce fragments |
| `tt_DISCOVERY_REQUEST_RETRY` / `_ATTEMPTS` | 10 ms / 4 | | seed until a round trip is timed |
| `tt_DISCOVERY_PENDING_REQUESTS` | 8 | | list requests in flight |
| `tt_LIVELINESS_MISS_THRESHOLD` | 3 | | silence = 3.5 intervals (three missed summaries) |
| `tt_LIVELINESS_LEASE_DIVISOR` | 6 | | summaries per shortest lease |
| `tt_LIVELINESS_MAX_DEFERRALS` / `_DEFER_NS` | 4 / 1 ms | | a descheduled process does not kill live peers |
| `tt_CONTEXT_MAX_LEASE_NS` | 10 s | | longest lease that holds a silent node |
| `tt_RELIABLE_RETRY_INTERVAL` | 0 (dynamic) | | non-zero = fixed |
| `tt_RELIABLE_RETRY_INITIAL` | 1 ms | | until the first round trip |
| `tt_RELIABLE_RETRY_GRANULARITY` | 0 (measured) | | G; non-zero = fixed |
| `tt_TIMER_LATENESS_INITIAL` | 100 us | | G before its first sample |
| `tt_RELIABLE_RETRY_MAX_SRTT_MULTIPLE` | 64 | | interval ceiling in max(srtt, G) |
| `tt_RELIABLE_RETRY` | 3 | | immediate resends / plain retries before back-off |
| `tt_RELIABLE_RETRY_BACKOFF_SHIFT` | 4 | | back-off to 16x (~60 requests/s when all is lost) |
| `tt_RELIABLE_STUCK_WARN_INTERVAL` | 5 s | | stuck-gap warning |
| `tt_RELIABLE_BITMAP_BITS` / `_MAX_BITS` | 256 / 4096 | 256 / 8192 | reader window; 8192 holds an 11.3 MiB sample |
| `tt_IDLE_HEARTBEAT_PERIOD` | 250 ms | | P; a 10 Hz stream never pays it; 0 = off |
| `tt_MAX_RELIABLE_HISTORY` | 64 | | rmw_tickle's and the examples' cache depth; core reads none |
| `tt_QOS_DEPTH_DEFAULT` / `tt_QOS_KEEP_ALL_DEPTH_DEFAULT` | 10 / 256 | | a zero `history.depth`: rmw's / one ACK window; per context `tt_InitOptions.qos.depth` / `keep_all_depth` |
| `tt_QOS_HISTORY_BYTES_DEFAULT` / `tt_QOS_KEEP_ALL_BYTES_DEFAULT` | 1 MiB / 512 KiB | | a zero `history.bytes`, as rmw_tickle's; per context `qos.history_bytes` / `keep_all_bytes` |
| `tt_QOS_MAX_BLOCKING_DEFAULT_NS` | 100 ms | | zero `max_blocking_ns`, per context `qos.max_blocking_ns`; a zero `reorder_slots` is the window |
| `tt_CLIENT_MAX_OUTSTANDING` | 4 | | calls per Client |
| `tt_CLIENT_CALL_WINDOW` | 8 | | answers kept per Client (2 x outstanding) |
| `tt_CALL_RETRY_INTERVAL` | 5 ms | | seed until a first answer |
| `tt_CALL_RETRY_GRANULARITY` | 0 (2 x G) | | adds the server's dispatch |
| `tt_CALL_RETRY_MAX_SRTT_MULTIPLE` | 64 | | wait ceiling |
| `tt_CALL_DEADLINE_PER_SEND` | 250 ms | | a call fails within (count + 1) x this (1 s) |
| `tt_CALL_RETRY_COUNT` | 3 | | retries |
| `tt_SERVER_CACHE_GAP_MULTIPLE` | 4 | | answer lifetime in observed retry gaps |
| `tt_SERVER_DEFERRED_RESPONSE_TIMEOUT` | 5 s | | deferred slot lifetime |
| `tt_MAX_SERVER_CACHE_COUNT` | 64 (16 FreeRTOS) | | answers kept; FreeRTOS: 12.8 calls/s shared, or 2 Clients at any rate (section 7) |
| `tt_SERVER_CACHE_ENTRY_LENGTH`, `tt_CLIENT_CACHE_LENGTH` | 2 x buffer | 8 | inline storage (rmw attaches its own) |
| `tt_MAX_SCHEDULER_LENGTH` | 128 | 512 | scheduler entries |
| `tt_SCHED_INBOX_LENGTH` | 32 | | cross-thread timer inbox |
| `tt_RECEIVE_TIMEOUT` | 100 us | | busy-poll slice, idle-socket recheck, and the receive check's interval (`poll.rx_check_ns`); per context `poll.receive_timeout` |
| `tt_RX_BATCH` | 32 (1 if buffer > control) | | datagrams per `recvmmsg()` |
| `tt_RX_CLOCK_REFRESH` | 16 | | datagrams per clock read; per context `poll.rx_clock_refresh` |
| `tt_RX_LOCK_CHUNK` | 8 | | datagrams per lock hold, bounds a publisher's wait; per context `poll.rx_lock_chunk` |
| `TT_RX_TIMER_LONG_NS` | 10 ms | | longer waits end on the `timerfd`; 0 = never |
| `TT_RX_TIMER_LONG_EXACT` | 1 | | re-arm whenever the deadline differs (0 = only earlier) |
| `TT_RX_TIMER_EDGE` | 1 | | edge-triggered `timerfd`, no `read()` |
| `TT_RX_TIMER_SLACK_NS` | 1 | | polling thread timer slack; 0 = leave it |
| `tt_HAL_RX_HINT` | AUTO (0) | | io_uring receive hint; AUTO or URING per context `socket.rx_hint`, READ compiled |
| `tt_HAL_FREERTOS_NETCONN` | 1 | | FreeRTOS netconn receive hint; 0 = BSD sockets |
| `tt_SOCKET_BUFFER_SIZE` | 1 MiB | 4 MiB | SO_SNDBUF/SO_RCVBUF request; per context `socket.buffer_size` |
| `tt_SEGMENT_ENABLED` | 1 (0 FreeRTOS) | 1 | shared-memory transport (FreeRTOS: between contexts of one image) |
| `tt_SEGMENT_BYTES` | 768 KiB (24 KiB FreeRTOS) | | ring budget: 512 (16) slots of 1472 B |
| `tt_SEGMENT_READER_WAITS` | 1 (0 FreeRTOS) | | reader may spin for writers instead of sleeping |
| `tt_HAL_FREERTOS_LOCAL_CONTEXTS` / `_SEGMENTS` | 4 / 4 | | contexts of one image that hear each other's broadcasts / segments alive |
| `tt_SEGMENT_SLOT_BYTES` | = control | | slot payload |
| `tt_SEGMENT_SLOTS` | derived (512) | | power of two |
| `tt_SEGMENT_BELL_FIFO` | 1 | | FIFO doorbell (0 = UDP) |
| `tt_SEGMENT_DRAIN_PER_POLL` | 4 x slots | | sockets not starved |
| `tt_SEGMENT_DEAD_READER_NS` | 1 s | | 2/7 of the silence, kept below it |
| `tt_SEGMENT_ATTACH_RETRY_NS` | 1 s | | a missing segment asked again, by the summary tick; per context `segment.attach_retry_ns` |
| `tt_SEGMENT_REVALIDATE_NS` | 1 s | | an attached segment's name checked again, by the summary tick; per context `segment.revalidate_ns` |
| `tt_SEGMENT_STALL_PASSES` | 1000 | | wedged-head warning |
| `tt_SEGMENT_FENCE_HOLD_NS` / `_FENCES_SEEN` | 1 ms / 8 | | fence wait / remembered |
| `tt_SEGMENT_PROBE_EVERY_MAX` | 512 | | spin re-probe ceiling, epochs |
| `tt_SAMPLE_LENDING` | 1 (0 FreeRTOS) | 1 | receive-buffer lending |
| `tt_PUBLISHER_CLAIMS` | 4 | | claimed slots one Publisher may hold at once |
| `tt_SAMPLE_RETAIN_MAX` | 16 | | samples held per context |
| `tt_RX_POOL_MAX` | 32 | | attached receive buffers |
| `tt_CONTEXT_ID_CLAIM` | 1 (0 FreeRTOS) | 1 | host-registry id claiming |
| `tt_LOCAL_DELIVERY` | 0 | 1 | in-process delivery |
| `tt_DISCOVERY_OPTIONS` | 0 | 1 | discovery range, static peers |
| `_tt_CONTEXT_PORT` | 8282 | + domain | well-known port |
| `_tt_CONTEXT_BROADCAST` | 255.255.255.255 | | set the link's directed broadcast |

Linux HAL switches, on by default: `TT_UDP_OFFLOAD`, `TT_UDP_CSUM0`, `TT_RX_NONBLOCK`, `TT_RX_DIRECT`,
`TT_RX_LAZY_TIMER`, `TT_RX_LAZY_ADAPT`; `TT_RX_URING_WAIT` defaults to the build's `tt_RX_URING_WAIT`. Each is a context option (`tt_InitOptions.socket`, `tt_SWITCH_ON` / `_OFF`) and
an environment variable (the A/B control): the variable, when set, decides (`0` off, anything else on); unset, the
option does.

## 16. Where the older documents went

- Before 2026-10-05, planning documents (`SHM_PLAN.md`, `COMPARISON.md`, `PLAN.md`, ...): `git show 3c0c505b:<old path>`.
  Source comments citing them ("SHM_PLAN 6c") resolve there.
- Before 2026-10-17, this document with its pre-registrations (L1-L4, B1-B2, hybrid steps), evidence and incidents:
  `git show 228da18d:docs/DESIGN.md`. Before 2026-10-18: `git show 0a7926a0:docs/DESIGN.md`. A cited heading or
  criterion not found here resolves there.

- Where they live now: core plans (`SHM_PLAN`, `WIRE_PLAN`, `DATAFRAG_PLAN`, ...) here; `COMPARISON` in RESULTS.md; rmw
  plans in RMW.md; perf plans in TESTING.md and RESULTS.md; `SECURITY_PLAN` in ROADMAP.md, Parked; open items in
  ROADMAP.md; `README-rmw-perf.md` is RMW_PERF_SETUP.md.

## Containers: allowing io_uring

Docker (25.0+) and Kubernetes' `RuntimeDefault` seccomp block io_uring (and Linux 6.6+ has `kernel.io_uring_disabled`);
TickLE then runs a little slower for a busy publisher. Allowing it widens the kernel surface, so decide per deployment.
TickLE needs only `io_uring_setup` and `io_uring_enter`:

```sh
curl -sSLo seccomp-default.json https://raw.githubusercontent.com/moby/moby/master/profiles/seccomp/default.json
jq '.syscalls += [{"names": ["io_uring_setup", "io_uring_enter"], "action": "SCMP_ACT_ALLOW"}]' \
    seccomp-default.json > seccomp-tickle.json
docker run --security-opt seccomp=seccomp-tickle.json ...
```

Kubernetes: `seccompProfile: {type: Localhost, localhostProfile: <path>}`. Avoid `seccomp=unconfined`.
