#!/usr/bin/env bash
# Noise check on 8d4a5d71 (coordinator 2026-12-02): the build on the Pis after launch_train11 (t1pi_bin), both TickLE arms, 3 runs per arm on
# S2 1 MiB, N4 1 MiB, P5a 128 KiB, P4 128 KiB (24 runs); scored on 3-run medians against bdec801c's full run and 519fd93f. Tap counts and pcaps.
# Terminal marker on every path. No full benchmark.
L=$HOME/rig_results_safe/wtc_noise_8d4a_20261202; N=$L/runs; mkdir -p $N
RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full; P519=$RR/wtc_train5_20261130/full; P86=$RR/wtc_train4_20261130/full
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st NOISE_FAIL "launcher exited early"' EXIT
T=~/tmp_build/wad/examples/perf_hil/experiments/wifitc; cd $T
LIB=$(git -C ~/tmp_build/wad rev-parse --short origin/ab/algo-2.3)
st NOISE_RUNNING "lib=$LIB (Pis built at the burst-cap smoke)"
export CELLS=rel_large COPIES=A ROUNDS=3 FIRST_ROUND=1 LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
DUR_LARGE=60 ARMS=S2 OUT=$N/S2/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1; echo "CELL_DONE S2 $(date +%H:%M)" >> $L/launch.log
NETEM_SCHEDULE=N4 DUR_LARGE=180 ARMS=N4 OUT=$N/N4/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1; echo "CELL_DONE N4 $(date +%H:%M)" >> $L/launch.log
for w in P5a P4; do read -r dur steps < <(python3 wtc_schedules.py $w); RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$N/$w/rl128k LARGE_SZ=131072 ./wtc_run.sh >> $L/run.log 2>&1; echo "CELL_DONE $w $(date +%H:%M)" >> $L/launch.log; done
n=$(find $N -name "*.done" | wc -l); [ "$n" -ge 24 ] || { st NOISE_FAIL "only $n of 24 runs done"; exit 1; }
for c in S2/rl1m/rel_large/S2 N4/rl1m/rel_large/N4 P5a/rl128k/rel_large/M1 P4/rl128k/rel_large/M1; do
  for f in $(cd $D10/$c && ls | grep -E "^r[0-9]+_(cyclonedds|fastdds)_A\."); do cp -p $D10/$c/$f $N/$c/$f; done; done
FRESH_DDS=1 python3 wtc_train_score.py $N $RR 519fd93f=$P519 bdec801c=$D10 86e92d39=$P86 > $L/score.md 2>$L/score.err || { st NOISE_FAIL "scorer"; exit 1; }
python3 wtc_tap_read.py $N --json $L/tap.json > $L/tap.md 2>>$L/score.err
python3 wtc_train23_gate.py $L/score.md $L/tap.json --refs 519fd93f,bdec801c > $L/gate.txt 2>&1
st NOISE_DONE "lib=$LIB runs $n"
