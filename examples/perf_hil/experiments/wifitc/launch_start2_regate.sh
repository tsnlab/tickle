#!/usr/bin/env bash
# Re-gate of the aa394c1e smoke's misses (2026-12-03): the single-run cells N4 1 MiB, P5b 1 MiB, RS 1 MiB and P5a 128 KiB get runs 2-3 (both
# TickLE arms); S2 1 MiB pools the frequency check's 4 runs per arm of the same build (renamed r11-r14). Same scorer, gate and tail report.
# On GATE_PASS: the 180-run TickLE full benchmark (DDS reused). Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_start2_20261203; SM=$L/smoke; F=$L/full; FC=$L/freq; mkdir -p $F
RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full; P519=$RR/wtc_train5_20261130/full; P86=$RR/wtc_train4_20261130/full
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st LAUNCH_FAIL "re-gate launcher exited early"' EXIT
T=~/tmp_build/wad/examples/perf_hil/experiments/wifitc; cd $T
CAND=$(git -C ~/tmp_build/wad rev-parse --short origin/ab/algo-2.3-start2); TREE=$(git -C ~/tmp_build/wad rev-parse --short HEAD)
st REGATE_RUNNING "N4/P5b/RS 1 MiB, P5a 128 KiB runs 2-3; S2 pooled with the frequency check"
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu" FIRST_ROUND=2 ROUNDS=3
NETEM_SCHEDULE=N4 DUR_LARGE=180 ARMS=N4 OUT=$SM/N4/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1
read -r dur steps < <(python3 wtc_schedules.py P5b); RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$SM/P5b/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1
RATE_STEP="45:4 90:30" DUR_LARGE=135 ARMS=M1 OUT=$SM/RS/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1
read -r dur steps < <(python3 wtc_schedules.py P5a); RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$SM/P5a/rl128k LARGE_SZ=131072 ./wtc_run.sh >> $L/run.log 2>&1
for c in N4/rl1m/rel_large/N4 P5b/rl1m/rel_large/M1 RS/rl1m/rel_large/M1 P5a/rl128k/rel_large/M1; do
  n=$(ls $SM/$c/ | grep -cE "^r[23]_tickle-ad(-fmtu)?_A\.done$"); [ "$n" -ge 4 ] || { st REGATE_FAIL "$c: only $n of 4 re-gate runs"; exit 1; }; done
for f in $(ls $FC/start/S2/rl1m/rel_large/S2/ | grep -E "^r[1-4]_tickle-ad(-fmtu)?_A\."); do cp -p $FC/start/S2/rl1m/rel_large/S2/$f $SM/S2/rl1m/rel_large/S2/r1${f#r}; done
unset FIRST_ROUND ROUNDS
FRESH_DDS=1 python3 wtc_train_score.py $SM $RR 519fd93f=$P519 bdec801c=$D10 86e92d39=$P86 > $L/smoke_score.md 2>>$L/smoke_score.err || { st SCORE_FAIL "re-gate scorer"; exit 1; }
python3 wtc_tap_read.py $SM --json $L/smoke_tap.json > $L/smoke_tap.md 2>>$L/smoke_score.err
REF2E="$RR/wtc_train12_20261203/smoke,$RR/wtc_ab_s2_20261202/s2b,$RR/wtc_regate_2e20_20261203/runs"; REFBD="$D10,$RR/wtc_train9_20261201/smoke,$RR/wtc_s2settle_20261203/bdec"
python3 wtc_tails.py cand=$SM --ref 2e200dcf=$REF2E --ref bdec801c=$REFBD --cells P3:rl1m,P4:rl128k,S2:rl1m,M2:rl1m,S1:rl1m,P5a:rl1m,P5b:rl1m,N4:rl1m,RS:rl1m,P6:rl1m,P5a:rl128k,P6:rl128k,N2:rl128k,M1:rl128k > $L/smoke_tails_regate.md 2>&1
python3 wtc_train23_gate.py $L/smoke_score.md $L/smoke_tap.json --refs 519fd93f,bdec801c --retx P3:rl1m:AUTO:600 --except P5a:rl128k:fmtu > $L/gate_regate.txt 2>&1 || { st GATE_FAIL "candidate=$CAND after the 3-run re-gate"; exit 1; }
st GATE_PASS "candidate=$CAND tree=$TREE (after the re-gate)"; sleep 2
unset PCAP FWS
st TR_RUNNING "candidate=$CAND tree=$TREE started $(date +%m-%dT%H:%M)"
NO_FIXED=1 TAPSTATS=1 DDS_TRACE=1 OUT_BASE=$F ./wtc_chainTR.sh > $F/chainTR.out 2>&1
grep -q TR_DONE $F/chainTR.out || { st TR_FAIL "see full/chainTR.out"; exit 1; }
for c in $(cd $F && find . -mindepth 4 -maxdepth 4 -type d -path "*/rel_large/*"); do [ -d $D10/$c ] || continue
  for f in $(cd $D10/$c && ls | grep -E "^r[0-9]+_(cyclonedds|fastdds)_A\."); do cp -p $D10/$c/$f $F/$c/$f; done; done
FRESH_DDS=1 python3 wtc_train_score.py $F $RR 519fd93f=$P519 bdec801c=$D10 86e92d39=$P86 > $L/score.md 2>$L/score.err && python3 wtc_train_compact.py $L/score.md > $L/score_compact.md && python3 wtc_tap_read.py $F --json $L/tap.json > $L/tap_runs.md || { st SCORE_FAIL "full scorer"; exit 1; }
st TR_DONE "runs $(find $F -name '*.done' | wc -l) (incl. the reused DDS)"
