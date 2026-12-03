#!/usr/bin/env bash
# Tail A/B (coordinator 2026-12-03): aa394c1e (t1pi_bin, the winner build) vs A (A_REF: START/CRUISE over-send fix) vs A+B' (AB_REF, optional:
# + ADAPTIVE-only repair timing), S1, S2, N4, P5b, M2 1 MiB, both TickLE arms, 3 rounds, builds interleaved per round, pcaps on. Report p50 /
# p99 / max per cell against CycloneDDS / Fast DDS (wtc_train10), collapses, undelivered. Cells (coordinator 2026-12-03): S1, S2, N4, P5b, M2,
# RS 1 MiB and M1 128 KiB. Report only. Terminal marker on every path.
: "${A_REF:?A_REF}"
L=$HOME/rig_results_safe/wtc_ab_tail_20261203; mkdir -p $L
RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"; CLI=ci@10.1.1.214; SRV=ci@10.1.1.213
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st ABT_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; T=$W/examples/perf_hil/experiments/wifitc
cd $W && git fetch -q origin ab/algo-2.3-tail || { st ABT_FAIL "no ab/algo-2.3-tail"; exit 1; }
BUILDS="base a"; [ -n "${AB_REF:-}" ] && BUILDS="$BUILDS ab"
build() { # build <label> <ref>
  local v=$1 ref=$2 WT=$HOME/tmp_build/tail_${1}_wt
  git cat-file -e $ref^{commit} 2>/dev/null || { st ABT_FAIL "$ref not found"; exit 1; }
  git merge-base --is-ancestor aa394c1e $ref || { st ABT_FAIL "$ref is not on aa394c1e"; exit 1; }
  git worktree remove --force $WT 2>/dev/null; rm -rf $WT
  git worktree add -q --detach $WT HEAD >>$L/launch.log 2>&1 && git -C $WT -c user.name=rig -c user.email=rig@localhost merge -q --no-edit $ref >>$L/launch.log 2>&1 || { st ABT_FAIL "merge $ref"; exit 1; }
  for h in $CLI $SRV; do ssh -n $O $h "rm -rf ~/t1pi_bin_tail_$v && cp -a ~/t1pi_bin ~/t1pi_bin_tail_$v"; done
  ssh -n $O $CLI "rm -rf ~/t1pi_src_tail_$v && mkdir -p ~/t1pi_src_tail_$v"; git -C $WT archive HEAD | ssh $O $CLI "tar -x -C ~/t1pi_src_tail_$v"
  ssh -n $O $CLI "cd ~/t1pi_src_tail_$v && cc -O2 -DNDEBUG -Wall -Dtt_RATE_TRACE -DR4_TRACE -Dtt_MAX_BUFFER_LENGTH=65507 -Dtt_LARGE_SAMPLES=1 -Dtt_SEGMENT_ENABLED=0 -Dtt_RELIABLE_STATS -Iinclude -Isrc -o ~/t1pi_bin_tail_$v/large_trace examples/perf_hil/experiments/large_sample_bench.c src/tickle.c src/encoding.c src/log.c src/hal_linux.c -lpthread -lm" >>$L/build.log 2>&1 || { st ABT_FAIL "build $v"; exit 1; }
  ssh -n $O $CLI "cat ~/t1pi_bin_tail_$v/large_trace" | ssh $O $SRV "cat > ~/t1pi_bin_tail_$v/large_trace && chmod +x ~/t1pi_bin_tail_$v/large_trace"
  git worktree remove --force $WT; echo "built $v = $(git rev-parse --short $ref)" >> $L/launch.log; }
st ABT_BUILD "A=$A_REF AB=${AB_REF:-none}"
exec 9>/tmp/rig.lock; flock -w 600 9 || { st ABT_FAIL "rig lock"; exit 1; }
build a $A_REF; [ -n "${AB_REF:-}" ] && build ab $AB_REF
flock -u 9
st ABT_RUNNING "builds: $BUILDS"
cd $T
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
for c in S1:rl1m S2:rl1m N4:rl1m P5b:rl1m M2:rl1m RS:rl1m M1:rl128k; do w=${c%:*}; n=${c#*:}; z=$([ $n = rl1m ] && echo 1048576 || echo 131072)
 for r in 1 2 3; do for b in $BUILDS; do
  [ $b = base ] && pb=t1pi_bin || pb=t1pi_bin_tail_$b
  case $w in
  S1 | S2 | M1 | M2) WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=$w OUT=$L/$b/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
  N4) WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r NETEM_SCHEDULE=N4 DUR_LARGE=180 ARMS=N4 OUT=$L/$b/N4/$n LARGE_SZ=$z ./wtc_run.sh ;;
  RS) WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r RATE_STEP="45:4 90:30" DUR_LARGE=135 ARMS=M1 OUT=$L/$b/RS/$n LARGE_SZ=$z ./wtc_run.sh ;;
  P5b) read -r dur steps < <(python3 wtc_schedules.py P5b); WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$L/$b/P5b/$n LARGE_SZ=$z ./wtc_run.sh ;;
  esac >> $L/run.log 2>&1
  echo "ROUND_DONE $c $r $b $(date +%H:%M)" >> $L/launch.log
 done; done; done
CC=S1:rl1m,S2:rl1m,N4:rl1m,P5b:rl1m,M2:rl1m,RS:rl1m,M1:rl128k
for b in $BUILDS; do [ $b = base ] && continue
  python3 wtc_tails.py cand=$L/$b --ref aa394c1e=$L/base --cells $CC --dds $D10 > $L/tails_$b.md 2>&1; done
{ for w in S1 S2; do python3 wtc_collapse.py --cell=$w $(for b in $BUILDS; do printf "%s=%s " $b $L/$b; done) | grep TOTAL; done
  for b in $BUILDS; do echo "$b:"; python3 wtc_undelivered.py $L/$b S1:rl1m S2:rl1m N4:rl1m P5b:rl1m M2:rl1m RS:rl1m M1:rl128k | tail -2; done; } > $L/collapse.txt 2>&1
st ABT_DONE "builds: $BUILDS"
