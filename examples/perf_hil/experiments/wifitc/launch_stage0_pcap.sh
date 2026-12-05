#!/usr/bin/env bash
# Stage-0 pcap run (coordinator 2026-12-05), report only: 7fb539cc (ab/algo-2.3; t1pi_bin_tail_a) on N2 1 MiB, M2 128 KiB, N4 128 KiB, both TickLE
# arms, 6 runs each, pcaps on both taps (writer: cli.pcap, reader: srv.pcap). DDS references: wtc_train10 (2026-12-02, profiles unchanged since
# 2026-11-29), 3 runs each. Report: pooled p50/p99/max vs both DDS stacks, collapses, undelivered, pcap paths. Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_stage0_pcap_20261205; mkdir -p $L; RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st S0P_FAIL "launcher exited early"' EXIT
for h in ci@10.1.1.214 ci@10.1.1.213; do ssh -n $O $h '[ -x ~/t1pi_bin_tail_a/large_trace ]' || { st S0P_FAIL "7fb539cc binary missing on $h"; exit 1; }; done
T=~/tmp_build/wad/examples/perf_hil/experiments/wifitc; cd $T
st S0P_RUNNING "7fb539cc, N2 1 MiB / M2 128 KiB / N4 128 KiB, 6 rounds"
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu" WTC_PI_BIN=t1pi_bin_tail_a
for r in $(seq 1 6); do
  FIRST_ROUND=$r ROUNDS=$r NETEM_SCHEDULE=N2 DUR_LARGE=180 ARMS=N2 OUT=$L/runs/N2/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1
  FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=M2 OUT=$L/runs/M2/rl128k LARGE_SZ=131072 ./wtc_run.sh >> $L/run.log 2>&1
  FIRST_ROUND=$r ROUNDS=$r NETEM_SCHEDULE=N4 DUR_LARGE=180 ARMS=N4 OUT=$L/runs/N4/rl128k LARGE_SZ=131072 ./wtc_run.sh >> $L/run.log 2>&1
  echo "ROUND_DONE $r $(date +%H:%M)" >> $L/launch.log
done
n=$(find $L/runs -name "*.done" | wc -l); [ "$n" -ge 36 ] || { st S0P_FAIL "only $n of 36 runs"; exit 1; }
p=$(find $L/runs -name "*.cli.pcap" -size +1k | wc -l); q=$(find $L/runs -name "*.srv.pcap" -size +1k | wc -l)
[ "$p" -ge 36 ] && [ "$q" -ge 36 ] || { st S0P_FAIL "pcaps missing: cli $p, srv $q of 36"; exit 1; }
python3 wtc_tails.py cand=$L/runs --ref none=$L/none --cells N2:rl1m,M2:rl128k,N4:rl128k --dds $D10 > $L/tails.md 2>&1
{ python3 wtc_collapse.py --cell=N2 --size=rl1m 7fb539cc=$L/runs; python3 wtc_collapse.py --cell=M2 --size=rl128k 7fb539cc=$L/runs; python3 wtc_collapse.py --cell=N4 --size=rl128k 7fb539cc=$L/runs
  echo "undelivered:"; python3 wtc_undelivered.py $L/runs N2:rl1m M2:rl128k N4:rl128k; } > $L/collapse.txt 2>&1
find $L/runs -name "*.pcap" | sort > $L/pcaps.txt
st S0P_DONE "36 runs, pcaps cli $p srv $q"
