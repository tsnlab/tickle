#!/usr/bin/env bash
# drainfix A/B (coordinator via the implementer, 2026-12-04), report only: ab/algo-2.3-drainfix 92367ee0 (a drain round that delivered >= 80 % of
# what it sent no longer lowers BtlBw) vs 7fb539cc (t1pi_bin_tail_a), both TickLE arms, interleaved per round, pcaps on. 1 MiB cells: S2 x6
# rounds; S1, P6, N4, P5a, P5b, P4, P7 x3 rounds. Score: collapses, undelivered, p50 / p99 / max vs the DDS stacks; P5a / P4 / P7 p50 vs
# 7fb539cc and CycloneDDS stated explicitly. Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_ab_drain_20261204; mkdir -p $L; RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"; CLI=ci@10.1.1.214; SRV=ci@10.1.1.213
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st ABD_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; T=$W/examples/perf_hil/experiments/wifitc
cd $W && git fetch -q origin ab/algo-2.3-drainfix || { st ABD_FAIL "no ab/algo-2.3-drainfix"; exit 1; }
git cat-file -e 92367ee0^{commit} && git merge-base --is-ancestor 92367ee0 origin/ab/algo-2.3-drainfix && git merge-base --is-ancestor 7fb539cc 92367ee0 || { st ABD_FAIL "92367ee0 not on the branch or not on 7fb539cc"; exit 1; }
st ABD_BUILD "92367ee0"
WT=$HOME/tmp_build/drain_wt; git worktree remove --force $WT 2>/dev/null; rm -rf $WT
git worktree add -q --detach $WT HEAD >>$L/launch.log 2>&1 && git -C $WT -c user.name=rig -c user.email=rig@localhost merge -q --no-edit 92367ee0 >>$L/launch.log 2>&1 || { st ABD_FAIL "merge"; exit 1; }
exec 9>/tmp/rig.lock; flock -w 600 9 || { st ABD_FAIL "rig lock"; exit 1; }
for h in $CLI $SRV; do ssh -n $O $h '[ -x ~/t1pi_bin_tail_a/large_trace ] && rm -rf ~/t1pi_bin_drain && cp -a ~/t1pi_bin_tail_a ~/t1pi_bin_drain' || { st ABD_FAIL "base binary on $h"; exit 1; }; done
ssh -n $O $CLI 'rm -rf ~/t1pi_src_drain && mkdir -p ~/t1pi_src_drain'; git -C $WT archive HEAD | ssh $O $CLI 'tar -x -C ~/t1pi_src_drain'
ssh -n $O $CLI 'cd ~/t1pi_src_drain && cc -O2 -DNDEBUG -Wall -Dtt_RATE_TRACE -DR4_TRACE -Dtt_MAX_BUFFER_LENGTH=65507 -Dtt_LARGE_SAMPLES=1 -Dtt_SEGMENT_ENABLED=0 -Dtt_RELIABLE_STATS -Iinclude -Isrc -o ~/t1pi_bin_drain/large_trace examples/perf_hil/experiments/large_sample_bench.c src/tickle.c src/encoding.c src/log.c src/hal_linux.c -lpthread -lm' >>$L/build.log 2>&1 || { st ABD_FAIL "build"; exit 1; }
ssh -n $O $CLI 'cat ~/t1pi_bin_drain/large_trace' | ssh $O $SRV 'cat > ~/t1pi_bin_drain/large_trace && chmod +x ~/t1pi_bin_drain/large_trace'
flock -u 9; git worktree remove --force $WT
st ABD_RUNNING "92367ee0 vs 7fb539cc"
cd $T
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
for c in S2:6 S1:3 P6:3 N4:3 P5a:3 P5b:3 P4:3 P7:3; do w=${c%:*}; nr=${c#*:}
  for r in $(seq 1 $nr); do for b in drain a7; do
    [ $b = drain ] && pb=t1pi_bin_drain || pb=t1pi_bin_tail_a
    case $w in
    S1 | S2) WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=$w OUT=$L/$b/$w/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
    N4) WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r NETEM_SCHEDULE=N4 DUR_LARGE=180 ARMS=N4 OUT=$L/$b/N4/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
    P*) read -r dur steps < <(python3 wtc_schedules.py $w); WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$L/$b/$w/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
    esac >> $L/run.log 2>&1
    echo "ROUND_DONE $w $r $b $(date +%H:%M)" >> $L/launch.log
  done; done; done
n=$(find $L/drain $L/a7 -name "*.done" | wc -l); [ "$n" -ge 108 ] || { st ABD_FAIL "only $n of 108 runs"; exit 1; }
CC=S2:rl1m,S1:rl1m,P6:rl1m,N4:rl1m,P5a:rl1m,P5b:rl1m,P4:rl1m,P7:rl1m
python3 wtc_tails.py cand=$L/drain --ref 7fb539cc=$L/a7 --cells $CC --dds $D10 > $L/tails.md 2>&1
{ for w in S1 S2; do python3 wtc_collapse.py --cell=$w drain=$L/drain 7fb539cc=$L/a7 | grep -E "TOTAL|COLLAPSE"; done
  for b in drain a7; do echo "undelivered $b:"; python3 wtc_undelivered.py $L/$b S2:rl1m S1:rl1m P6:rl1m N4:rl1m P5a:rl1m P5b:rl1m P4:rl1m P7:rl1m | tail -3; done; } > $L/collapse.txt 2>&1
st ABD_DONE "92367ee0 vs 7fb539cc"
