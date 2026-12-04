#!/usr/bin/env bash
# S2 1 MiB AUTO-only collapse-rate A/B (coordinator 2026-12-04, second): 7fb539cc (ab/algo-2.3; t1pi_bin_tail_a) vs bdec801c (t1pi_bin_bdec,
# same bench), AUTO arm only, 12 rounds interleaved (24 runs), pcaps on. Score: wtc_collapse.py --cell=S2, undelivered, p50 / p99 / max. Report only.
# Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_s2auto_20261204; RR=$HOME/rig_results_safe; mkdir -p $L
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st S2A_FAIL "launcher exited early"' EXIT
for h in ci@10.1.1.214 ci@10.1.1.213; do ssh -n $O $h '[ -x ~/t1pi_bin_tail_a/large_trace ] && [ -x ~/t1pi_bin_bdec/large_trace ]' || { st S2A_FAIL "binaries missing on $h"; exit 1; }; done
T=~/tmp_build/wad/examples/perf_hil/experiments/wifitc; cd $T
st S2A_RUNNING "7fb539cc vs bdec801c, S2 1 MiB AUTO, 12 rounds"
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad"
for r in $(seq 1 12); do for b in a7 bdec; do
  [ $b = a7 ] && pb=t1pi_bin_tail_a || pb=t1pi_bin_bdec
  WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=S2 OUT=$L/$b/S2/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1
  echo "ROUND_DONE $r $b $(date +%H:%M)" >> $L/launch.log
done; done
n=$(find $L -name "*.done" | wc -l); [ "$n" -ge 24 ] || { st S2A_FAIL "only $n of 24 runs"; exit 1; }
{ python3 wtc_collapse.py --cell=S2 7fb539cc=$L/a7 bdec801c=$L/bdec
  for b in a7 bdec; do echo "undelivered $b:"; python3 wtc_undelivered.py $L/$b S2:rl1m; done
  python3 wtc_tails.py cand=$L/a7 --ref bdec801c=$L/bdec --cells S2:rl1m --dds $RR/wtc_train10_20261202/full 2>/dev/null; } > $L/result.txt 2>&1
st S2A_DONE "$(grep TOTAL $L/result.txt | grep collapse | tr '\n' ' ')"
