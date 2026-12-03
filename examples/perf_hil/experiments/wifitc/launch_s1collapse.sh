#!/usr/bin/env bash
# S1 1 MiB start-up collapse frequency check: de3a0c55 (START fix, t1pi_bin) vs 2e200dcf (t1pi_bin_ab_s2b), both TickLE arms, 4 rounds
# interleaved, pcaps on. Diagnosis only. Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_s1collapse_20261203; mkdir -p $L
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st S1C_FAIL "launcher exited early"' EXIT
T=~/tmp_build/wad/examples/perf_hil/experiments/wifitc; cd $T
st S1C_RUNNING
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
for r in 1 2 3 4; do for b in start b2e20; do
  [ $b = start ] && pb=t1pi_bin || pb=t1pi_bin_ab_s2b
  WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=S1 OUT=$L/$b/S1/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1
  echo "ROUND_DONE $r $b $(date +%H:%M)" >> $L/launch.log
done; done
n=$(find $L -name "*.done" | wc -l); [ "$n" -ge 16 ] || { st S1C_FAIL "only $n of 16 runs"; exit 1; }
python3 wtc_collapse.py --cell=S1 start=$L/start b2e20=$L/b2e20 > $L/collapse.txt 2>&1
st S1C_DONE "$(grep TOTAL $L/collapse.txt | tr '\n' ' ')"
