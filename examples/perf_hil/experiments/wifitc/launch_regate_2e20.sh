#!/usr/bin/env bash
# Re-gate of the 2e200dcf smoke's single-run failures (N4 1 MiB, P5b 1 MiB, P5a 128 KiB): 3 runs per arm on the build already on the Pis.
# Terminal marker on every path. No full benchmark.
L=$HOME/rig_results_safe/wtc_regate_2e20_20261203; N=$L/runs; mkdir -p $N
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st REGATE_FAIL "launcher exited early"' EXIT
T=~/tmp_build/wad/examples/perf_hil/experiments/wifitc; cd $T
st REGATE_RUNNING "lib=$(git -C ~/tmp_build/wad rev-parse --short origin/ab/algo-2.3)"
export CELLS=rel_large COPIES=A ROUNDS=3 FIRST_ROUND=1 LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
NETEM_SCHEDULE=N4 DUR_LARGE=180 ARMS=N4 OUT=$N/N4/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1
read -r dur steps < <(python3 wtc_schedules.py P5b); RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$N/P5b/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1
read -r dur steps < <(python3 wtc_schedules.py P5a); RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$N/P5a/rl128k LARGE_SZ=131072 ./wtc_run.sh >> $L/run.log 2>&1
n=$(find $N -name "*.done" | wc -l); [ "$n" -ge 18 ] || { st REGATE_FAIL "only $n of 18 runs done"; exit 1; }
st REGATE_DONE "runs $n"
