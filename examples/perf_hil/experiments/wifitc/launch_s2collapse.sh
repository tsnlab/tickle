#!/usr/bin/env bash
# S2 1 MiB start-up collapse frequency check: 2e200dcf (t1pi_bin, rebuilt at the S2 settle) vs 8d4a5d71 (t1pi_bin_ab_base), both TickLE arms,
# 4 rounds interleaved, pcaps on. Diagnosis only. Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_s2collapse_20261203; mkdir -p $L
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st COLLAPSE_FAIL "launcher exited early"' EXIT
for h in ci@10.1.1.214 ci@10.1.1.213; do ssh -n $O $h '[ -x ~/t1pi_bin_ab_base/large_trace ] && [ -x ~/t1pi_bin/large_trace ]' || { st COLLAPSE_FAIL "binaries missing on $h"; exit 1; }; done
T=~/tmp_build/wad/examples/perf_hil/experiments/wifitc; cd $T
st COLLAPSE_RUNNING
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
for r in 1 2 3 4; do for b in cur base; do
  [ $b = cur ] && pb=t1pi_bin || pb=t1pi_bin_ab_base
  WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=S2 OUT=$L/$b/S2/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1
  echo "ROUND_DONE $r $b $(date +%H:%M)" >> $L/launch.log
done; done
n=$(find $L -name "*.done" | wc -l); [ "$n" -ge 16 ] || { st COLLAPSE_FAIL "only $n of 16 runs"; exit 1; }
st COLLAPSE_DONE "runs $n"
