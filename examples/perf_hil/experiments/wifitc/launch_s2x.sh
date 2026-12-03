#!/usr/bin/env bash
# S2 1 MiB settle for the 391ecb74 add-on: rounds 4-6, c970a243 (t1pi_bin_391) vs 7fb539cc (t1pi_bin_tail_a), both arms, interleaved, pcaps on,
# into the add-on's own tree (wtc_ab_391e_20261203), then the pooled 6-vs-6 tail / collapse / undelivered report. Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_ab_391e_20261203; RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st S2X_FAIL "launcher exited early"' EXIT
T=~/tmp_build/wad/examples/perf_hil/experiments/wifitc; cd $T
st S2X_RUNNING "S2 1 MiB rounds 4-6, c970a243 vs 7fb539cc"
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
for r in 4 5 6; do for b in c391 win; do
  [ $b = c391 ] && pb=t1pi_bin_391 || pb=t1pi_bin_tail_a
  WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=S2 OUT=$L/$b/S2/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1
  echo "ROUND_DONE S2 $r $b $(date +%H:%M)" >> $L/launch.log
done; done
n=$(ls $L/c391/S2/rl1m/rel_large/S2/ $L/win/S2/rl1m/rel_large/S2/ | grep -c "\.done$"); [ "$n" -ge 24 ] || { st S2X_FAIL "only $n of 24 S2 runs"; exit 1; }
python3 wtc_tails.py cand=$L/c391 --ref 7fb539cc=$L/win --cells M1:rl128k,S1:rl1m,S2:rl1m --dds $D10 > $L/tails_s2x6.md 2>&1
{ for w in S1 S2; do python3 wtc_collapse.py --cell=$w c391=$L/c391 7fb539cc=$L/win | grep TOTAL; done
  for b in c391 win; do echo "$b:"; python3 wtc_undelivered.py $L/$b M1:rl128k S1:rl1m S2:rl1m | tail -3; done; } > $L/collapse_s2x6.txt 2>&1
st S2X_DONE "S2 6 vs 6"
