#!/usr/bin/env bash
# 2.3.0 smoke rerun (ab/algo-2.3 with the train-stop fix 813a6058; the bench prints the train counters); the DDS arms are tonight's fresh runs
# (wtc_train7_20261201, same session conditions), copied into this smoke tree before scoring: merge into ab/wifi-adaptive-s1, rebuild the Pis, 40-run smoke (AUTO, fmtu, CycloneDDS, Fast DDS; tap
# counters + pcaps), score against 519fd93f with the fresh DDS arms, gate; on GATE_PASS the full benchmark (two new arms + DDS re-measured,
# tap counters). Every exit path writes a terminal marker to $L/launch.status.
L=$HOME/rig_results_safe/wtc_train8_20261201; D7=$HOME/rig_results_safe/wtc_train7_20261201/smoke; SM=$L/smoke; F=$L/full; mkdir -p $SM $F
RR=$HOME/rig_results_safe; P519=$RR/wtc_train5_20261130/full; P86=$RR/wtc_train4_20261130/full
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st LAUNCH_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; X=$W/examples/perf_hil/experiments; T=$X/wifitc
st MERGING
cd $W && git fetch -q origin ab/algo-2.3 && git merge -q --no-edit -m "Merge branch 'ab/algo-2.3' ($(git rev-parse --short origin/ab/algo-2.3)) into ab/wifi-adaptive-s1 for the 2.3.0 smoke

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>" origin/ab/algo-2.3 >>$L/launch.log 2>&1 || { git merge --abort 2>/dev/null; st MERGE_FAIL; exit 1; }
git push -q origin ab/wifi-adaptive-s1 >>$L/launch.log 2>&1 || { st PUSH_FAIL; exit 1; }
LIB=$(git rev-parse --short origin/ab/algo-2.3); TREE=$(git rev-parse --short HEAD); echo "lib=$LIB tree=$TREE" >> $L/launch.log
st BUILDING "lib=$LIB tree=$TREE"
flock -w 600 /tmp/rig.lock bash -c "$X/t1pi/t1pi_build.sh && $T/wtc_build_trace.sh" >> $L/build.log 2>&1 || { st BUILD_FAIL "see build.log"; exit 1; }
grep -q LARGE_TRACE_OK $L/build.log || { st BUILD_FAIL "no LARGE_TRACE_OK"; exit 1; }
st SMOKE_RUNNING "lib=$LIB tree=$TREE"
cd $T
export CELLS=rel_large COPIES=A ROUNDS=1 FIRST_ROUND=1 LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
cell() { # cell <W> <rl1m|rl128k>
    local w=$1 n=$2 z; [ $n = rl1m ] && z=1048576 || z=131072
    case $w in
    S1 | S2) DUR_LARGE=60 ARMS=$w OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    N*) NETEM_SCHEDULE=$w DUR_LARGE=180 ARMS=$w OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    P*) read -r dur steps < <(python3 wtc_schedules.py "$w"); RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    esac
    echo "CELL_DONE $w $n $(date +%H:%M)" >> $L/launch.log
}
for w in S1 S2 P5a P5b P3 N4; do cell $w rl1m; done
for w in P5a P6 P4 N2; do cell $w rl128k; done
n=$(find $SM -name "*.done" | wc -l); [ "$n" -ge 20 ] || { st SMOKE_FAIL "only $n of 20 TickLE runs done"; exit 1; }
for f in $(cd $D7 && find . -name "r1_cyclonedds_A.*" -o -name "r1_fastdds_A.*"); do mkdir -p $SM/$(dirname $f); cp -p $D7/$f $SM/$f; done
n=$(find $SM -name "*.done" | wc -l); [ "$n" -ge 40 ] || { st SMOKE_FAIL "only $n of 40 runs with the reused DDS"; exit 1; }
FRESH_DDS=1 python3 wtc_train_score.py $SM $RR 519fd93f=$P519 86e92d39=$P86 > $L/smoke_score.md 2>$L/smoke_score.err || { st SCORE_FAIL "smoke scorer"; exit 1; }
python3 wtc_tap_read.py $SM --json $L/smoke_tap.json > $L/smoke_tap.md 2>>$L/smoke_score.err || { st SCORE_FAIL "tap reader"; exit 1; }
python3 wtc_train23_gate.py $L/smoke_score.md $L/smoke_tap.json > $L/gate.txt 2>&1; rc=$?
if [ $rc != 0 ]; then st GATE_FAIL "lib=$LIB"; exit 1; fi
st GATE_PASS "lib=$LIB tree=$TREE"; sleep 2
unset PCAP FWS
st TR_RUNNING "lib=$LIB tree=$TREE started $(date +%m-%dT%H:%M)"
NO_FIXED=1 EXTRA_FW="cyclonedds fastdds" TAPSTATS=1 DDS_TRACE=1 OUT_BASE=$F ./wtc_chainTR.sh > $F/chainTR.out 2>&1
if grep -q TR_DONE $F/chainTR.out; then st TR_DONE "runs $(find $F -name '*.done' | wc -l)"; else st TR_FAIL "see full/chainTR.out"; fi
