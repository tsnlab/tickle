#!/usr/bin/env bash
# Train fix rerun: merge ab/algo-impl, rebuild on the Pis, 20-run smoke + ADAPTIVE 448b685f on N2 1 MiB, gate, then the full benchmark.
# Every exit path writes a terminal marker to $L/launch.status.
L=$HOME/rig_results_safe/wtc_train2_20261129; SM=$L/smoke; BASE=$L/base448; F=$L/full; mkdir -p $SM $BASE $F
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|TR_DONE" $L/launch.status 2>/dev/null || st LAUNCH_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; X=$W/examples/perf_hil/experiments; T=$X/wifitc
st MERGING
cd $W && git fetch -q origin ab/algo-impl && git merge -q --no-edit -m "Merge branch 'ab/algo-impl' ($(git rev-parse --short origin/ab/algo-impl)) into ab/wifi-adaptive-s1 for the train-fix smoke

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>" origin/ab/algo-impl >>$L/launch.log 2>&1 || { git merge --abort 2>/dev/null; st MERGE_FAIL; exit 1; }
git push -q origin ab/wifi-adaptive-s1 >>$L/launch.log 2>&1 || { st PUSH_FAIL; exit 1; }
LIB=$(git rev-parse --short origin/ab/algo-impl); TREE=$(git rev-parse --short HEAD); echo "lib=$LIB tree=$TREE" >> $L/launch.log
st BUILDING "lib=$LIB tree=$TREE"
flock -w 600 /tmp/rig.lock bash -c "$X/t1pi/t1pi_build.sh && $T/wtc_build_trace.sh" >> $L/build.log 2>&1 || { st BUILD_FAIL "see build.log"; exit 1; }
grep -q LARGE_TRACE_OK $L/build.log || { st BUILD_FAIL "no LARGE_TRACE_OK"; exit 1; }
st SMOKE_RUNNING "lib=$LIB tree=$TREE"
cd $T
export CELLS=rel_large COPIES=A ROUNDS=1 FIRST_ROUND=1 LARGE_BIN=large_trace DUR_LARGE=60
for sz in 1048576:rl1m 131072:rl128k; do
  n=${sz##*:}; z=${sz%%:*}
  FWS="tickle-ad tickle-ad-fmtu" RATE_STEP="20:4 40:30" ARMS=M1 OUT=$SM/RS/$n LARGE_SZ=$z ./wtc_run.sh
  FWS="tickle-ad tickle-ad-fmtu" NETEM_SCHEDULE=N2 ARMS=N2 OUT=$SM/N2/$n LARGE_SZ=$z ./wtc_run.sh
  FWS="tickle-ad tickle-ad-fmtu" RATE_STEP="0:20 5:19 10:6 15:24 20:26 25:7 30:14 35:15 40:25 45:12 50:25 55:25 60:14 65:8 70:18 75:16 80:12 85:22 90:30 95:9 100:22 105:25 110:23 115:17 120:17 125:27 130:16 135:16 140:11 145:20 150:7 155:23 160:28 165:12 170:27 175:29" ARMS=M1 OUT=$SM/P7/$n LARGE_SZ=$z ./wtc_run.sh
  FWS="tickle-ad tickle-ad-fmtu" ARMS=S1 OUT=$SM/S1/$n LARGE_SZ=$z ./wtc_run.sh
  FWS="tickle-ad tickle-ad-fmtu" ARMS=M1 OUT=$SM/M1/$n LARGE_SZ=$z ./wtc_run.sh
done
# floor-risk check: ADAPTIVE 448b685f (8874b11f tree, ~/t1pi_bin448) on the same N2 1 MiB cell
WTC_PI_BIN=t1pi_bin448 FWS="tickle-ad" NETEM_SCHEDULE=N2 ARMS=N2 OUT=$BASE/N2/rl1m LARGE_SZ=1048576 ./wtc_run.sh
echo SMOKE_DONE >> $L/launch.log
n=$(find $SM -name "*.done" | wc -l); [ "$n" -ge 20 ] || { st SMOKE_FAIL "only $n of 20 runs done"; exit 1; }
python3 $T/wtc_train_gate.py $SM > $L/gate.txt 2>&1; rc=$?
if [ $rc != 0 ]; then st GATE_FAIL "lib=$LIB"; exit 1; fi
st GATE_PASS "lib=$LIB tree=$TREE"; sleep 2
st TR_RUNNING "lib=$LIB tree=$TREE started $(date +%m-%dT%H:%M)"
OUT_BASE=$F ./wtc_chainTR.sh > $F/chainTR.out 2>&1
if grep -q TR_DONE $F/chainTR.out; then st TR_DONE "runs $(find $F -name '*.done' | wc -l)"; else st TR_FAIL "see full/chainTR.out"; fi
