#!/usr/bin/env bash
# The rig performance campaign: five metrics, three frameworks, one session.
# Implements examples/perf_hil/OPTIMIZATION_PLAN.md rev 4. Read that first - this script is the
# mechanism, the plan is the reasoning, and the reading rules below come from its section 9.
#
# 12 combinations x 3 frameworks x 3 repetitions = 108 runs, ~45 min, plus ~8 min of builds. Since warm-up and
# cool-down (2026-10-06) a throughput cell sends for 2 + 5 + 2 = 9 s instead of 5 (+4 s), and a latency cell adds
# 8,192 edge round trips at 1 ms spacing, about 10-14 s on the rig (+~12 s), each edge cut at EDGE_MAX_S (20 s) on a
# slow or lossy link; the 17-cell matrix runs about 25 min
# longer in all.
# Frameworks are interleaved within each repetition so a drift during the session lands on all
# three rather than on whichever ran last.
#
# HOW TO READ IT, written before running (OPTIMIZATION_PLAN.md section 9):
#   - instrument=ok is required. A counter reading zero sets instrument=fail:<which> on the harness
#     side; idle eth0 is a measured byte-identical zero delta, so a zero byte count cannot be a quiet
#     link. Any cell without instrument=ok is VOID.
#   - The boundary gate: at N0, the CLIENT's own client.wire_role_packets_per_sample must read
#     below 1.5 ("one datagram") for all three at P1 and P2, below 1.5 for TickLE and at or above
#     2.0 for both vendors at P3, and at or above 2.0 for all three at P4. Three things about the
#     shape of that rule, all of which cost a wrong version first:
#       * it reads the role-split client metric, not wire_packets_per_sample, which counts the whole
#         interface in both directions and so carries the returning ACKNACKs on a RELIABLE publisher
#         (TickLE Dev's correction);
#       * it is a band and not an equality, because a publisher also sends heartbeats, so a correct
#         single datagram reads slightly above 1.0 and never exactly 1.0;
#       * it is a gate, not a metric to win - at P1/P2 all three are meant to read the same, and
#         calling that three-way equality a TickLE draw would be a verdict on the test design.
#     RTPS framing is spec arithmetic, not a measurement, and this is what checks it. A size that
#     misses its intended split makes that size's cross-vendor comparison VOID - the numbers are
#     still printed, with the verdict, because the observed packet count is how the right size gets
#     computed next time.
#   - A cell is also VOID with no RESULT line, a fired leftover guard, or a framework that did not
#     end drained=acked where that is expected.
#   - TickLE wins a cell only by beating BOTH vendors outside the spread of the three repetitions.
#     Inside the spread is a draw.
#   - Expected, recorded so neither reads as a surprise: TickLE should LOSE cell 6 (P4 under loss),
#     because a lost IP fragment costs it the whole datagram while RTPS retransmits one fragment.
#   - Service cells (shape S, c18-c21, appended 2026-10-21): TickLE only - DDS has no service API at the core layer,
#     so a vendor in FWS runs nothing there and prints no row. A TickLE core client calls a core server on the other
#     Pi (tickle/service_call/: latency is the call's ROUND TRIP on the client's clock, CPU and RSS per call on both
#     sides) at 1 kHz, 10 Hz and as fast as answers come, at N0, and at 1 kHz under N4 (5% loss each way). Each row is
#     read by service_cell_verdict.py, whose header is the pre-registration: sample counts first, the duplicate
#     counter's own control (probes) in every run, the shaping's own drop counters at N4, and DEFECT(dup_exec:...)
#     when the server's callback answered any call twice - the falsifier, never folded into a VOID.
#
# DRY_RUN=1 prints the plan and the tc sequence without touching the rig or holding the lock.
set -euo pipefail
# shellcheck source=examples/perf_hil/experiments/pi_checkout.sh
# shellcheck disable=SC1091 # found from the script's own path at runtime; shellcheck -x follows the source= above
. "$(dirname "${BASH_SOURCE[0]}")/pi_checkout.sh"

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PH="$(cd "$HERE/.." && pwd)"
REPO="$(cd "$PH/../.." && pwd)"
# shellcheck source=examples/perf_hil/experiments/gate_v2_lib.sh
# shellcheck disable=SC1091 # found from the script's own path at runtime; shellcheck -x follows the source= above
. "$HERE/gate_v2_lib.sh"
REPS="${REPS:-3}"
DUR="${DUR:-5}"
# Warm-up and cool-down, identical for every framework (the user, 2026-10-06; TESTING.md section 5; the defaults and
# the reasons are in tickle/common/BenchWindow.h). DUR and the latency cell's -d 10 are the MEASURED window: a
# throughput client sends for WARMUP_S + DUR + COOLDOWN_S, a latency client pings WARMUP_RTTS times EDGE_INTERVAL_S
# apart, then -d 10 at -i 0.1, then COOLDOWN_RTTS more - each edge ending early, by the same rule in every client, once
# EDGE_MAX_S seconds have passed since its first ping (2026-10-07: 8,192 round trips at the 10 ms netem delay outran
# the TickLE server's lifetime and this script's per-cell timeout). Passed explicitly, never left to the binaries' defaults, and
# read back from every RESULT line (window_void below).
WARMUP_S="${WARMUP_S:-2}"
COOLDOWN_S="${COOLDOWN_S:-2}"
WARMUP_RTTS="${WARMUP_RTTS:-4096}"
COOLDOWN_RTTS="${COOLDOWN_RTTS:-4096}"
EDGE_INTERVAL_S="${EDGE_INTERVAL_S:-0.001}"
EDGE_MAX_S="${EDGE_MAX_S:-20}"
# FWS limits the frameworks (2026-09-27): "tickle" alone for a TickLE-only A/B such as WIRE_PLAN's bundle against its
# parent, where the vendors do not change. The default is all three.
FWS="${FWS:-tickle cyclonedds fastdds}"
# INSN_COUNT (gate v2 A2, 2026-10-11): every TickLE process runs under perf stat and its RESULT line carries insn_u=
# insn_k= insn=ok (tickle/run_scenario.sh), the primary metric of a TickLE-vs-TickLE A/B. Default 1 when FWS is tickle
# alone, 0 otherwise; refused with a vendor in FWS, so no framework runs under an instrument the others do not.
if [ -z "${INSN_COUNT:-}" ]; then
    if [ "$FWS" = tickle ]; then INSN_COUNT=1; else INSN_COUNT=0; fi
fi
case "$INSN_COUNT:$FWS" in
1:tickle | 0:*) ;;
*) echo "INSN_COUNT=$INSN_COUNT with FWS='$FWS': instruction counting is for FWS=tickle only (and 0 or 1)" >&2; exit 1 ;;
esac
export INSN_COUNT
DRY_RUN="${DRY_RUN:-0}"
OUT="${OUT:-/tmp/tickle_campaign_$(date +%Y%m%d-%H%M%S).txt}"
# FAIL_FAST_FIRST_CELL=1 (2026-10-11): if the sweep's first cell gives no RESULT line at all, it stops there with a
# "FAIL FAST:" line carrying the tail of run_scenario.sh's stderr (kept in $OUT.cell_stderr, the last cell's), instead
# of running every other cell into the same VOID. Gate v2's first chains ran 3 x 6 blocks of "VOID(no RESULT line)" that
# way. campaign_ab_chain.sh sets it on its first block. Default 0: a cross-vendor campaign's first cell may be a vendor
# that does not run, which is a finding, not a broken harness.
FAIL_FAST_FIRST_CELL="${FAIL_FAST_FIRST_CELL:-0}"
CELLS_RUN=0

SSH_KEY="$HOME/.ssh/tickle_ci_ed25519"
RPI_CLIENT=10.1.1.214
RPI_SERVER=10.1.1.213
HOSTS=("$RPI_CLIENT" "$RPI_SERVER")


# --- the matrix (OPTIMIZATION_PLAN.md section 7) ------------------------------------------------
# shape|payload|qos|network|scenario|tickle_extra_args
# Q0 = RELIABLE + KEEP_ALL: -Q for TickLE, the DDS harnesses' own default.
# Q1 = BEST_EFFORT, which is a different scenario binary rather than a flag.
# Q2 = RELIABLE + KEEP_LAST 64.
# Since 2026-09-26 (COMPARISON.md 4.4, the user's instruction to re-measure with identical QoS), every
# QoS value that differed between the frameworks is passed explicitly and identically to all three by
# common_args() below, and asserted per row: the KEEP_ALL bound in samples (-N), max_blocking_time
# (-B 100), and KEEP_LAST 64 at Q2 (-K 64). Before that, Q2 gave the DDS harnesses nothing and they ran
# KEEP_ALL, so c9 was voided every time; CycloneDDS blocked for 10 s where the others blocked 100 ms;
# and the vendors held 4,000 samples of history against TickLE's 128-256.
MATRIX=(
    "T|p1|Q0|N0|reliable_throughput|-Q"
    "T|p2|Q0|N0|reliable_throughput|-Q"
    "T|p3|Q0|N0|reliable_throughput|-Q"
    "T|p4|Q0|N0|reliable_throughput|-Q"
    "T|p1|Q0|N1|reliable_throughput|-Q"
    "T|p4|Q0|N1|reliable_throughput|-Q"
    "T|p1|Q0|N3|reliable_throughput|-Q"
    "T|p1|Q1|N0|best_effort_throughput|"
    "T|p1|Q2|N0|reliable_throughput|"
    "L|p1|Q0|N0|reliable_latency|"
    "L|p2|Q0|N0|reliable_latency|"
    "L|p1|Q0|N2|reliable_latency|"
    # Appended 2026-09-30 at the user's instruction: "p1~p4 should be tested for every case, TickLE or DDS or
    # Zenoh". The matrix had reliable throughput at p1-p4 but best-effort at p1 only and latency at p1-p2 only, so
    # three of the five metrics had no large-payload row for any framework. Appended rather than inserted so every
    # existing cell keeps its number - COMPARISON and WIRE_PLAN refer to cells positionally (c1, c8, ...).
    "T|p2|Q1|N0|best_effort_throughput|"
    "T|p3|Q1|N0|best_effort_throughput|"
    "T|p4|Q1|N0|best_effort_throughput|"
    "L|p3|Q0|N0|reliable_latency|"
    "L|p4|Q0|N0|reliable_latency|"
    # Service cells (2026-10-21; header): TickLE only. Q0 here is the services default profile (RELIABLE, core's auto
    # retry schedule on both sides). The extra args are the client's rate and measured window: -r 0 is "as fast as
    # answers come" (up to tt_CLIENT_MAX_OUTSTANDING calls in flight); 10 Hz gets -d 10 so its window holds 100 calls.
    # N4 is the loss arm: 5% each way (tc_apply), where retries and kept answers are what is exercised.
    "S|p1|Q0|N0|service_call|-r 1000 -d 5"
    "S|p1|Q0|N0|service_call|-r 10 -d 10"
    "S|p1|Q0|N0|service_call|-r 0 -d 5"
    "S|p1|Q0|N4|service_call|-r 1000 -d 5"
)
# MATRIX_SPECS (2026-10-28, zenoh_fair_queue.sh) replaces the matrix above with its own cells, ';'-separated, each in
# the same shape plus an optional 7th field: arguments given to EVERY framework (e.g. "-i 0.0001" for a fixed offered
# rate), unlike the 6th, which only TickLE gets. Cell numbers then count the given list, not the matrix above.
if [ -n "${MATRIX_SPECS:-}" ]; then
    IFS=';' read -ra MATRIX <<<"$MATRIX_SPECS"
fi
# Scenarios only TickLE has (no DDS harness): built and run for tickle alone, whatever FWS says.
TICKLE_ONLY_SCENARIOS="service_call"
tickle_only() { case " $TICKLE_ONLY_SCENARIOS " in *" $1 "*) return 0 ;; esac; return 1; }
# Scenario/payload pairs that have to exist as built directories.
needed_variants() {
    local spec
    for spec in "${MATRIX[@]}"; do
        IFS='|' read -r _shape payload _qos _net scenario _extra <<<"$spec"
        echo "${scenario}_${payload}"
    done | sort -u
}

# The service cells need their bench in the commit the Pis build (each arm's own tree), and commits from before
# 2026-10-21 have none. Without CELLS the matrix then simply ends at c17 for that commit, with a note (the service cells
# are the last four, so no other cell's number moves); a CELLS that names one refuses. The commit is SHA, or origin/main
# as the build below resolves it; a PREFLIGHT_CELLS_ONLY listing without SHA lists every cell.
SERVICE_NOTE=""
svc_commit="${SHA:-}"
[ -z "$svc_commit" ] && [ "${PREFLIGHT_CELLS_ONLY:-0}" != 1 ] && svc_commit=$(git -C "$REPO" rev-parse origin/main)
if [ -n "$svc_commit" ] && ! git -C "$REPO" cat-file -e "$svc_commit:examples/perf_hil/tickle/service_call/client.c" 2>/dev/null; then
    if [ -n "${CELLS:-}" ]; then
        for i in $CELLS; do
            case "${MATRIX[$((i - 1))]:-}" in S\|*)
                echo "REFUSED: cell c$i is a service cell and ${svc_commit:0:8} has no tickle/service_call bench" >&2
                exit 1 ;;
            esac
        done
    else
        no_svc=()
        for spec in "${MATRIX[@]}"; do case "$spec" in S\|*) ;; *) no_svc+=("$spec") ;; esac; done
        SERVICE_NOTE="service cells c$((${#no_svc[@]} + 1))-c${#MATRIX[@]} left out: ${svc_commit:0:8} has no tickle/service_call bench"
        MATRIX=("${no_svc[@]}")
    fi
fi

# CELLS="1 5 3 4 6" runs only those combinations (1-based, in MATRIX order), keeping each cell's
# number so its label still matches the published c-numbers. Added 2026-09-26 to re-establish c6
# (p4 under loss) - VOID in the original campaign - without re-running all twelve.
if [ -n "${CELLS:-}" ]; then
    kept=()
    for i in $CELLS; do kept+=("${MATRIX[$((i - 1))]}"); done
    read -ra CELL_NUMS <<<"$CELLS"
    MATRIX=("${kept[@]}")
fi

# --- identical QoS for all three (COMPARISON.md 4.4) --------------------------------------------
# KEEP_ALL's bound in samples per payload shape: min(2048, floor(512 KiB / sample bytes)), which is
# what TickLE's shipped 512 KiB budget allows, so TickLE barely moves and the vendors are brought to
# the same count. Every framework's RESULT line reports it as keepall_samples=.
keepall_samples_for() {
    case "$1" in
        p1) echo 2048 ;;
        p2) echo 405 ;;
        p3) echo 368 ;;
        p4) echo 187 ;;
        *) echo "" ;;
    esac
}
common_args() { # $1 scenario, $2 payload, $3 qos
    case "$1:$3" in
        reliable_throughput:Q0) echo "-N $(keepall_samples_for "$2") -B 100" ;;
        reliable_throughput:Q2) echo "-K 64 -B 100" ;;
        *) echo "" ;;
    esac
}
# --- preflight, before the rig lock (rig_preflight.sh, 2026-10-06) -------------------------------
# Every cell shape above, run for a few seconds on this PC between two private network namespaces, each RESULT line
# checked, BEFORE the lock is taken: a harness bug then costs a minute here instead of a rig session, and a broken
# harness never holds the rig. PREFLIGHT=0 skips it. A caller that runs this script several times (campaign_ab_chain,
# fair_crosshost_remeasure) preflights once itself and passes PREFLIGHT=0. Under a lock someone else already holds it
# is skipped with a note: running it there would spend the very rig time it exists to save.
# PREFLIGHT_CELLS_ONLY=1 prints the cell specs rig_preflight.sh takes, one per line, and exits.
preflight_specs() {
    local spec shape payload qos net scenario extra _common
    for spec in "${MATRIX[@]}"; do
        # A 7th field (MATRIX_SPECS) is an -i style rate, which rig_preflight.sh replaces with its own short -d/-i.
        IFS='|' read -r shape payload qos net scenario extra _common <<<"$spec"
        # rig_preflight.sh reads N0-N3 (2026-10-28, zenoh_fair_queue.sh's cells): a lossy N5/N6 cell is preflighted at
        # N1's loss. best_effort_latency is preflighted like reliable_latency since it became that bench with
        # BEST_EFFORT (tickle/common/LatencyReliability.h), reliability= read back on every line.
        case "$net" in N5 | N6) net=N1 ;; esac
        echo "$scenario:$payload:$net:$(common_args "$scenario" "$payload" "$qos"):$extra"
    done | awk '!seen[$0]++'
}
if [ "${PREFLIGHT_CELLS_ONLY:-0}" = 1 ]; then
    preflight_specs
    exit 0
fi
if [ "$DRY_RUN" != 1 ] && [ "${RIG_LOCK_HELD_HIL:-${RIG_LOCK_HELD:-0}}" != "1" ]; then
    # Resolved once, here, so the preflight checks the very commit the rig is about to build.
    SHA="${SHA:-$(git -C "$REPO" rev-parse origin/main)}"
    export SHA
    if [ "${PREFLIGHT:-1}" != 0 ]; then
        mapfile -t pf_specs < <(preflight_specs)
        # PREFLIGHT_FWS: the frameworks rig_preflight.sh knows (it has no zenohpico arm; zenoh_fair_queue.sh preflights
        # that one with zenoh_fair_preflight.sh before calling this).
        if ! FWS="${PREFLIGHT_FWS:-$FWS}" "$HERE/rig_preflight.sh" "${pf_specs[@]}"; then
            echo "REFUSING TO TAKE THE RIG: rig_preflight.sh failed for $SHA (above). PREFLIGHT=0 overrides." >&2
            exit 1
        fi
    fi
    PREFLIGHT=0 OUT="$OUT" exec "$PH/rig_lock.sh" "${BASH_SOURCE[0]}" "$@"
fi
if [ "$DRY_RUN" != 1 ] && [ "${PREFLIGHT:-1}" != 0 ]; then
    echo "NOTE: no preflight - the rig lock was already held when this started; the caller must preflight before it" >&2
fi
: > "$OUT"
say() { echo "$*" | tee -a "$OUT"; }
ssh_h() { ssh -i "$SSH_KEY" -o BatchMode=yes -o ConnectTimeout=8 "ci@$1" "${@:2}"; }

# --- network conditions (OPTIMIZATION_PLAN.md section 6) --------------------------------------
# Applied on the client's eth0, which is also the measured and the data interface. reorder needs a
# delay to have anything to reorder against, hence N3's 1ms.
# `tc qdisc del root` legitimately fails when there is nothing to delete, so its exit status cannot
# be the check - which is why it was `|| true`, and why a real failure (no NOPASSWD for tc, the same
# shape as the sudo/tcpdump hole of 2026-09-24) would have left netem in place silently and shaped
# every later measurement on this rig, including CI's. The qdisc is read back instead.
# N4 (2026-10-21, the service cells' loss arm) shapes BOTH directions at the client's eth0, so it needs nothing on the
# server Pi (setup-rpi-tc-sudoers.sh grants tc on the client Pi only): egress netem loss 5%, as N1, and an ingress
# qdisc whose u32 filter drops 1 in 20 incoming UDP datagrams at random (gact netrand). A service loses requests one way
# and answers the other, and only a lost ANSWER makes the server serve a retry from its kept answer - the path this arm
# exists for. Every other condition removes the ingress qdisc first, and tc_netem_present() counts it as shaping.
# Each tc is its own ssh command of the plain form "sudo -n tc <args>": the Pis' sudoers grant tc alone, and
# rig_dryrun.sh's stand-in maps exactly that form (no shell operators) into its namespace.
tc_netem_present() { grep -qE 'netem|ingress' < <(ssh_h "$RPI_CLIENT" "tc qdisc show dev eth0" 2>/dev/null); }
tc_apply() {
    # The ingress drop exists only under N4; any other condition starts without it ("del" fails when there is none).
    ssh_h "$RPI_CLIENT" "sudo -n tc qdisc del dev eth0 ingress" >/dev/null 2>&1 || true
    case "$1" in
        N0) ssh_h "$RPI_CLIENT" "sudo -n tc qdisc del dev eth0 root" >/dev/null 2>&1 || true
            if tc_netem_present; then
                echo "FATAL: netem or the ingress drop still on $RPI_CLIENT eth0 after del - the rig is left shaped" >&2
                ssh_h "$RPI_CLIENT" "tc qdisc show dev eth0" >&2 || true
                return 1
            fi ;;
        N1) ssh_h "$RPI_CLIENT" "sudo -n tc qdisc replace dev eth0 root netem loss 5%" ;;
        N2) ssh_h "$RPI_CLIENT" "sudo -n tc qdisc replace dev eth0 root netem delay 10ms 2ms" ;;
        N5) ssh_h "$RPI_CLIENT" "sudo -n tc qdisc replace dev eth0 root netem loss 0.1%" ;;
        N6) ssh_h "$RPI_CLIENT" "sudo -n tc qdisc replace dev eth0 root netem loss 1%" ;;
        N3) ssh_h "$RPI_CLIENT" "sudo -n tc qdisc replace dev eth0 root netem delay 1ms reorder 5% 50%" ;;
        N4) ssh_h "$RPI_CLIENT" "sudo -n tc qdisc replace dev eth0 root netem loss 5%" || return 1
            ssh_h "$RPI_CLIENT" "sudo -n tc qdisc add dev eth0 ingress" || return 1
            ssh_h "$RPI_CLIENT" "sudo -n tc filter add dev eth0 parent ffff: protocol ip prio 1 u32 match ip protocol 17 0xff action gact ok random netrand drop 20" ||
                return 1
            # Read back, not trusted from the exit status: a kernel without the ingress qdisc or gact must stop the
            # campaign here rather than run a "loss each way" cell that lost one way.
            if ! grep -q gact < <(ssh_h "$RPI_CLIENT" "tc filter show dev eth0 ingress" 2>/dev/null); then
                echo "FATAL: N4's ingress drop is not on $RPI_CLIENT eth0 (tc filter show dev eth0 ingress has no gact)" >&2
                return 1
            fi ;;
        *)  echo "unknown network condition $1" >&2; return 1 ;;
    esac
}
tc_describe() {
    case "$1" in
        N0) echo "none" ;; N1) echo "loss 5%" ;;
        N2) echo "delay 10ms jitter 2ms" ;; N3) echo "delay 1ms reorder 5%" ;;
        N4) echo "loss 5% each way" ;;
        N5) echo "loss 0.1%" ;; N6) echo "loss 1%" ;;
    esac
}
# The shaping's own drop counters on the client's eth0, as "egress_dropped=<n> ingress_dropped=<n>": netem's and the
# ingress gact's, cumulative since each was added (a cell takes the difference over its run), 0 where none is
# installed. service_cell_verdict.py's treatment witness at N4 (R7): an arm that dropped nothing applied nothing.
tc_drop_counts() {
    local q f
    q=$(ssh_h "$RPI_CLIENT" "tc -s qdisc show dev eth0" 2>/dev/null || true)
    f=$(ssh_h "$RPI_CLIENT" "tc -s filter show dev eth0 ingress" 2>/dev/null || true)
    printf '%s %s\n' "$(tc_dropped_after netem <<<"$q")" "$(tc_dropped_after gact <<<"$f")"
}
# The first "dropped <n>" after the first line naming $1, from tc -s output on stdin; 0 when there is none.
tc_dropped_after() {
    awk -v what="$1" 'index($0, what) { seen = 1 } seen && match($0, /dropped [0-9]+/) {
        print substr($0, RSTART + 8, RLENGTH - 8); found = 1; exit } END { if (!found) print 0 }'
}
tc_drops_delta() { # $1 "<egress> <ingress>" before, $2 after -> "egress_dropped=<d> ingress_dropped=<d>"
    local b1 b2 a1 a2
    read -r b1 b2 <<<"$1"
    read -r a1 a2 <<<"$2"
    echo "egress_dropped=$((a1 - b1)) ingress_dropped=$((a2 - b2))"
}
# Not under DRY_RUN (2026-10-06): the trap ssh'es to the rig and deletes its root qdisc, and a dry run holds no lock -
# so a DRY_RUN=1 started while another campaign ran a loss cell would have removed that cell's netem mid-run.
if [ "$DRY_RUN" != 1 ]; then
    trap 'tc_apply N0 || echo "RIG LEFT SHAPED - clear it before any further measurement" >&2' EXIT
fi

# The EXIT trap covers a normal exit and SIGTERM (verified by driving a copy: SIGTERM ran the trap,
# SIGKILL did not, because SIGKILL cannot be caught). So a SIGKILLed run leaves netem behind, and
# the only place that can be caught is the start of the next one. Refusing is deliberate: silently
# clearing it would hide that some earlier run died holding the rig shaped.
if [ "$DRY_RUN" != 1 ] && tc_netem_present; then
    say "REFUSING TO START: $RPI_CLIENT eth0 already has netem (or N4's ingress drop) on it, so N0 would not be 'no shaping'."
    ssh_h "$RPI_CLIENT" "tc qdisc show dev eth0" | tee -a "$OUT"
    say "A previous run was probably SIGKILLed. Clear it and re-run:"
    say "  ssh -i $SSH_KEY ci@$RPI_CLIENT 'sudo -n tc qdisc del dev eth0 root; sudo -n tc qdisc del dev eth0 ingress'"
    exit 1
fi

say "=== campaign sweep, $(date -Is), OPTIMIZATION_PLAN.md rev 4 ==="
say "repo $(git -C "$REPO" rev-parse --short "${SHA:-origin/main}"), ${REPS} reps, -d ${DUR}, out $OUT"
say "warm-up/cool-down: throughput ${WARMUP_S}s/${COOLDOWN_S}s, latency ${WARMUP_RTTS}/${COOLDOWN_RTTS} round trips ${EDGE_INTERVAL_S}s apart, at most ${EDGE_MAX_S}s each"
say ""
say "FASTDDS_PROFILE=${FASTDDS_PROFILE:-fastdds_eth0_only.xml}"
say "TICKLE_P4_PATH=${TICKLE_P4_PATH:-frag} (p4 TickLE rows must report sample_path=${TICKLE_P4_PATH:-frag}; p1-p3 datagram)"
# TICKLE_EXTRA_CFLAGS (2026-10-10): compiler flags for TickLE's core and bench on the rig (build.sh's knob of the same
# name), for a PLACEMENT CONTROL - e.g. -falign-functions=64 given to campaign_ab_chain.sh, which then builds both arms
# under the same flag. largemsgL_l2x read client CPU +2% at p2/p3 between two builds whose executed instructions are
# equal on x86 (perf) and on aarch64 (qemu, exact; largemsg_insn_ab.sh): a gap that a neutral layout flag removes or
# reverses is placement, not work (WIRE 10.4). Only [A-Za-z0-9=_ -] is accepted, so the value survives the ssh line.
# Since gate v2 (A1, 2026-10-11) the default is the layout-stable build, TICKLE_LAYOUT_CFLAGS (gate_v2_lib.sh): every
# TickLE build this campaign publishes or an A/B decides from. TICKLE_EXTRA_CFLAGS= (set, empty) is the plain build.
# Every TickLE build runs under `bash -x` and its log is read back by build_flags_check.sh (below, after the builds): a
# build that does not show these flags on its compile lines stops the campaign before it measures anything.
layout_cflags_default
case "$TICKLE_EXTRA_CFLAGS" in
*[!A-Za-z0-9=_\ -]*)
    echo "TICKLE_EXTRA_CFLAGS may hold only [A-Za-z0-9=_ -]: '$TICKLE_EXTRA_CFLAGS'" >&2
    exit 1
    ;;
esac
say "TICKLE_EXTRA_CFLAGS='$TICKLE_EXTRA_CFLAGS' (TickLE core and bench; empty: the plain build)"
say "INSN_COUNT=$INSN_COUNT (perf stat instructions:u/k on every TickLE process; 1 only with FWS=tickle)"
say "--- plan: ${#MATRIX[@]} combinations x [$FWS] x ${REPS} reps (scenarios $TICKLE_ONLY_SCENARIOS: TickLE only) ---"
i=0
for spec in "${MATRIX[@]}"; do
    IFS='|' read -r shape payload qos net scenario extra common_extra <<<"$spec"
    i=$((i + 1))
    say "$(printf '%2d  %s  %-2s  %-2s  %-24s  %-22s  %s%s' \
        "$i" "$shape" "$payload" "$qos" "$scenario" "$(tc_describe "$net")" "${extra:-(no extra args)}" \
        "${common_extra:+  all frameworks: $common_extra}")"
done
say ""
[ -z "$SERVICE_NOTE" ] || say "NOTE: $SERVICE_NOTE"
say "--- variants to build: $(needed_variants | paste -sd' ') ---"
if [ "$DRY_RUN" = 1 ]; then
    say "DRY_RUN=1: nothing was run, the rig was not touched and no lock was taken."
    exit 0
fi

# --- build every variant once, up front (section 7's time budget depends on this) ---------------
# SHA=<full sha> pins the build (2026-09-26), for runs queued behind others while main keeps moving.
SHA="${SHA:-$(git -C "$REPO" rev-parse origin/main)}"
say "FWS=$FWS"
say "--- deploying $SHA and building $(needed_variants | wc -l) variant(s) x 3 frameworks on both rpis ---"
VARIANTS="$(needed_variants | paste -sd' ')"
# A case pattern of the TickLE-only scenarios, for the remote loops below: no DDS harness exists to build or look for.
TO_PAT="${TICKLE_ONLY_SCENARIOS// /|}"
# `wait` with no arguments returns 0 however the background jobs ended, so a BUILD FAILED on either
# rpi would print and the sweep would carry on through 108 cells against a stale or missing build.
# Each PID is waited on individually, and then the binaries are checked for existence - the exit
# code says the builder thinks it succeeded, the check says the binaries are there.
pids=()
for host in "${HOSTS[@]}"; do
    ssh_h "$host" "set -e
cd ~/tickle && $(pi_checkout "$SHA") && git clean -fdqx -e install -e build -e log
cd examples/perf_hil
for v in $VARIANTS; do
  scen=\${v%_p[0-9]}; size=\${v##*_}
  for fw in $FWS; do
    case \$scen in $TO_PAT) [ \$fw = tickle ] || continue ;; esac
    x=; [ \$fw = tickle ] && x='bash -x'
    (cd \$fw && TICKLE_P4_PATH=${TICKLE_P4_PATH:-frag} TICKLE_EXTRA_CFLAGS='$TICKLE_EXTRA_CFLAGS' \$x ./build.sh \$scen \$size >/tmp/campaign_build_\${fw}_\$v.log 2>&1) \
      || { echo \"BUILD FAILED: \$fw \$scen \$size\"; tail -8 /tmp/campaign_build_\${fw}_\$v.log; exit 1; }
  done
done
echo \"built on \$(hostname) at \$(git -C ~/tickle rev-parse --short HEAD)\"" &
    pids+=($!)
done
build_failed=0
for pid in "${pids[@]}"; do wait "$pid" || build_failed=1; done
[ "$build_failed" = 0 ] || { say "BUILD FAILED on at least one rpi - see the output above. Not running."; exit 1; }

# The binaries themselves, independent of any exit code. A DDS harness that has never been compiled
# anywhere (true of these sources until this runs) fails here rather than turning into 108 void cells.
# One ssh per host, not one per binary: the list is built remotely. run_scenario.sh in all three
# frameworks runs `./client`/`./server` from ~/tickle/examples/perf_hil/<fw>/<scenario>_<pN>/, so
# these are the exact paths the sweep is about to execute, not a guess at what a build emits.
missing=""
for host in "${HOSTS[@]}"; do
    absent="$(ssh_h "$host" "for v in $VARIANTS; do for fw in $FWS; do
  case \${v%_p[0-9]} in $TO_PAT) [ \$fw = tickle ] || continue ;; esac
  for b in client server; do d=~/tickle/examples/perf_hil/\$fw/\$v/\$b
    [ -x \"\$d\" ] || echo \"\$fw/\$v/\$b\"; done; done; done" 2>&1)"
    [ -z "$absent" ] || missing+="$host: $(tr '\n' ' ' <<<"$absent")"
done
[ -z "$missing" ] || { say "MISSING BINARIES after a build that reported success: $missing"; exit 1; }
say "all binaries of $(wc -w <<<"$VARIANTS") variant(s) x [$FWS] present on both rpis (TickLE-only: $TICKLE_ONLY_SCENARIOS)"
# The TickLE builds' own record of their flags (gate v2 A1): each traced build log is copied back beside $OUT and read by
# build_flags_check.sh - the flags on the bench's compile lines and in the core prefix it linked. A build that does not
# show TICKLE_EXTRA_CFLAGS stops the campaign here; one "build flags verified" line per host and variant is the record
# campaign_ab_chain.sh checks every block against. The compiler and its default alignments are recorded with them.
case " $FWS " in *" tickle "*)
    for host in "${HOSTS[@]}"; do
        say "compiler on $host: $(ssh_h "$host" 'gcc --version | head -1; gcc -O2 -Q --help=optimizers | grep -E "falign-(functions|loops|jumps)=" | tr -s " \t" " "' 2>&1 | tr '\n' ';')"
        for v in $VARIANTS; do
            blog="$OUT.build_${host##*.}_$v.log"
            ssh_h "$host" "cat /tmp/campaign_build_tickle_$v.log" >"$blog" 2>/dev/null || true
            if ! verified=$("$HERE/build_flags_check.sh" "$blog" "$TICKLE_EXTRA_CFLAGS"); then
                say "FATAL build flags: $host $v does not show TICKLE_EXTRA_CFLAGS='$TICKLE_EXTRA_CFLAGS': $verified ($blog). Not running."
                exit 1
            fi
            say "build flags verified: $host $v TICKLE_EXTRA_CFLAGS='$TICKLE_EXTRA_CFLAGS' ($verified)"
        done
    done ;;
esac
say "client at $(ssh_h "$RPI_CLIENT" 'git -C ~/tickle rev-parse --short HEAD'), server at $(ssh_h "$RPI_SERVER" 'git -C ~/tickle rev-parse --short HEAD')"

# --- leftover guard: identify by /proc/PID/exe, never by a name pattern (CLAUDE.md rule 3) ------
rig_leftovers() {
    local host out=""
    for host in "${HOSTS[@]}"; do
        # shellcheck disable=SC2016 # expanded on the rpi, not here
        out+=$(ssh_h "$host" '
            for d in /proc/[0-9]*; do
                e=$(readlink "$d/exe" 2>/dev/null) || continue
                case "$e" in */tickle/examples/perf_hil/*/client|*/tickle/examples/perf_hil/*/server)
                    fw=${e%/*/*}; fw=${fw##*/}; printf "%s:%s:%s " "$(hostname)" "$fw" "${d#/proc/}";;
                esac
            done' 2>/dev/null)
    done
    printf '%s' "$out"
}
wait_rig_quiet() {
    local left _
    for _ in $(seq 1 30); do
        left=$(rig_leftovers); [ -z "$left" ] && { echo none; return 0; }
        sleep 1
    done
    echo "$left"
}

# Did this row run with the QoS common_args() asked for? Returns a VOID reason, or nothing.
# case patterns only: a grep that matches nothing inside $(...) ends the sweep silently under
# set -euo pipefail, which is how this script died at c8 on 2026-09-26.
qos_identity_void() { # $1 scenario, $2 payload, $3 qos, $4 fw, $5 result line
    # zenoh-pico (a REFERENCE column, zenoh_fair_queue.sh) has none of the DDS QoS settings to echo. What its row must
    # state instead is the transport: TCP for every reliable_* cell (its only real reliability), UDP multicast for
    # best_effort_*. A reliable row without transport=tcp would be a best-effort number wearing a reliable label.
    if [ "$4" = zenohpico ]; then
        case "$1:$5" in
            reliable_*:*"transport=tcp"*) ;; best_effort_*:*"transport=udp_multicast"*) ;;
            *) echo "zenohpico_transport" ;;
        esac
        return 0
    fi
    # The latency benches report the reliability their endpoints were created with, read back from the endpoints
    # (tickle/common/LatencyReliability.h; every TickLE line, the DDS clients'). A best_effort_latency row must say
    # best_effort and nothing else, or it measured RELIABLE under a best-effort label. A reliable_latency row from a
    # commit before the field carries none and passes; one that carries it must say reliable. No spaces in a reason:
    # campaign_summary.py reads the verdict as one token.
    case "$1:$5" in
        best_effort_latency:*"reliability=reliable"* | best_effort_latency:*"reliability=mixed"* | \
            best_effort_latency:*"reliability=unreadable"*) echo "reliability_not_best_effort"; return 0 ;;
        best_effort_latency:*"reliability=best_effort"*) ;;
        best_effort_latency:*) echo "no_reliability_field"; return 0 ;;
        reliable_latency:*"reliability=best_effort"* | reliable_latency:*"reliability=mixed"* | \
            reliable_latency:*"reliability=unreadable"*) echo "reliability_not_reliable"; return 0 ;;
    esac
    [ "$1" = reliable_throughput ] || return 0
    case "$5" in *"max_blocking_ms=100.000"*) ;; *) echo "max_blocking_ms not 100"; return 0 ;; esac
    if [ "$3" = Q0 ]; then
        local n
        n=$(keepall_samples_for "$2")
        case "$5" in *"keepall_samples=$n "*|*"keepall_samples=$n") ;; *) echo "keepall_samples not $n"; return 0 ;; esac
        if [ "$4" = tickle ]; then
            case "$5" in *"keepall_bound_samples=$n "*|*"keepall_bound_samples=$n") ;; *) echo "keepall_bound_samples not $n"; return 0 ;; esac
        fi
    elif [ "$3" = Q2 ]; then
        if [ "$4" = tickle ]; then
            case "$5" in *"keep_all=0"*) ;; *) echo "TickLE not KEEP_LAST"; return 0 ;; esac
            case "$5" in *"reliable_depth=64 "*) ;; *) echo "TickLE depth not 64"; return 0 ;; esac
        else
            case "$5" in *"keep_last_depth=64"*) ;; *) echo "keep_last_depth not 64"; return 0 ;; esac
        fi
    fi
    return 0
}

# The warm-up and cool-down every framework gets, identically (see WARMUP_S above). Throughput is windowed in seconds
# of sender time, latency in round trips; run_scenario.sh forwards the same arguments to the server.
window_args() { # $1 shape
    if [ "$1" = L ]; then
        echo "-W $WARMUP_RTTS -C $COOLDOWN_RTTS -I $EDGE_INTERVAL_S -T $EDGE_MAX_S"
    else
        echo "--warmup-s $WARMUP_S --cooldown-s $COOLDOWN_S"
    fi
}
# Did every role of this row exclude the warm-up and cool-down it was given, and measure something in between?
# Returns a VOID reason, or nothing. window=fail (nothing measured) and a missing window= field both void the row: a
# statistic over an empty window, or over the whole run, is not the figure this campaign publishes.
window_void() { # $1 shape, $2 result line(s)
    case "$2" in *"window=fail"*)
        grep -oE 'window=fail:[a-z_]+' <<<"$2" | head -1 || true
        return 0 ;;
    esac
    if [ "$1" = L ]; then
        case "$2" in *"window=ok"*) ;; *) echo "no window= field"; return 0 ;; esac
        # Each edge is WARMUP_RTTS (COOLDOWN_RTTS) round trips, or fewer when EDGE_MAX_S ended it - which the line must say
        # (warmup_end=time), with the bound it was given. An edge that is neither ("open": interrupted) voids the row.
        local want_max
        want_max=$(printf 'edge_max_s=%.3f' "$EDGE_MAX_S")
        case "$2" in *"$want_max "*) ;; *) echo "not $want_max"; return 0 ;; esac
        case "$2" in *"warmup=$WARMUP_RTTS "*"warmup_end=count "*|*"warmup_end=time "*) ;;
            *) echo "warmup neither $WARMUP_RTTS round trips nor ended by time"; return 0 ;; esac
        case "$2" in *"cooldown=$COOLDOWN_RTTS "*"cooldown_end=count "*|*"cooldown_end=time "*) ;;
            *) echo "cooldown neither $COOLDOWN_RTTS round trips nor ended by time"; return 0 ;; esac
        return 0
    fi
    local roles windows edges want
    roles=$(grep -oE 'role=[a-z]+' <<<"$2" | wc -l || true)
    windows=$(grep -oF 'window=ok' <<<"$2" | wc -l || true)
    want=$(printf 'warmup_s=%.3f cooldown_s=%.3f' "$WARMUP_S" "$COOLDOWN_S")
    edges=$(grep -oF "$want" <<<"$2" | wc -l || true)
    if [ "$roles" -eq 0 ] || [ "$windows" -ne "$roles" ]; then
        echo "window=ok on $windows of $roles roles"
    elif [ "$edges" -ne "$roles" ]; then
        echo "$want on $edges of $roles roles"
    fi
    return 0
}

# --- one cell --------------------------------------------------------------------------------
# $1 combination number, $2 shape, $3 payload, $4 qos, $5 network, $6 scenario, $7 extra, $8 fw, $9 rep
cell() {
    local num=$1 shape=$2 payload=$3 qos=$4 net=$5 scenario=$6 extra=$7 fw=$8 rep=$9
    # A scenario only TickLE has: nothing to run for a vendor, and no row (the header says so).
    if tickle_only "$scenario" && [ "$fw" != tickle ]; then return 0; fi
    local left; left=$(wait_rig_quiet)
    local args="-d $DUR"
    [ "$shape" = L ] && args="-i 0.1 -d 10"
    # A service cell's rate and measured window are its matrix args (-r, -d), which come first below.
    [ "$shape" = S ] && args=""
    args="$args $(window_args "$shape")"
    # The QoS all three get, identically and explicitly (see the matrix header).
    local common
    common=$(common_args "$scenario" "$payload" "$qos")
    [ -n "$common" ] && args="$common $args"
    # TickLE's extra args select KEEP_ALL; the DDS harnesses have it as their default (section 5).
    [ "$fw" = tickle ] && [ -n "$extra" ] && args="$extra $args"
    # A MATRIX_SPECS cell's 7th field goes to every framework alike (an offered rate, say).
    [ -n "${CELL_COMMON:-}" ] && args="$CELL_COMMON $args"
    local res raw nlines ninsn drops_before="" tc_fields=""
    # A service cell reads the shaping's drop counters around its run (service_cell_verdict.py R7).
    [ "$shape" = S ] && drops_before=$(tc_drop_counts)
    # shellcheck disable=SC2086 # $args is deliberately word-split into the harness's argv
    raw=$(cd "$PH/$fw" && timeout 180 ./run_scenario.sh "${scenario}_${payload}" $args 2>"$OUT.cell_stderr" | grep '^RESULT:' || true)
    [ "$shape" = S ] && tc_fields=$(tc_drops_delta "$drops_before" "$(tc_drop_counts)")
    res=$(tr '\n' ' ' <<<"$raw" | sed -E 's/RESULT: framework=[a-z]+ scenario=[a-z_0-9]+ //g; s/ +$//' || true)
    # The treatment as it was applied, on the row itself. At the end: campaign_summary.py gives text before the first
    # role= to the client, and a chunk there would take the client's place.
    [ -n "$tc_fields" ] && [ -n "$res" ] && res="$res $tc_fields"
    local verdict=ok
    [ -n "$res" ] || verdict="VOID(no RESULT line)"
    # Gate v2 A2: under INSN_COUNT=1 every TickLE RESULT line (client and server) must carry its counts. A line without
    # them could not be counted, and is VOID rather than a row the primary metric silently skips.
    if [ "$fw" = tickle ] && [ "$INSN_COUNT" = 1 ] && [ -n "$res" ]; then
        nlines=$(grep -c '^RESULT:' <<<"$raw" || true)
        ninsn=$(grep -o ' insn=ok' <<<"$raw" | wc -l || true)
        [ "$nlines" -ge 2 ] && [ "$ninsn" = "$nlines" ] ||
            verdict="VOID(insn:$ninsn/${nlines}_lines_counted:$(grep -oE 'insn=fail:[a-z_]+' <<<"$raw" | head -1 || true))"
    fi
    [ "$left" = none ] || verdict="VOID(leftover $left)"
    # Every TickLE figure published before 2026-09-26 was an -O0 core against -O2 DDS packages.
    # A TickLE row that does not state core_build=release is void, not assumed.
    if [ "$fw" = tickle ] && [ -n "$res" ]; then
        case "$res" in *core_build=release*) ;; *) verdict="VOID(core_build not release)" ;; esac
    fi
    if [ -n "$res" ] && [ "$verdict" = ok ]; then
        local qv
        qv=$(qos_identity_void "$scenario" "$payload" "$qos" "$fw" "$res")
        [ -z "$qv" ] || verdict="VOID(qos: $qv)"
    fi
    if [ -n "$res" ] && [ "$verdict" = ok ]; then
        local wv
        wv=$(window_void "$shape" "$res")
        # No spaces in the verdict: campaign_summary.py reads it as one \S+ token, and a line it cannot parse is
        # dropped rather than counted as VOID.
        [ -z "$wv" ] || verdict="VOID(window:${wv// /_})"
    fi
    # FastDDS's XML profile (2026-09-26): shipped, or with maxMessageSize tuned per the user's decision.
    # Only reliable_throughput prints transport_profile=; a row that ran the other profile is void.
    if [ "$fw" = fastdds ] && [ "$scenario" = reliable_throughput ] && [ -n "$res" ] && [ "$verdict" = ok ]; then
        case "$res" in *"transport_profile=${FASTDDS_PROFILE:-fastdds_eth0_only.xml}"*) ;;
            *) verdict="VOID(transport_profile not ${FASTDDS_PROFILE:-fastdds_eth0_only.xml})" ;; esac
    fi
    # sample_path= (e9be3434) says how TickLE carried a sample: one datagram, DATA_FRAG, or one
    # datagram split by the kernel. p1-p3 must say datagram - anything else means the fragmentation
    # path was entered where nothing needs fragmenting, which DATAFRAG_PLAN section 5 item 5 calls a
    # defect. p4 must say whatever TICKLE_P4_PATH built, so an ipfrag comparison arm cannot silently
    # run the frag build (the rig build did not pass TICKLE_P4_PATH until this change).
    if [ "$fw" = tickle ] && [ -n "$res" ] && [ "$verdict" = ok ]; then
        want=datagram
        [ "$payload" = p4 ] && want="${TICKLE_P4_PATH:-frag}"
        case "$res" in *"sample_path=$want"*) ;; *) verdict="VOID(sample_path not $want)" ;; esac
    fi
    # reorder_slots= (2026-09-26): the TickLE server hands core as many reorder slots as its tracking
    # window, mirroring rmw_tickle. A row whose slots differ from its window measured the old 4096-slot
    # ring, whose resident size under loss is the ring and not the product.
    #
    # Only reliable_throughput's server has a reorder buffer, so only its rows are checked. The first
    # version ran this on every TickLE row, and under `set -euo pipefail` a grep that finds nothing
    # inside $(...) exits the whole sweep without a word: the 2026-09-26 12-cell campaign died that
    # way at c8 (best_effort_throughput, which has no window_samples=), and three runs queued behind
    # it waited for a "=== done" that never came. Every grep here is `|| true` for that reason.
    if [ "$fw" = tickle ] && [ "$scenario" = reliable_throughput ] && [ -n "$res" ] && [ "$verdict" = ok ]; then
        ws=$(grep -oE 'window_samples=[0-9]+' <<<"$res" | head -1 | cut -d= -f2 || true)
        rs=$(grep -oE 'reorder_slots=[0-9]+' <<<"$res" | head -1 | cut -d= -f2 || true)
        if [ -z "$rs" ] || [ "$rs" != "$ws" ]; then
            verdict="VOID(reorder_slots ${rs:-absent} != window ${ws:-absent})"
        fi
    fi
    case "$res" in *instrument=ok*) ;; *instrument=fail*) verdict="VOID($(grep -oE 'instrument=fail:[a-z,]+' <<<"$res" | head -1))" ;;
        *) [ -n "$res" ] && verdict="VOID(no instrument= field)" ;; esac
    # A service cell is read by service_cell_verdict.py (its header is the pre-registration). DEFECT - a call the
    # server's callback answered twice - replaces any verdict, a VOID included: it is a finding about the code and
    # must not read as "could not look". Otherwise its VOID applies to a row that was ok so far.
    if [ "$shape" = S ] && [ -n "$res" ]; then
        local sv
        sv=$(python3 "$HERE/service_cell_verdict.py" --net "$net" --args "$args" --tc "$tc_fields" <<<"$raw" 2>&1 ||
            true)
        case "$sv" in
        DEFECT\(*) verdict=$sv ;;
        ok) ;;
        VOID\(*) [ "$verdict" = ok ] && verdict=$sv ;;
        *) [ "$verdict" = ok ] && verdict="VOID(service_cell_verdict:unreadable)" ;;
        esac
    fi
    say "$(printf 'c%-2s %s %-2s %-2s %-22s %-10s rep%s | %s | %s' \
        "$num" "$shape" "$payload" "$qos" "$(tc_describe "$net")" "$fw" "$rep" "$verdict" "${res:-none}")"
    if [ "$FAIL_FAST_FIRST_CELL" = 1 ] && [ "$CELLS_RUN" = 0 ] && [ -z "$res" ]; then
        say "FAIL FAST: the first cell (c$num $fw rep$rep) gave no RESULT line; not running the rest." \
            "run_scenario.sh stderr (tail): $(tail -5 "$OUT.cell_stderr" 2>/dev/null | tr '\n' ' ' | cut -c1-600)"
        exit 3
    fi
    CELLS_RUN=$((CELLS_RUN + 1))
}

say ""
say "--- runs ---"
current_net=""
for rep in $(seq 1 "$REPS"); do
    num=0
    idx=0
    for spec in "${MATRIX[@]}"; do
        IFS='|' read -r shape payload qos net scenario extra common_extra <<<"$spec"
        CELL_COMMON=${common_extra:-}
        num=$((num + 1))
        [ -n "${CELLS:-}" ] && num="${CELL_NUMS[$idx]}"
        idx=$((idx + 1))
        if [ "$net" != "$current_net" ]; then
            tc_apply "$net"; current_net="$net"
            say "  [tc: $(tc_describe "$net")]"
        fi
        # The frameworks' order rotates by one every cell and every repetition (fairness audit, 2026-10-05): it was
        # always tickle, cyclonedds, fastdds, so whichever ran first in a cell always ran on a rig that had idled
        # through the tc change, and the last always followed the other two. Rotating spreads both over all three.
        read -ra fws <<<"$FWS"
        shift_by=$(((rep - 1 + idx - 1) % ${#fws[@]}))
        for k in "${!fws[@]}"; do
            fw=${fws[$(((k + shift_by) % ${#fws[@]}))]}
            cell "$num" "$shape" "$payload" "$qos" "$net" "$scenario" "$extra" "$fw" "$rep"
        done
    done
done
tc_apply N0
say ""
say "=== done $(date -Is); tc restored. Summarise with campaign_summary.py, then read against section 9. ==="
