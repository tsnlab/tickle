#!/usr/bin/env bash
# s6_transport_cells.sh - S6's paired transport cells: for each framework, does shared memory actually carry the
# samples, and does the framework's own account of that agree with an instrument it does not control?
#
# WHY PAIRED ARMS. RMW_GAPS_PLAN's S6 settled on the loopback interface's packet counter as the witness, because a
# framework's introspection reports what it was CONFIGURED with and not what it DID. The validation run
# (s6_witness_check.sh, 2026-09-30) then refused the absolute bands that design had guessed, for two reasons worth
# more than the thresholds were: on `lo` a datagram is counted leaving AND arriving, so the kernel-path baseline is
# 2.0 packets per sample rather than 1.0; and the shared-memory arm is not 0, because a transport that moves data
# through a ring still signals over the socket (the doorbell). So the witness is a RATIO against the same cell's own
# kernel-path arm, and a cell without that arm has no denominator and is not a measurement.
#
#   ratio = median(ON  wire_packets_per_sample) / median(OFF wire_packets_per_sample)
#     <= 0.25  the data went through shared memory; what remains on the interface is control traffic
#     >= 0.75  the kernel carried the data, whatever the configuration claimed
#     between  the arm did not use one transport -> VOID, and the row says that instead of averaging two paths
#
# IDENTITY, MATCHED TO WHAT CAN ACTUALLY FAIL ON EACH FRAMEWORK. These are not the same check twice:
#   tickle  - the arms differ by -Dtt_SEGMENT_ENABLED=0, so the two BINARIES must differ. Identical binaries mean
#             the flag never reached the compiler, and "no difference" would be true for the wrong reason.
#   fastdds - the arms differ by an XML profile and come out of ONE binary, so the binary says nothing. The RESULT
#             line's transport_profile= must name the file that arm intended. If the environment did not arrive,
#             both arms run the same configuration and a null result reads as "shared memory did nothing".
# The identity check asks "did the configuration I intended apply?". The witness asks "which transport carried the
# samples?". A framework can pass the first and fail the second - that is the whole reason S6 exists.
#
# CROSS-CHECK, AND IT APPLIES ONLY TO US. tx_shm is a counter we wrote; the loopback counter is not. On the tickle
# cell the two are independent measurements of one fact and must agree:
#   tx_shm share high  AND witness ratio >= 0.75  ->  our counter is lying     -> VOID, naming the counter
#   tx_shm share low   AND witness ratio <= 0.25  ->  the witness is lying     -> VOID, naming the witness
# Either disagreement is a finding about an instrument, not about a transport. This is the only part of S6 that can
# catch a defect in something this project built, which is why it is here and not optional.
#
# CYCLONEDDS IS REFUSED, NOT SKIPPED. Its shared-memory path needs iox-roudi running (/opt/ros/jazzy/bin/iox-roudi
# is present on the rig). Without the daemon CycloneDDS does not fail - it uses its network path and its config still
# says SharedMemory is enabled, which is exactly the configuration-read this design exists to avoid. So this script
# refuses that cell with a message rather than measuring the network path and labelling it shared memory. Building
# the daemon's lifecycle is the named next step in RMW_GAPS_PLAN's S6 section.
#
# COST AND DELIVERY (2026-10-06, ROADMAP "Fill COMPARISON 1a's empty cells"). Every recorded repetition now carries,
# for every framework and both arms, what each process cost and what arrived - not only the client's send rate:
#   - the client's RESULT line (its own utime/stime, cpu_s_per_Msample, peak_rss_kb, win_send_mbps), as before;
#   - the server's own RESULT line. The DDS servers used to be stopped with TERM, which they do not handle, so they
#     never printed one: no vendor's delivered count or receiver CPU had ever reached this file. They are stopped with
#     INT now (TERM only if INT has not ended them in 10 s), as s6_witness_check.sh stops TickLE's;
#   - arm=<A> PROC: the server's CPU and VmHWM read from /proc just before it is stopped (proc_snap.sh, the process
#     identified by /proc/PID/exe). One instrument for every framework's server, including the latency servers, of
#     which only TickLE's prints a RESULT line and none prints BenchStats fields;
#   - arm=ON ROUDI: on CycloneDDS's ON arm, iox-roudi's CPU over the repetition (a /proc reading after it reported
#     ready and another after the server stopped, so it brackets both applications' whole lives) and its VmHWM, VmRSS
#     and RssShmem at the end, with its start-up CPU apart. CycloneDDS's shared-memory transport is that daemon plus
#     the two processes; RESULTS S11/S13 compared against FastDDS only because the daemon was not counted.
# The verdict block prints them per framework and arm (s6_reps.py says exactly what each figure is), beside the
# witness. The DELIVERED rate is the server's win_recv_mbps, printed beside the client's win_send_mbps.
#
# BE_HISTORY=<depth> (best_effort_throughput only): passes -K <depth> to client AND server of every framework - the
# vendors' writer and reader run KEEP_LAST <depth>, TickLE echoes it (it has no history cache; BenchHistory.h). Unset,
# nothing is passed and each product runs its default (KEEP_LAST 1 on both vendors), as every published S1-S3 row did.
# Which depth is fair is the user's decision (ROADMAP); whatever is chosen, every RESULT line must echo
# history_arg=<what was asked>, and a repetition whose client or server does not is not recorded.
#
# INTERLEAVED (2026-10-18): every framework is built once up front, then rep r runs each framework once, in an order
# rotated by r-1 (A B C, B C A, C A B), so a drift over the session lands on every framework alike. Each turn prints
# "--- rep <r>/<REPS> order <k>/<n> framework=<fw> ---". Until then each framework's reps ran back to back.
#
# Usage: s6_transport_cells.sh            Output: $OUT (default ~/rig_results_safe/s6_transport_cells.txt)
#   FRAMEWORKS="tickle fastdds"  REPS=3  DUR=5  SCEN=reliable_throughput  SIZE=p1  SHA=<sha>  BE_HISTORY=<depth>
#
# OUT defaults to a path on DISK, not /tmp: /tmp here is tmpfs, and the reboot of 2026-09-30 23:54 took a running
# measurement's output with it. A location is not a durability property.
#
# S6_ANALYSE_ONLY=1 runs the verdict block against an $OUT that already exists and touches no host and no lock. It is
# here so the verdicts can be shown to DECIDE - fed an arm pair that must pass and pairs that must each be refused,
# they have to disagree. The same code path, not a copy of it: a copy drifts and then tests itself.
set -uo pipefail
# shellcheck source=examples/perf_hil/experiments/pi_checkout.sh
# shellcheck disable=SC1091 # found from the script's own path at runtime; shellcheck -x follows the source= above
. "$(dirname "${BASH_SOURCE[0]}")/pi_checkout.sh"
# Not pinned by default (2026-10-05, the user's rule): the old taskset -c 1 / -c 2 put each process on ONE core, which
# squeezes the multi-threaded DDS processes and suits single-threaded TickLE. PIN_SERVER="taskset -c 1"
# PIN_CLIENT="taskset -c 2" reproduce those runs for the labelled note beside the unpinned headline.
export PIN_SERVER="${PIN_SERVER:-}" PIN_CLIENT="${PIN_CLIENT:-}"
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
ANALYSE_ONLY=${S6_ANALYSE_ONLY:-0}
# Checked before the lock is taken: a mistyped depth must not hold the rig.
BE_HISTORY=${BE_HISTORY:-}
HISTORY_ARGS=""
if [ -n "$BE_HISTORY" ]; then
    case "$BE_HISTORY" in
    '' | *[!0-9]* | 0*) echo "BE_HISTORY='$BE_HISTORY' is not a positive integer" >&2; exit 2 ;;
    esac
    if [ "${SCEN:-reliable_throughput}" != best_effort_throughput ]; then
        echo "BE_HISTORY applies to SCEN=best_effort_throughput only (the RELIABLE cells' -K already means KEEP_LAST" >&2
        echo "instead of their KEEP_ALL baseline); refusing rather than changing a RELIABLE cell's QoS." >&2
        exit 2
    fi
    HISTORY_ARGS="-K $BE_HISTORY"
fi
# INSN_COUNT (gate v2 A2, 2026-10-11): 1 runs the tickle cell's client and server, both arms, under perf stat
# (s6_witness_check.sh), and each of their RESULT lines carries insn_u= insn_k= insn=ok or insn=fail:<why>. As
# campaign_sweep.sh: default 1 when FRAMEWORKS is tickle alone, 0 otherwise, and refused with a vendor in FRAMEWORKS -
# no framework runs under an instrument the others do not. Checked here, before the lock.
if [ -z "${INSN_COUNT:-}" ]; then
    if [ "${FRAMEWORKS:-tickle fastdds cyclonedds}" = tickle ]; then INSN_COUNT=1; else INSN_COUNT=0; fi
fi
case "$INSN_COUNT:${FRAMEWORKS:-tickle fastdds cyclonedds}" in
1:tickle | 0:*) ;;
*)
    echo "INSN_COUNT=$INSN_COUNT with FRAMEWORKS='${FRAMEWORKS:-tickle fastdds cyclonedds}': instruction counting is" \
        "for FRAMEWORKS=tickle only (and 0 or 1)" >&2
    exit 2
    ;;
esac
export INSN_COUNT
# What every BEST_EFFORT RESULT line must echo (BenchHistory.h); empty for the other scenarios, which print none.
WANT_HISTORY=""
[ "${SCEN:-reliable_throughput}" = best_effort_throughput ] && WANT_HISTORY="history_arg=${BE_HISTORY:-default}"
if [ "$ANALYSE_ONLY" != 1 ]; then
    export RIG_LOCK_SCOPE=hil
    if [ "${RIG_LOCK_HELD_HIL:-0}" != "1" ]; then
        # Preflight (rig_preflight.sh, 2026-10-06): this cell's shape, every framework, both processes in one private
        # namespace sharing a private /dev/shm, checked on this PC BEFORE the lock is taken. PREFLIGHT=0 skips it; a
        # caller holding the lock (fair_samehost_remeasure.sh) preflights all its cells itself, before taking it.
        if [ "${PREFLIGHT:-1}" != 0 ]; then
            SHA=${SHA:-$(git -C "$REPO" rev-parse --short HEAD)}
            export SHA
            if ! PREFLIGHT_TOPO=samens FWS="${FRAMEWORKS:-tickle fastdds cyclonedds}" \
                "$REPO/examples/perf_hil/experiments/rig_preflight.sh" \
                "${SCEN:-reliable_throughput}:${SIZE:-p1}:N0:${CLI_ARGS:-} $HISTORY_ARGS:-Q"; then
                echo "REFUSING TO TAKE THE RIG: rig_preflight.sh failed (above). PREFLIGHT=0 overrides." >&2
                exit 1
            fi
        fi
        export PREFLIGHT=0
        exec "$REPO/examples/perf_hil/rig_lock.sh" "$0" "$@"
    fi
    export RIG_LOCK_HELD_HIL=1   # so the tickle cell's own harness does not take the lock again
fi

FRAMEWORKS=${FRAMEWORKS:-"tickle fastdds cyclonedds"}
REPS=${REPS:-3}
DUR=${DUR:-5}
SCEN=${SCEN:-reliable_throughput}
# Extra client arguments, passed through to every framework's client so all three get the SAME ones.
# Why this exists (2026-10-02): DUR means different things in the two scenarios. In reliable_throughput, DUR=5 is
# five seconds of millions of samples; in reliable_latency the client pings once a second, so DUR=5 is FIVE round
# trips - and the first S6 latency run produced exactly that, with TickLE's segment never attaching and every
# framework's witness unusable. A latency cell therefore needs -i to set the ping interval, which the harness had
# no way to pass.
CLI_ARGS=${CLI_ARGS:-}
# Warm-up and cool-down (the user, 2026-10-06; TESTING.md section 5; defaults and reasons in tickle/common/BenchWindow.h),
# passed to every framework's client AND server, so all three exclude the same edges. DUR is the measured window: a
# throughput rep sends for 2 + DUR + 2 s (+4 s a rep), a latency rep adds 8,192 edge round trips 1 ms apart (+~10 s a
# rep). Read back below: a row whose window= is not ok is not a figure.
case "$SCEN" in
reliable_latency) WINDOW_ARGS=${WINDOW_ARGS:-"-W 4096 -C 4096 -I 0.001"} ;;
*) WINDOW_ARGS=${WINDOW_ARGS:-"--warmup-s 2 --cooldown-s 2"} ;;
esac
# Forwarded to the tickle cell, which is the only one whose geometry we compile.
BUILD_FLAGS=${BUILD_FLAGS:-}
# TICKLE_EXTRA_CFLAGS (2026-10-11): tickle/build.sh's knob for the tickle cell's core and bench, both arms (a placement
# control). Forwarded by name, not folded into BUILD_FLAGS, so s6_witness_check.sh can say it and check it reached the
# build; the vendor cells are not compiled by us and ignore it. Gate v2 A1 (2026-10-11, gate_v2_lib.sh): UNSET means
# the layout-stable build TICKLE_LAYOUT_CFLAGS (-falign-functions=64 + NOPAD), the build the rig A/Bs and publishes from; set
# and empty is the plain build. Forwarded set, so s6_witness_check.sh keeps this choice.
# shellcheck source=examples/perf_hil/experiments/gate_v2_lib.sh
# shellcheck disable=SC1091 # found from the script's own path at runtime; shellcheck -x follows the source= above
. "$REPO/examples/perf_hil/experiments/gate_v2_lib.sh"
layout_cflags_default
SIZE=${SIZE:-p1}
SHA=${SHA:-$(git -C "$REPO" rev-parse --short HEAD)}
OUT=${OUT:-$HOME/rig_results_safe/s6_transport_cells.txt}
HOST=${HOST:-10.1.1.214}     # both roles on one Pi, so a same-host transport is possible at all
K=$HOME/.ssh/tickle_ci_ed25519
sh_() { ssh -i "$K" -o BatchMode=yes -o ConnectTimeout=10 "ci@$1" "${@:2}"; }
mkdir -p "$(dirname "$OUT")"
[ "$ANALYSE_ONLY" = 1 ] || : >"$OUT"
say() { echo "$*" | tee -a "$OUT"; }

srv_pid=""
cleanup() {
    [ -n "${srv_pid:-}" ] && sh_ "$HOST" "case \"\$(readlink /proc/$srv_pid/exe 2>/dev/null)\" in
        */server) kill -TERM $srv_pid;; esac" </dev/null >/dev/null 2>&1
    srv_pid=""
}
# The server's CPU and memory from /proc, read on $HOST by proc_snap.sh, which identifies it by /proc/PID/exe.
proc_snap() { # proc_snap <pid> <exe-glob>
    sh_ "$HOST" "sh -s -- ${1:-0} '$2'" <"$REPO/examples/perf_hil/experiments/proc_snap.sh"
}

# INT first, because only a server allowed to finish prints its RESULT line - the DDS servers install a handler for
# SIGINT alone, and the TERM cleanup() sends killed them outright, so no vendor's receiver line had ever been captured
# here. TERM after 10 s, so a wedged server still cannot outlive the repetition. How it stopped goes in STOP_HOW - not
# printed for a $(...) to capture, because a subshell's srv_pid="" would not reach this shell.
STOP_HOW=""
stop_server() {
    STOP_HOW="stop=none"
    [ -z "${srv_pid:-}" ] && return 0
    STOP_HOW=$(sh_ "$HOST" "case \"\$(readlink /proc/$srv_pid/exe 2>/dev/null)\" in */server) kill -INT $srv_pid;; esac
for i in 1 2 3 4 5 6 7 8 9 10; do [ -d /proc/$srv_pid ] || break; sleep 1; done
case \"\$(readlink /proc/$srv_pid/exe 2>/dev/null)\" in */server) kill -TERM $srv_pid; echo stop=term_after_10s;; *) echo stop=int;; esac" </dev/null 2>/dev/null)
    srv_pid=""
}

# A BEST_EFFORT line that does not echo the history it was asked for ran a configuration nobody asked for.
history_ok() { # history_ok <RESULT line>
    [ -z "$WANT_HISTORY" ] && return 0
    case " $1 " in *" $WANT_HISTORY "*) return 0 ;; esac
    return 1
}

# The client's line, then the server's own line and its /proc reading, as one repetition (s6_reps.py reads them in
# this order). Returns 1, and records nothing, if either line is missing the history it was asked for.
record_rep() { # record_rep <arm> <client line> <server log> <proc snapshot> <how the server stopped> <framework>
    local arm=$1 line=$2 slog=$3 snap=$4 stop=$5 fw=$6 sline
    sline=$(printf '%s\n' "$slog" | grep '^RESULT' | head -1)
    if ! history_ok "$line" || { [ -n "$sline" ] && ! history_ok "$sline"; }; then
        say "  arm=$arm HISTORY IDENTITY FAILED: a RESULT line does not echo $WANT_HISTORY. Not recorded."
        say "       client: $(printf '%s' "$line" | grep -oE 'history[a-z_]*=[^ ]*' | tr '\n' ' ')"
        say "       server: $(printf '%s' "$sline" | grep -oE 'history[a-z_]*=[^ ]*' | tr '\n' ' ')"
        return 1
    fi
    say "arm=$arm $line"
    if [ -n "$sline" ]; then
        say "arm=$arm $sline"
    elif [ "$SCEN" != reliable_latency ]; then # the DDS latency servers print no RESULT line by design
        say "  arm=$arm: the server printed no RESULT line ($stop). Its last lines were:"
        printf '%s\n' "$slog" | tail -4 | sed 's/^/       | /' | tee -a "$OUT"
    fi
    say "arm=$arm PROC: framework=$fw role=server ${snap:-state=gone} $stop"
    return 0
}

# ONE EXIT trap for the whole script - a second `trap ... EXIT` silently replaces the first, which once left the
# rig shaped at delay 10ms after a clean exit. The daemon is stopped here too, not by a trap of its own.
# roudi_off is defined further down with the cyclonedds cell; if the script exits before reaching that definition
# this would be a "command not found" inside the trap, so it is called only when it exists.
on_exit() { cleanup; declare -f roudi_off >/dev/null && roudi_off; }
trap on_exit EXIT

if [ "$ANALYSE_ONLY" = 1 ]; then
    echo "=== S6 verdicts only, against the existing $OUT - no host touched ==="
else
say "=== S6 transport cells $(date -Is) sha=$SHA scen=$SCEN size=$SIZE dur=${DUR}s reps=$REPS host=$HOST iface=lo ==="
say "    frameworks: $FRAMEWORKS"
say "    window (every framework, client and server): $WINDOW_ARGS"
say "    TICKLE_EXTRA_CFLAGS='$TICKLE_EXTRA_CFLAGS' (the tickle cell's core and bench, both arms; empty: the plain build)"
say "    INSN_COUNT=$INSN_COUNT (perf stat instructions:u/k on the tickle cell's client and server, both arms)"
[ "$SCEN" = best_effort_throughput ] &&
    say "    BEST_EFFORT history (every framework, client and server): ${HISTORY_ARGS:-none passed, so each product runs its default} (${WANT_HISTORY})"
fi

# ---------------------------------------------------------------- tickle: delegate, do not re-implement
# INTERLEAVED (2026-10-18, ROADMAP 0b): every framework is set up once (built, checked) before the first rep, and then
# each rep runs every framework once, the order rotating by one per rep (A B C, B C A, C A B), as campaign_sweep.sh does.
# Run back to back, a framework's reps took whatever drift the session had (temperature, other load, page cache) on
# their own. So s6_witness_check.sh is called once to build (S6WIT_PHASE=build) and once per rep (S6WIT_PHASE=rep); each
# call's output is appended to $OUT.tickle, which therefore holds what the one call used to write, rep by rep.
tickle_witness() { # tickle_witness <phase> <out> [S6WIT_SHA_ON=.. S6WIT_SHA_OFF=..]
    local phase=$1 out=$2
    shift 2
    env "$@" S6WIT_PHASE="$phase" OUT="$out" DUR="$DUR" SCEN="$SCEN" SIZE="$SIZE" CLI_ARGS="$CLI_ARGS" WINDOW_ARGS="$WINDOW_ARGS" \
        BUILD_FLAGS="$BUILD_FLAGS" HISTORY_ARGS="$HISTORY_ARGS" TICKLE_EXTRA_CFLAGS="$TICKLE_EXTRA_CFLAGS" INSN_COUNT="$INSN_COUNT" \
        TICKLE_DATAGRAM_BYTES="${TICKLE_DATAGRAM_BYTES:-}" TICKLE_RELIABLE_STATS="${TICKLE_RELIABLE_STATS:-}" \
        TICKLE_FRAG_SLOTS="${TICKLE_FRAG_SLOTS:-}" \
        "$REPO/examples/perf_hil/experiments/s6_witness_check.sh" "$SHA" 1 >/dev/null 2>&1
}

TICKLE_SHA_ON="" TICKLE_SHA_OFF=""
setup_tickle() {
    local sub="$OUT.tickle.build" rc=0 built
    : >"$OUT.tickle"
    say "### tickle cell: delegating to s6_witness_check.sh (validated 2026-09-30) rather than copying its arms ==="
    tickle_witness build "$sub" || rc=$?
    cat "$sub" >>"$OUT.tickle" 2>/dev/null
    grep -E '^(FATAL|  arm )' "$sub" 2>/dev/null | sed 's/^/  /' | tee -a "$OUT"
    built=$(grep -m1 -E '^  built: ON=[0-9a-f]+ OFF=[0-9a-f]+$' "$sub" 2>/dev/null)
    if [ "$rc" != 0 ] || [ -z "$built" ]; then
        say "  tickle cell FAILED to build (exit $rc) - see $sub. No tickle rep will run."
        return 1
    fi
    TICKLE_SHA_ON=$(sed -E 's/.*ON=([0-9a-f]+).*/\1/' <<<"$built")
    TICKLE_SHA_OFF=$(sed -E 's/.*OFF=([0-9a-f]+).*/\1/' <<<"$built")
    say "  tickle built: ON=$TICKLE_SHA_ON OFF=$TICKLE_SHA_OFF"
}

rep_tickle() { # rep_tickle <rep>
    local sub="$OUT.tickle.rep$1" rc=0
    tickle_witness rep "$sub" S6WIT_SHA_ON="$TICKLE_SHA_ON" S6WIT_SHA_OFF="$TICKLE_SHA_OFF" || rc=$?
    cat "$sub" >>"$OUT.tickle" 2>/dev/null
    [ "$rc" = 0 ] || say "  tickle rep $1 FAILED to run (exit $rc) - see $sub"
    if [ ! -s "$sub" ]; then
        say "  tickle rep $1 produced no output at $sub. That is 'could not look', not 'no difference'."
        return 0
    fi
    # The history identity, checked here for TickLE as record_rep() checks it for the vendors: a repetition whose
    # client or server line does not echo it is dropped whole, before anything reads it.
    if [ -n "$WANT_HISTORY" ] && grep -vqF " $WANT_HISTORY " < <(grep -E '^arm=\S+ RESULT:' "$sub"); then
        say "  tickle HISTORY IDENTITY FAILED: a RESULT line in $sub does not echo $WANT_HISTORY. This rep is not recorded."
        return 0
    fi
    grep -E '^(arm=|FATAL|  arm )' "$sub" | sed 's/^/  /' | tee -a "$OUT" >/dev/null
    grep -E '^(arm=|FATAL)' "$sub" | sed 's/^/  /'
}

# ---------------------------------------------------------------- fastdds: two profiles, one binary
# FastDDS's binaries do not carry an rpath to their own libraries - run_scenario.sh exports this, and a client
# started without it dies on `libfastrtps.so.2.14: cannot open shared object file` before printing anything. The
# first version of this cell omitted it and lost six runs to it.
FDDS_LIB_PATH=${FDDS_LIB_PATH:-/opt/ros/jazzy/lib}

fdds_build() {
    local out
    out=$(sh_ "$HOST" "set -e; cd ~/tickle && $(pi_checkout "$SHA")
cd examples/perf_hil/fastdds && ./build.sh $SCEN $SIZE >/tmp/s6_fdds_build.log 2>&1 || { echo BUILD_FAILED; cat /tmp/s6_fdds_build.log; exit 0; }
sha256sum ${SCEN}_${SIZE}/client | cut -c1-16" </dev/null 2>&1)
    case "$out" in *BUILD_FAILED*|*error:*) say "FATAL fastdds build failed:"; say "$out"; return 1;; esac
    say "  fastdds built at $SHA, client sha256=$(printf '%s' "$out" | tail -1)"
}

fdds_run() {  # fdds_run <arm> <profile-basename>
    local arm=$1 prof=$2 dir=/home/ci/tickle/examples/perf_hil/fastdds p line
    p="$dir/$prof"
    sh_ "$HOST" "test -f $p" </dev/null || { say "  FATAL arm $arm: profile $prof is not on $HOST"; return 1; }
    cleanup
    # BENCH_FASTDDS_NO_DATASHARING 이 ssh 를 명시적으로 건넌다. 안 넘기면 로컬 쉘에 남고 양쪽 arm 이
    # 같은 설정으로 돌며, 그 실패는 2026-10-03 아침 TICKLE_DATAGRAM_BYTES 와 똑같은 모양이다 - 조용하고,
    # 결과는 "처치가 아무 효과도 없었다" 로 읽힌다. 도착했는지는 행의 transport_profile= 끝에 붙는
    # +nodsh 가 말하고, 그것이 이 arm 의 신원 검사다.
    local env_common="BENCH_IFACE=lo LD_LIBRARY_PATH=$FDDS_LIB_PATH FASTRTPS_DEFAULT_PROFILES_FILE=$p"
    [ -n "${BENCH_FASTDDS_NO_DATASHARING:-}" ] && env_common="$env_common BENCH_FASTDDS_NO_DATASHARING=$BENCH_FASTDDS_NO_DATASHARING"
    # Same crossing for the best_effort_throughput server's discard counter (fastdds_be_delivery.sh); its identity
    # is the server line's own fdds_warn=on, which that script checks.
    [ -n "${BENCH_FASTDDS_COUNT_WARNINGS:-}" ] && env_common="$env_common BENCH_FASTDDS_COUNT_WARNINGS=$BENCH_FASTDDS_COUNT_WARNINGS"
    srv_pid=$(sh_ "$HOST" "cd $dir/${SCEN}_${SIZE} && rm -f /tmp/s6_fdds.pid
(setsid sh -c 'echo \$\$ >/tmp/s6_fdds.pid; exec env $env_common $PIN_SERVER ./server -d $((DUR + 40)) $WINDOW_ARGS $HISTORY_ARGS' >/tmp/s6_fdds_server.log 2>&1 </dev/null &); sleep 3; cat /tmp/s6_fdds.pid" </dev/null)
    # The WHOLE output, kept on the Pi and then read, rather than piped through grep '^RESULT' at the far end. A
    # client that cannot load its libraries says so on stderr and prints no RESULT line at all; the first version of
    # this cell discarded that sentence and reported "produced no RESULT line" six times without the reason.
    local all
    all=$(sh_ "$HOST" "cd $dir/${SCEN}_${SIZE} && env $env_common $PIN_CLIENT ./client -d $DUR $CLI_ARGS $WINDOW_ARGS $HISTORY_ARGS >/tmp/s6_fdds_client.log 2>&1; cat /tmp/s6_fdds_client.log" </dev/null)
    line=$(printf '%s\n' "$all" | grep '^RESULT' | head -1)
    local snap stop slog
    snap=$(proc_snap "$srv_pid" '*/server')
    stop_server
    stop=$STOP_HOW
    slog=$(sh_ "$HOST" "cat /tmp/s6_fdds_server.log 2>/dev/null" </dev/null)
    if [ -z "$line" ]; then
        say "  arm=$arm produced no RESULT line. What it did say:"
        printf '%s\n' "$all" | grep -v '^RESULT' | tail -6 | sed 's/^/       | /' | tee -a "$OUT"
        say "  server's last lines:"
        sh_ "$HOST" "tail -4 /tmp/s6_fdds_server.log" </dev/null 2>/dev/null | sed 's/^/       | /' | tee -a "$OUT"
        return 0
    fi
    # Identity: the arm must report the profile it was given. Checked per rep, because the environment can arrive
    # for one rep and not the next, and an arm that silently reverted would otherwise be averaged in.
    case "$line" in
    *"transport_profile=$prof"*) record_rep "$arm" "$line" "$slog" "$snap" "$stop" fastdds ;;
    *) say "  arm=$arm IDENTITY FAILED: its RESULT line does not say transport_profile=$prof, so this rep ran a"
       say "       configuration it was not asked for. Not recorded."
       say "       $line" ;;
    esac
}

setup_fastdds() {
    say "### fastdds cell: ON=fastdds_shm_and_eth0.xml  OFF=fastdds_eth0_only.xml (one binary, profile is the arm) ==="
    fdds_build
}

rep_fastdds() {
    fdds_run ON fastdds_shm_and_eth0.xml
    fdds_run OFF fastdds_eth0_only.xml
}

[ "$ANALYSE_ONLY" = 1 ] && FRAMEWORKS=""   # analyse an existing $OUT: run no cells
# ---------------------------------------------------------------- cyclonedds: a daemon, and a weaker identity
# Checked on the rig before this was written, because two of the three facts were not what the file names implied:
#   - libddsc here is 0.10.5 at /opt/ros/jazzy/lib/aarch64-linux-gnu/, NOT /opt/ros/jazzy/lib/ - an ldd of the
#     latter says "No such file or directory", which looks exactly like "no iceoryx dependency" if the line is
#     counted rather than read.
#   - it DOES have shared-memory support compiled in: the SharedMemory config element,
#     dds_is_shared_memory_available, dds_loan_shared_memory_buffer, 52 iceoryx strings.
#   - iox-roudi starts, reserves its segments, prints "RouDi is ready for clients", and stops on TERM.
#
# THE IDENTITY PROBLEM IS REAL HERE AND WEAKER THAN FASTDDS'S. FastDDS prints transport_profile= on its RESULT
# line, so each repetition testifies to the configuration it ran. CycloneDDS prints nothing of the kind: both arms
# are the same binary with a different CYCLONEDDS_URI, and nothing in the output says which. So the ON arm's
# identity rests on bracketing it with the daemon's liveness - ready before, still alive after - plus the witness.
# "Still alive after" is not decoration: if RouDi dies mid-run CycloneDDS does not fail, it falls back to the
# network, and the arm would be a kernel-path run wearing a shared-memory label.
# DERIVED FROM THE BINARY, NOT HARDCODED, and that is the whole point. Two prefixes are installed on the rig:
# jazzy's CycloneDDS 0.10.5 and rolling's 11.0.1. build.sh searches /opt/ros/rolling FIRST, so the campaign's
# client links libddsc.so.11 from rolling through a baked-in DT_RPATH - every CycloneDDS figure in COMPARISON is
# 11.0.1, which nothing in that document currently says.
#
# The first version of this cell copied run_scenario.sh's LIB_PATH (jazzy) and the ON arm failed with
# "Failed to load PSMX library 'psmx_iox'" and then "dds_create_writer failed": DT_RPATH resolved libddsc from
# rolling while LD_LIBRARY_PATH pointed the plugin search at jazzy, which ships no psmx_iox at all. Taking the
# prefix from the binary's own RPATH makes the daemon, the plugin and the library match by construction instead
# of by my getting three paths right.
#
# Worth recording from that failure: CycloneDDS did NOT silently fall back to the network when the plugin was
# missing. It refused to create the writer. The design note above assumed the opposite - "without the daemon
# CycloneDDS does not fail, it uses its network path" - and at least in this failure mode that is not what it
# does. Whether it falls back when the plugin loads but RouDi is absent is a different question and still untested,
# so the refusal below stays.
CDDS_LIB_PATH=${CDDS_LIB_PATH:-}
CDDS_URI_OFF='<CycloneDDS><Domain><General><Interfaces><NetworkInterface name="eth0"/></Interfaces></General><Discovery><SPDPInterval>1s</SPDPInterval></Discovery></Domain></CycloneDDS>'
CDDS_URI_ON='<CycloneDDS><Domain><General><Interfaces><NetworkInterface name="eth0"/></Interfaces></General><Discovery><SPDPInterval>1s</SPDPInterval></Discovery><SharedMemory><Enable>true</Enable></SharedMemory></Domain></CycloneDDS>'
roudi_pid=""

# The prefix the client's own RPATH names, and the RouDi that lives beside it.
cdds_paths() {
    local dir=/home/ci/tickle/examples/perf_hil/cyclonedds/${SCEN}_${SIZE}
    CDDS_LIB_PATH=$(sh_ "$HOST" "readelf -d $dir/client 2>/dev/null | sed -n 's/.*RPATH.*\[\(.*\)\]/\1/p' | head -1" </dev/null)
    [ -n "$CDDS_LIB_PATH" ] || { say "  FATAL the client has no RPATH, so the matching RouDi cannot be derived"; return 1; }
    CDDS_ROUDI=${CDDS_LIB_PATH%/lib/*}/bin/iox-roudi
    sh_ "$HOST" "test -x $CDDS_ROUDI" </dev/null || { say "  FATAL no iox-roudi at $CDDS_ROUDI, beside the library the client links"; return 1; }
    say "  client links $CDDS_LIB_PATH; using $CDDS_ROUDI"
}

roudi_on() {
    roudi_pid=$(sh_ "$HOST" "rm -f /tmp/s6_roudi.pid /tmp/s6_roudi.log
export LD_LIBRARY_PATH=$CDDS_LIB_PATH
(setsid sh -c 'echo \$\$ >/tmp/s6_roudi.pid; exec $CDDS_ROUDI' >/tmp/s6_roudi.log 2>&1 </dev/null &)
for i in 1 2 3 4 5 6 7 8 9 10; do grep -q 'RouDi is ready for clients' /tmp/s6_roudi.log 2>/dev/null && break; sleep 1; done
cat /tmp/s6_roudi.pid" </dev/null)
    if ! sh_ "$HOST" "grep -q 'RouDi is ready for clients' /tmp/s6_roudi.log" </dev/null; then
        say "  FATAL RouDi did not report ready. Refusing the ON arm rather than measuring CycloneDDS's network"
        say "        path and labelling it shared memory. Its log said:"
        sh_ "$HOST" "tail -5 /tmp/s6_roudi.log" </dev/null 2>/dev/null | sed 's/^/        | /' | tee -a "$OUT"
        roudi_off; return 1
    fi
    say "  RouDi ready, pid $roudi_pid"
}

roudi_off() {
    [ -z "${roudi_pid:-}" ] && return 0
    sh_ "$HOST" "case \"\$(readlink /proc/$roudi_pid/exe 2>/dev/null)\" in */iox-roudi) kill -TERM $roudi_pid;; esac
for i in 1 2 3 4 5; do [ -d /proc/$roudi_pid ] || break; sleep 1; done; true" </dev/null >/dev/null 2>&1
    roudi_pid=""
}

cdds_run() {  # cdds_run <arm> <uri>
    # ${SCEN}_${SIZE}, not $SCEN: build.sh puts the binaries in "$HERE/${SCENARIO}_${PAYLOAD}" when a payload is
    # given, same as fastdds. I read the source directory as the output one because at the time I looked the
    # built directory did not exist yet - the listing was of a tree that had not been built.
    local arm=$1 uri=$2 dir=/home/ci/tickle/examples/perf_hil/cyclonedds/${SCEN}_${SIZE} all line
    cleanup
    srv_pid=$(sh_ "$HOST" "cd $dir && rm -f /tmp/s6_cdds.pid
(setsid sh -c 'echo \$\$ >/tmp/s6_cdds.pid; exec env BENCH_IFACE=lo LD_LIBRARY_PATH=$CDDS_LIB_PATH CYCLONEDDS_URI='\''$uri'\'' $PIN_SERVER ./server -d $((DUR + 40)) $WINDOW_ARGS $HISTORY_ARGS' >/tmp/s6_cdds_server.log 2>&1 </dev/null &); sleep 3; cat /tmp/s6_cdds.pid" </dev/null)
    all=$(sh_ "$HOST" "cd $dir && env BENCH_IFACE=lo LD_LIBRARY_PATH=$CDDS_LIB_PATH CYCLONEDDS_URI='$uri' $PIN_CLIENT ./client -d $DUR $CLI_ARGS $WINDOW_ARGS $HISTORY_ARGS >/tmp/s6_cdds_client.log 2>&1; cat /tmp/s6_cdds_client.log" </dev/null)
    line=$(printf '%s\n' "$all" | grep '^RESULT' | head -1)
    local snap stop slog
    snap=$(proc_snap "$srv_pid" '*/server')
    stop_server
    stop=$STOP_HOW
    slog=$(sh_ "$HOST" "cat /tmp/s6_cdds_server.log 2>/dev/null" </dev/null)
    if [ -z "$line" ]; then
        say "  arm=$arm produced no RESULT line. What it did say:"
        printf '%s\n' "$all" | grep -v '^RESULT' | tail -6 | sed 's/^/       | /' | tee -a "$OUT"
        return 1
    fi
    # The ON arm only counts if the daemon outlived it: RouDi dying mid-run is a silent fall back to the network.
    if [ "$arm" = ON ]; then
        if [ -z "$(sh_ "$HOST" "readlink /proc/$roudi_pid/exe 2>/dev/null" </dev/null)" ]; then
            say "  arm=ON DISCARDED: RouDi was not alive at the end of this repetition, so the run may have fallen"
            say "       back to the network partway. Not recorded."
            return 1
        fi
    fi
    record_rep "$arm" "$line" "$slog" "$snap" "$stop" cyclonedds
}

# iox-roudi's share of a repetition: CPU between the two readings (after it reported ready, after the server stopped),
# memory as at the second. state=gone if either reading could not see it - "could not look", never a zero.
roudi_fields() { # roudi_fields <first proc_snap line> <second>
    python3 - "$1" "$2" <<'PYEOF'
import sys
a, b = (dict(kv.split('=', 1) for kv in s.split() if '=' in kv) for s in sys.argv[1:3])
if a.get('state') != 'ok' or b.get('state') != 'ok':
    print('state=gone')
else:
    print('state=ok cpu_s=%.3f utime_s=%.3f stime_s=%.3f sched_cpu_s=%.6f start_cpu_s=%s vmhwm_kb=%s vmrss_kb=%s '
          'rssshmem_kb=%s' % (
              float(b['cpu_s']) - float(a['cpu_s']), float(b['utime_s']) - float(a['utime_s']),
              float(b['stime_s']) - float(a['stime_s']), float(b['sched_cpu_s']) - float(a['sched_cpu_s']),
              a['cpu_s'], b['vmhwm_kb'], b['vmrss_kb'], b['rssshmem_kb']))
PYEOF
}

setup_cyclonedds() {
    say "### cyclonedds cell: ON=SharedMemory+RouDi  OFF=the campaign's own URI (same binary, URI is the arm) ==="
    local out
    out=$(sh_ "$HOST" "set -e; cd ~/tickle && $(pi_checkout "$SHA")
cd examples/perf_hil/cyclonedds && ./build.sh $SCEN $SIZE >/tmp/s6_cdds_build.log 2>&1 || { echo BUILD_FAILED; cat /tmp/s6_cdds_build.log; exit 0; }
sha256sum ${SCEN}_${SIZE}/client | cut -c1-16" </dev/null 2>&1)
    # "No such file" from sha256sum means the build wrote nothing where this cell will look, which is a failure
    # even though build.sh exited 0. Checked here rather than discovered three repetitions later.
    case "$out" in *BUILD_FAILED*|*error:*|*"No such file"*) say "FATAL cyclonedds build produced no client at ${SCEN}_${SIZE}/:"; say "$out"; return 1;; esac
    say "  cyclonedds built at $SHA, client sha256=$(printf '%s' "$out" | tail -1)"
    cdds_paths || return 1
    say "  NOTE: CycloneDDS prints no per-run identity field, unlike FastDDS's transport_profile=. This arm's"
    say "        identity is the daemon bracket - ready before, alive after - and is weaker for it."
}

# RouDi still starts and stops inside each rep: its CPU is bracketed per rep, and the OFF arm must run without it.
rep_cyclonedds() {
    if roudi_on; then
        local r0 r1
        r0=$(proc_snap "$roudi_pid" '*/iox-roudi')
        if cdds_run ON "$CDDS_URI_ON"; then
            r1=$(proc_snap "$roudi_pid" '*/iox-roudi')
            say "arm=ON ROUDI: framework=cyclonedds role=roudi $(roudi_fields "$r0" "$r1")"
        fi
    fi
    roudi_off
    cdds_run OFF "$CDDS_URI_OFF"
}

# Between two frameworks' turns, no process of any cell may still be running on $HOST: a server that outlived its rep
# would take CPU from the next framework's. Identified by /proc/PID/exe - the saved TickLE binaries, the vendors' bench
# binaries of this cell, iox-roudi - and only in the scanning shell's network namespace (all of the Pi's; on a dry run,
# the stand-in host's, so another user's process on the PC is never touched). A leftover is named, then stopped by the
# PID whose exe was just read. The scan ends with "scan=ok"; without it the scan could not look, and says so.
check_leftovers() { # check_leftovers <label>
    local out
    out=$(sh_ "$HOST" "me=\$(readlink /proc/self/ns/net)
for e in /proc/[0-9]*/exe; do
    x=\$(readlink \$e 2>/dev/null) || continue
    case \"\$x\" in
    /tmp/s6wit/*/server | /tmp/s6wit/*/client | */perf_hil/fastdds/${SCEN}_${SIZE}/server | */perf_hil/fastdds/${SCEN}_${SIZE}/client | \
    */perf_hil/cyclonedds/${SCEN}_${SIZE}/server | */perf_hil/cyclonedds/${SCEN}_${SIZE}/client | */iox-roudi) ;;
    *) continue ;;
    esac
    p=\${e#/proc/}; p=\${p%/exe}
    [ \"\$(readlink /proc/\$p/ns/net 2>/dev/null)\" = \"\$me\" ] || continue
    echo \"LEFTOVER pid=\$p exe=\$x\"
    [ \"\$(readlink /proc/\$p/exe 2>/dev/null)\" = \"\$x\" ] && kill -TERM \$p
done
echo scan=ok" </dev/null 2>&1)
    case "$out" in
    *scan=ok*) ;;
    *) say "  leftovers before $1: the scan could not look ($(printf '%s' "$out" | tail -1))"; return 0 ;;
    esac
    if grep -q '^LEFTOVER' < <(printf '%s\n' "$out"); then
        say "  leftovers before $1, stopped with TERM:"
        printf '%s\n' "$out" | grep '^LEFTOVER' | sed 's/^/    /' | tee -a "$OUT"
    else
        say "  leftovers before $1: none"
    fi
}

# Setup once per framework, TICKLE FIRST whatever FRAMEWORKS says: its build runs `git clean -fdqx` in the Pi's tree,
# which would delete a vendor's binaries built before it. Built after it, as in the default order they always were, the
# vendors' binaries stay until their last rep (a rep builds nothing). A framework whose setup failed runs no rep, and
# every one of its turns says so.
fws=()
declare -A READY=()
for fw in $FRAMEWORKS; do
    case $fw in
    tickle | fastdds | cyclonedds) fws+=("$fw") ;;
    *) say "### unknown framework '$fw' - ignored, and said so rather than passed over silently" ;;
    esac
done
for fw in tickle fastdds cyclonedds; do
    case " ${fws[*]} " in *" $fw "*) ;; *) continue ;; esac
    if "setup_$fw"; then READY[$fw]=1; else READY[$fw]=0; fi
done
# The reps, interleaved: rep r runs every framework once, the order rotated by r-1 (A B C, B C A, C A B, A B C, ...).
# Each turn's header names the rep, the framework and its place in that rep's order - the treatment check that the
# interleave happened, readable in $OUT without trusting this loop.
[ "${#fws[@]}" -gt 0 ] && say "### interleaved reps: the framework order rotates by one per rep ==="
for r in $(seq 1 "$REPS"); do
    [ "${#fws[@]}" -gt 0 ] || break
    for k in "${!fws[@]}"; do
        fw=${fws[$(((k + r - 1) % ${#fws[@]}))]}
        say "--- rep $r/$REPS order $((k + 1))/${#fws[@]} framework=$fw $(date -Is) ---"
        if [ "${READY[$fw]}" != 1 ]; then
            say "  $fw: SKIPPED, its setup failed above"
            continue
        fi
        check_leftovers "$fw rep $r"
        "rep_$fw" "$r"
    done
done
[ "$ANALYSE_ONLY" = 1 ] || say "=== done $(date -Is) ==="

# Not `A && cat || tee`: if cat failed, tee would run and append the verdicts to the file being analysed.
if [ "$ANALYSE_ONLY" = 1 ]; then SINK=(cat); else SINK=(tee -a "$OUT"); fi
python3 - "$OUT" "$REPO/examples/perf_hil/experiments" "$SCEN" <<'PYEOF' | "${SINK[@]}"
import re, statistics as st, sys, collections
rows = collections.defaultdict(list)
for line in open(sys.argv[1]):
    m = re.match(r"^\s*arm=(\S+) .*RESULT:(.*)$", line)
    if not m: continue
    arm, rest = m.group(1), m.group(2)
    # Client rows only. The tickle cell's server lines have been copied in beside its client lines since the witness
    # was built, and were counted as repetitions: its "ON n=6" for three reps (2026-10-05). The vendors' server lines
    # are captured now too; a server's wire counters are the same interface's, but a repetition is one row.
    if re.search(r"\brole=server\b", rest): continue
    w = re.search(r"wire_packets_per_sample=([0-9.]+)", rest)
    # Bytes as well as packets, because the packet counter alone cannot see every shared-memory transport.
    # Measured 2026-10-02 on the latency cell: TickLE's packet ratio was 1.000 while tx_shm said 87% of samples
    # went through the segment - and the bytes ratio was 0.147, with bytes-per-packet falling 1,339 -> 197. Both
    # are true. Our doorbell wakes a blocked reader over the socket, so a segment-carried sample still costs one
    # small packet; in the throughput cells batching coalesces many samples into each packet and the packet ratio
    # drops, but a latency cell sends one sample at a time and there is nothing to coalesce. So the packet witness
    # is blind to OUR transport in a per-sample scenario, and a cross-check that reads only packets blames the
    # wrong instrument.
    b = re.search(r"wire_bytes_per_sample=([0-9.]+)", rest)
    shm = re.search(r"\btx_shm=([0-9]+)", rest)
    udp = re.search(r"\btx_udp=([0-9]+)", rest)
    # The framework comes from the RESULT line's own framework= field. An earlier version inferred it as
    # "tickle if tx_shm is present else fastdds", which was true while there were two cells and silently merged
    # cyclonedds into fastdds's arms the moment there were three.
    fwm = re.search(r"framework=(\w+)", rest)
    if not fwm:
        print(f"  skipped a row with no framework= field: {rest[:60]}")
        continue
    fw = fwm.group(1)
    # send_mbps and shm_full_dropped travel with the row because the throughput reading needs both. A full
    # ring DROPS the datagram (BenchStats.h, since 2026-09-29), and send_mbps is the PUBLISHER's rate, so a
    # dropping rep counts samples that were never delivered.
    #
    # The rate is the measured window's, win_send_mbps (2026-10-06, warm-up and cool-down excluded; send_mbps is the
    # whole run's and stays on the line for comparison). A row whose window= is not ok keeps its witness, which
    # counts the whole process either way, but contributes no rate. A line from before the window existed has no
    # win_send_mbps and is read by its send_mbps, as it always was.
    mb = re.search(r"\bwin_send_mbps=([0-9.]+)", rest) or re.search(r"\bsend_mbps=([0-9.]+)", rest)
    wf = re.search(r"\bwindow=(fail\S*)", rest)
    if wf:
        print(f"  {fw} arm={arm}: window={wf.group(1)} - no rate taken from this row")
        mb = None
    fd = re.search(r"\bshm_full_dropped=([0-9]+)", rest)
    if w: rows[(fw, arm)].append((float(w.group(1)),
                                 int(shm.group(1)) if shm else None,
                                 int(udp.group(1)) if udp else None,
                                 float(b.group(1)) if b else None,
                                 float(mb.group(1)) if mb else None,
                                 int(fd.group(1)) if fd else 0))
print()
print("=== S6 verdicts: the witness as a ratio against the same cell's own kernel-path arm ===")
for fw in sorted({k[0] for k in rows}):
    on, off = rows.get((fw,"ON"), []), rows.get((fw,"OFF"), [])
    print(f"  {fw}: ON n={len(on)}  OFF n={len(off)}")
    if len(on) < 3 or len(off) < 3:
        print(f"    VOID {fw}: fewer than 3 usable reps on an arm - a ratio from one or two is not a measurement.")
        continue
    mon, moff = st.median([x[0] for x in on]), st.median([x[0] for x in off])
    print(f"    ON  wire_packets_per_sample median {mon:.3f}   OFF median {moff:.3f}")
    # Throughput, separated by whether the ring dropped. On 2026-10-03 nine p4 BEST_EFFORT reps split 5 clean /
    # 4 dropping (7.2%..32.5%), and correlation(drop fraction, reported rate) was +0.925: the rate RISES as
    # delivery fails, because dropping is cheaper than delivering. A single figure from such a cell can land
    # anywhere from 11,098 to 15,243 depending only on how much that rep discarded, with nothing on the RESULT
    # line making the difference visible. So this prints the drop-free n and range and never averages the two
    # together - the same rule the harnesses beside this one follow for a thin arm, and it is reported rather
    # than silently filtered.
    for label, arm_rows in (("ON", on), ("OFF", off)):
        mbps = [x[4] for x in arm_rows if x[4] is not None]
        if not mbps:
            continue
        clean = [x[4] for x in arm_rows if x[4] is not None and x[5] == 0]
        dirty = [(x[4], x[5]) for x in arm_rows if x[4] is not None and x[5] > 0]
        if clean:
            rng = f"{min(clean):.0f}..{max(clean):.0f}" if len(clean) > 1 else "no spread, n=1"
            print(f"    {label} win_send_mbps drop-free n={len(clean)}/{len(arm_rows)}  mean {st.mean(clean):.0f}  ({rng})")
        else:
            print(f"    {label} win_send_mbps VOID: every rep dropped at the ring. The ring is undersized for this")
            print(f"         cell and THAT is the result, not a rate taken while datagrams were being discarded.")
        if dirty:
            shown = ", ".join(f"{m:.0f} Mbps/{d} dropped" for m, d in sorted(dirty))
            print(f"    {label} {len(dirty)}/{len(arm_rows)} reps DROPPED and are NOT throughput: {shown}")
    if moff <= 0:
        print(f"    VOID {fw}: the kernel-path arm shows {moff:.3f} packets per sample, so there is no denominator.")
        continue
    ratio = mon/moff
    band = "shared memory carried the data" if ratio <= 0.25 else \
           "the kernel carried the data, whatever the configuration said" if ratio >= 0.75 else None
    print(f"    ratio {ratio:.3f}  ->  {band if band else 'MIXED: the arm did not use one transport'}")
    if band is None:
        print(f"    VOID {fw}: between 0.25 and 0.75. Reported as a mixed path rather than averaged over two.")
        continue
    if fw == "tickle":  # the cross-check applies only where we wrote the counter
        shm_tot = sum(x[1] for x in on if x[1] is not None)
        udp_tot = sum(x[2] for x in on if x[2] is not None)
        share = shm_tot/(shm_tot+udp_tot) if (shm_tot+udp_tot) else 0.0
        print(f"    cross-check: our own tx_shm share on the ON arm = {share:.3f} ({shm_tot} shm, {udp_tot} udp)")
        if share >= 0.5 and ratio >= 0.75:
            # Before blaming our own counter, ask the third instrument. Bytes and packets are independent readings
            # of the same interface, and a transport that moves the PAYLOAD off the wire while still sending a
            # per-sample notification shows exactly this: packets unchanged, bytes collapsed. If the bytes agree
            # with tx_shm, two instruments out of three agree and the packet counter is simply blind to this
            # transport in this scenario - which is a fact about the cell's shape, not a defect in the counter.
            bon = [x[3] for x in on if x[3] is not None]
            boff = [x[3] for x in off if x[3] is not None]
            bratio = (st.median(bon)/st.median(boff)) if bon and boff and st.median(boff) > 0 else None
            if bratio is not None and bratio <= 0.25:
                print(f"    witness-by-bytes {bratio:.3f} (packets {ratio:.3f}): the payload left the wire and the")
                print("         per-sample notification did not. tx_shm and the byte counter agree, so the packet")
                print("         ratio is blind to this transport here rather than contradicting them. Cell stands.")
            else:
                print("    VOID tickle: tx_shm says shared memory, and neither the packet nor the byte witness")
                bshow = "n/a" if bratio is None else f"{bratio:.3f}"
                print(f"         agrees (packets {ratio:.3f}, bytes {bshow}). Our counter is the suspect - it is")
                print("         the one we wrote. This is a finding about the instrument.")
        elif share < 0.5 and ratio <= 0.25:
            print("    VOID tickle: tx_shm says kernel, the witness says shared memory. The witness is the")
            print("         suspect here. Either way S6 cannot use either number until it is known which.")
        else:
            print("    the two independent instruments agree, so neither is currently suspect.")

# Cost and delivery, per framework and arm: medians over the recorded repetitions (s6_reps.py defines each figure).
sys.path.insert(0, sys.argv[2])
import s6_reps
reps, orphans = s6_reps.read_reps(sys.argv[1])
print()
print("=== cost and delivery, medians over recorded repetitions (s6_reps.py) ===")
if orphans:
    print(f"  {orphans} server/PROC/ROUDI line(s) had no repetition to belong to and were not used")
for fw in sorted({r['fw'] for r in reps}):
    for arm in ("ON", "OFF"):
        rs = [r for r in reps if r['fw'] == fw and r['arm'] == arm]
        if not rs:
            continue
        figs = [s6_reps.figures(r, sys.argv[3]) for r in rs]
        print(f"  {fw} {arm} n={len(rs)}: " + " ".join(s6_reps.summarise(figs, sys.argv[3])))
        hist = sorted({f['history'] for f in figs if 'history' in f})
        if hist:
            print(f"    history (arg client/server): {', '.join(hist)}")
PYEOF
