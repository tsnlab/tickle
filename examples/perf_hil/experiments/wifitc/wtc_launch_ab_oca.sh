#!/usr/bin/env bash
# Research A/B of ab/algo-2.3-oc-a pinned at f0985441 (the spread-overcount library change alone on 7fb539cc; RESEARCH ONLY, not a candidate) vs the winner build (t1pi_bin = 7fb539cc) on P5a, P5b, S2,
# N4, P6 1 MiB, 3 runs per arm, interleaved; report only (coordinator 2026-12-03). Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_ab_ocres_20261204; AB=$L; mkdir -p $L
RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"; CLI=ci@10.1.1.214; SRV=ci@10.1.1.213
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st ABOC_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; T=$W/examples/perf_hil/experiments/wifitc; CAND=7fb539cc
# --- 4. oc research A/B (report only)
cd $W && git fetch -q origin ab/algo-2.3-oc-a || { st ABOC_FAIL "no ab/algo-2.3-oc-a"; exit 1; }
git cat-file -e f0985441^{commit} 2>/dev/null && git merge-base --is-ancestor f0985441 origin/ab/algo-2.3-oc-a && git merge-base --is-ancestor 7fb539cc f0985441 || { st ABOC_FAIL "f0985441 not on ab/algo-2.3-oc-a or not on 7fb539cc"; exit 1; }
for h in $CLI $SRV; do ssh -n $O $h 'cmp -s ~/t1pi_bin/large_trace ~/t1pi_bin_tail_a/large_trace' || { st ABOC_FAIL "t1pi_bin is not the 7fb539cc build on $h"; exit 1; }; done
OC=f0985441
WT=$HOME/tmp_build/oc_wt; git worktree remove --force $WT 2>/dev/null; rm -rf $WT
git worktree add -q --detach $WT HEAD >>$L/launch.log 2>&1 && git -C $WT -c user.name=rig -c user.email=rig@localhost merge -q --no-edit f0985441 >>$L/launch.log 2>&1 || { st ABOC_FAIL "oc merge"; exit 1; }
exec 9>/tmp/rig.lock; flock -w 600 9 || { st ABOC_FAIL "rig lock"; exit 1; }
for h in $CLI $SRV; do ssh -n $O $h 'rm -rf ~/t1pi_bin_oc && cp -a ~/t1pi_bin ~/t1pi_bin_oc'; done
ssh -n $O $CLI 'rm -rf ~/t1pi_src_oc && mkdir -p ~/t1pi_src_oc'; git -C $WT archive HEAD | ssh $O $CLI 'tar -x -C ~/t1pi_src_oc'
ssh -n $O $CLI 'cd ~/t1pi_src_oc && cc -O2 -DNDEBUG -Wall -Dtt_RATE_TRACE -DR4_TRACE -Dtt_MAX_BUFFER_LENGTH=65507 -Dtt_LARGE_SAMPLES=1 -Dtt_SEGMENT_ENABLED=0 -Dtt_RELIABLE_STATS -Iinclude -Isrc -o ~/t1pi_bin_oc/large_trace examples/perf_hil/experiments/large_sample_bench.c src/tickle.c src/encoding.c src/log.c src/hal_linux.c -lpthread -lm' >>$L/build.log 2>&1 || { st ABOC_FAIL "oc build"; exit 1; }
ssh -n $O $CLI 'cat ~/t1pi_bin_oc/large_trace' | ssh $O $SRV 'cat > ~/t1pi_bin_oc/large_trace && chmod +x ~/t1pi_bin_oc/large_trace'
flock -u 9; git worktree remove --force $WT
st ABOC_RUNNING "oc=$OC vs $CAND"
cd $T
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 DDS_TRACE=1 PCAP=1 FWS="tickle-ad tickle-ad-fmtu"
for w in P5a P5b S2 N4 P6; do for r in 1 2 3; do for b in oc win; do
  [ $b = oc ] && pb=t1pi_bin_oc || pb=t1pi_bin
  case $w in
  S2) WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=S2 OUT=$AB/$b/S2/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
  N4) WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r NETEM_SCHEDULE=N4 DUR_LARGE=180 ARMS=N4 OUT=$AB/$b/N4/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
  P*) read -r dur steps < <(python3 wtc_schedules.py $w); WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$AB/$b/$w/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
  esac >> $L/run.log 2>&1
done; done; done
python3 wtc_tails.py cand=$AB/oc --ref winner=$AB/win --cells P5a:rl1m,P5b:rl1m,S2:rl1m,N4:rl1m,P6:rl1m --dds $D10 > $L/ab_oc_tails.md 2>&1
st ABOC_DONE "oc=$OC vs aa394c1e"
