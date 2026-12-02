#!/usr/bin/env bash
# 2.3.0 smoke on fix (b) (ab/algo-2.3 = 2e200dcf: 8d4a5d71 + a reader answers a train that lost one datagram): merge into ab/wifi-adaptive-s1, rebuild the Pis,
# 14-cell smoke (TickLE arms; 3 runs per arm on P3, S2, M2 1 MiB and P4 128 KiB, 1 elsewhere; tap counts + pcaps), the DDS arms reused from the
# bdec801c full run (wtc_train10_20261202, 3 runs each), gate against 519fd93f AND bdec801c (max(2 %, 1 ms)) plus P3 1 MiB AUTO
# retransmissions <= 600; on GATE_PASS the 180-run full benchmark (two TickLE arms; DDS reused from wtc_train10). Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_train12_20261203; SM=$L/smoke; F=$L/full; mkdir -p $SM $F
RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full; P519=$RR/wtc_train5_20261130/full; P86=$RR/wtc_train4_20261130/full
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st LAUNCH_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; X=$W/examples/perf_hil/experiments; T=$X/wifitc
st MERGING
cd $W && git fetch -q origin ab/algo-2.3 && git merge -q --no-edit -m "Merge branch 'ab/algo-2.3' ($(git rev-parse --short origin/ab/algo-2.3), fix (b)) into ab/wifi-adaptive-s1 for the 2.3.0 smoke on (b)

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>" origin/ab/algo-2.3 >>$L/launch.log 2>&1 || { git merge --abort 2>/dev/null; st MERGE_FAIL; exit 1; }
git push -q origin ab/wifi-adaptive-s1 >>$L/launch.log 2>&1 || { st PUSH_FAIL; exit 1; }
LIB=$(git rev-parse --short origin/ab/algo-2.3); TREE=$(git rev-parse --short HEAD); echo "lib=$LIB tree=$TREE" >> $L/launch.log
[ "$LIB" = 2e200dcf ] || { st MERGE_FAIL "origin/ab/algo-2.3 is $LIB, not 2e200dcf"; exit 1; }
st BUILDING "lib=$LIB tree=$TREE"
flock -w 600 /tmp/rig.lock bash -c "$X/t1pi/t1pi_build.sh && $T/wtc_build_trace.sh" >> $L/build.log 2>&1 || { st BUILD_FAIL "see build.log"; exit 1; }
grep -q LARGE_TRACE_OK $L/build.log || { st BUILD_FAIL "no LARGE_TRACE_OK"; exit 1; }
st SMOKE_RUNNING "lib=$LIB tree=$TREE"
cd $T
export CELLS=rel_large COPIES=A FIRST_ROUND=1 LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
cell() { # cell <W> <rl1m|rl128k> <rounds>
    local w=$1 n=$2 z; [ $n = rl1m ] && z=1048576 || z=131072
    case $w in
    S1 | S2 | M1 | M2) ROUNDS=$3 DUR_LARGE=60 ARMS=$w OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    RS) ROUNDS=$3 RATE_STEP="45:4 90:30" DUR_LARGE=135 ARMS=M1 OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    N*) ROUNDS=$3 NETEM_SCHEDULE=$w DUR_LARGE=180 ARMS=$w OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    P*) read -r dur steps < <(python3 wtc_schedules.py "$w"); ROUNDS=$3 RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    esac
    echo "CELL_DONE $w $n $(date +%H:%M)" >> $L/launch.log
}
cell P3 rl1m 3; cell P4 rl128k 3; cell S2 rl1m 3; cell M2 rl1m 3
for w in S1 P5a P5b N4 RS P6; do cell $w rl1m 1; done
for w in P5a P6 N2 M1; do cell $w rl128k 1; done
n=$(find $SM -name "*.done" | wc -l); [ "$n" -ge 44 ] || { st SMOKE_FAIL "only $n of 44 TickLE runs done"; exit 1; }
copy_dds() { # copy_dds <dest tree> [cell paths]: the bdec801c full run's DDS arms (fresh, 2026-12-02) for every cell the dest has
    local d=$1 c
    for c in $(cd $d && find . -mindepth 4 -maxdepth 4 -type d -path "*/rel_large/*"); do
        [ -d $D10/$c ] || continue
        for f in $(cd $D10/$c && ls | grep -E "^r[0-9]+_(cyclonedds|fastdds)_A\."); do cp -p $D10/$c/$f $d/$c/$f; done
    done
}
copy_dds $SM
FRESH_DDS=1 python3 wtc_train_score.py $SM $RR 519fd93f=$P519 bdec801c=$D10 86e92d39=$P86 > $L/smoke_score.md 2>$L/smoke_score.err || { st SCORE_FAIL "smoke scorer"; exit 1; }
python3 wtc_tap_read.py $SM --json $L/smoke_tap.json > $L/smoke_tap.md 2>>$L/smoke_score.err || { st SCORE_FAIL "tap reader"; exit 1; }
python3 wtc_train23_gate.py $L/smoke_score.md $L/smoke_tap.json --refs 519fd93f,bdec801c --retx P3:rl1m:AUTO:600 > $L/gate.txt 2>&1; rc=$?
if [ $rc != 0 ]; then st GATE_FAIL "lib=$LIB"; exit 1; fi
st GATE_PASS "lib=$LIB tree=$TREE"; sleep 2
unset PCAP FWS ROUNDS
st TR_RUNNING "lib=$LIB tree=$TREE started $(date +%m-%dT%H:%M)"
NO_FIXED=1 TAPSTATS=1 DDS_TRACE=1 OUT_BASE=$F ./wtc_chainTR.sh > $F/chainTR.out 2>&1
grep -q TR_DONE $F/chainTR.out || { st TR_FAIL "see full/chainTR.out"; exit 1; }
copy_dds $F
FRESH_DDS=1 python3 wtc_train_score.py $F $RR 519fd93f=$P519 bdec801c=$D10 86e92d39=$P86 > $L/score.md 2>$L/score.err && python3 wtc_train_compact.py $L/score.md > $L/score_compact.md && python3 wtc_tap_read.py $F --json $L/tap.json > $L/tap_runs.md || { st SCORE_FAIL "full scorer"; exit 1; }
st TR_DONE "runs $(find $F -name '*.done' | wc -l) (incl. the reused DDS)"
