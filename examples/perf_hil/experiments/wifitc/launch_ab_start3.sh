#!/usr/bin/env bash
# N4 tail fix A/B (coordinator 2026-12-03): ab/algo-2.3-start3 (c64ae3be, on aa394c1e) vs aa394c1e (t1pi_bin), N4, P5b, S1, S2, M2 1 MiB, both
# TickLE arms, 3 rounds interleaved per cell, pcaps off; report p50 / p99 / max per cell (wtc_tails.py) and collapses / undelivered. Report only.
# Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_ab_start3_20261203; mkdir -p $L
RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"; CLI=ci@10.1.1.214; SRV=ci@10.1.1.213
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st AB3_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; T=$W/examples/perf_hil/experiments/wifitc
cd $W && git fetch -q origin ab/algo-2.3-start3 || { st AB3_FAIL "no ab/algo-2.3-start3"; exit 1; }
CAND=$(git rev-parse --short origin/ab/algo-2.3-start3)
git merge-base --is-ancestor aa394c1e origin/ab/algo-2.3-start3 || { st AB3_FAIL "$CAND not on aa394c1e"; exit 1; }
git merge-base --is-ancestor origin/ab/algo-2.3-start2 HEAD || { st AB3_FAIL "harness tree lacks aa394c1e"; exit 1; }
st AB3_BUILD "candidate=$CAND"
WT=$HOME/tmp_build/start3_wt; git worktree remove --force $WT 2>/dev/null; rm -rf $WT
git worktree add -q --detach $WT HEAD >>$L/launch.log 2>&1 && git -C $WT -c user.name=rig -c user.email=rig@localhost merge -q --no-edit origin/ab/algo-2.3-start3 >>$L/launch.log 2>&1 || { st AB3_FAIL "candidate merge"; exit 1; }
exec 9>/tmp/rig.lock; flock -w 600 9 || { st AB3_FAIL "rig lock"; exit 1; }
for h in $CLI $SRV; do ssh -n $O $h 'rm -rf ~/t1pi_bin_start3 && cp -a ~/t1pi_bin ~/t1pi_bin_start3'; done
ssh -n $O $CLI 'rm -rf ~/t1pi_src_start3 && mkdir -p ~/t1pi_src_start3'
git -C $WT archive HEAD | ssh $O $CLI 'tar -x -C ~/t1pi_src_start3'
ssh -n $O $CLI 'cd ~/t1pi_src_start3 && cc -O2 -DNDEBUG -Wall -Dtt_RATE_TRACE -DR4_TRACE -Dtt_MAX_BUFFER_LENGTH=65507 -Dtt_LARGE_SAMPLES=1 -Dtt_SEGMENT_ENABLED=0 -Dtt_RELIABLE_STATS -Iinclude -Isrc -o ~/t1pi_bin_start3/large_trace examples/perf_hil/experiments/large_sample_bench.c src/tickle.c src/encoding.c src/log.c src/hal_linux.c -lpthread -lm' >>$L/build.log 2>&1 || { st AB3_FAIL "candidate build"; exit 1; }
ssh -n $O $CLI 'cat ~/t1pi_bin_start3/large_trace' | ssh $O $SRV 'cat > ~/t1pi_bin_start3/large_trace && chmod +x ~/t1pi_bin_start3/large_trace'
flock -u 9; git worktree remove --force $WT
st AB3_RUNNING "candidate=$CAND vs aa394c1e"
cd $T
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
for w in N4 P5b S1 S2 M2; do for r in 1 2 3; do for b in start3 base; do
  [ $b = start3 ] && pb=t1pi_bin_start3 || pb=t1pi_bin
  case $w in
  S1 | S2 | M2) WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=$w OUT=$L/$b/$w/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
  N4) WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r NETEM_SCHEDULE=N4 DUR_LARGE=180 ARMS=N4 OUT=$L/$b/N4/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
  P5b) read -r dur steps < <(python3 wtc_schedules.py P5b); WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$L/$b/P5b/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
  esac >> $L/run.log 2>&1
  echo "ROUND_DONE $w $r $b $(date +%H:%M)" >> $L/launch.log
done; done; done
n=$(find $L/start3 $L/base -name "*.done" | wc -l); [ "$n" -ge 60 ] || { st AB3_FAIL "only $n of 60 runs"; exit 1; }
python3 wtc_tails.py cand=$L/start3 --ref aa394c1e=$L/base --cells N4:rl1m,P5b:rl1m,S1:rl1m,S2:rl1m,M2:rl1m --dds $D10 > $L/tails.md 2>&1
{ for w in S1 S2; do python3 wtc_collapse.py --cell=$w start3=$L/start3 aa394c1e=$L/base | grep TOTAL; done
  echo "candidate:"; python3 wtc_undelivered.py $L/start3 N4:rl1m P5b:rl1m S1:rl1m S2:rl1m M2:rl1m | tail -3
  echo "aa394c1e:"; python3 wtc_undelivered.py $L/base N4:rl1m P5b:rl1m S1:rl1m S2:rl1m M2:rl1m | tail -3; } > $L/collapse.txt 2>&1
st AB3_DONE "candidate=$CAND"
