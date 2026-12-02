#!/usr/bin/env bash
# S2 start-up A/B (coordinator 2026-12-02): base 8d4a5d71 (t1pi_bin_ab_base) vs (b) ab/algo-2.3-s2b vs (b)+(c) ab/algo-2.3-s2c (skipped and
# marked if the branch is missing), both TickLE arms, 3 runs per arm, on S2, S1, N2, P3, N4 and M2 1 MiB (N4/M2: (c)'s predicted cost), the builds alternating per cell. Tap counts
# and pcaps per run. Terminal marker on every path. No full benchmark.
L=$HOME/rig_results_safe/wtc_ab_s2_20261202; mkdir -p $L
RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full; P519=$RR/wtc_train5_20261130/full
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"; CLI=ci@10.1.1.214; SRV=ci@10.1.1.213
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st S2AB_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; T=$W/examples/perf_hil/experiments/wifitc
st S2AB_PREP
cd $W
BUILDS="base"
for v in s2b s2c; do
  if git fetch -q origin ab/algo-2.3-$v 2>/dev/null; then BUILDS="$BUILDS $v"; echo "$v=$(git rev-parse --short origin/ab/algo-2.3-$v)" >> $L/launch.log
  else echo "SKIPPED $v: branch ab/algo-2.3-$v not on origin" >> $L/launch.log; fi
done
[ "$BUILDS" != base ] || { st S2AB_FAIL "neither candidate branch on origin"; exit 1; }
exec 9>/tmp/rig.lock; flock -w 600 9 || { st S2AB_FAIL "rig lock"; exit 1; }
for h in $CLI $SRV; do ssh -n $O $h '[ -x ~/t1pi_bin_ab_base/large_trace ] && cmp -s ~/t1pi_bin/large_trace ~/t1pi_bin_ab_base/large_trace' || { st S2AB_FAIL "base binary missing or not 8d4a5d71's"; exit 1; }; done
for v in $BUILDS; do
  [ $v = base ] && continue
  st S2AB_BUILD "$v"
  WT=$HOME/tmp_build/ab_${v}_wt; git worktree remove --force $WT 2>/dev/null; rm -rf $WT
  git worktree add -q --detach $WT HEAD >>$L/launch.log 2>&1 || { st S2AB_FAIL "worktree $v"; exit 1; }
  git -C $WT -c user.name=rig -c user.email=rig@localhost merge -q --no-edit origin/ab/algo-2.3-$v >>$L/launch.log 2>&1 || { st S2AB_FAIL "$v does not merge"; exit 1; }
  echo "$v tree $(git -C $WT rev-parse --short HEAD)" >> $L/launch.log
  # (c) only: the bench also prints tt_RateControl.repair_holds (times new data waited for repairs); a local edit in this throwaway worktree
  if grep -q "repair_holds" $WT/include/tickle/tickle.h; then
    python3 - $WT/examples/perf_hil/experiments/large_sample_bench.c <<'PYB' >>$L/launch.log 2>&1 || { st S2AB_FAIL "bench edit $v"; exit 1; }
import sys
p = sys.argv[1]; s = open(p).read()
a = '"trains_sent=%u retrains_sent=%u retrain_answers=%u train_skips=%u retrain_skips=%u",'
b = '(unsigned)rate->train_skips, (unsigned)rate->retrain_skips);'
assert s.count(a) == 1 and s.count(b) == 1
s = s.replace(a, '"trains_sent=%u retrains_sent=%u retrain_answers=%u train_skips=%u retrain_skips=%u repair_holds=%u",')
s = s.replace(b, '(unsigned)rate->train_skips, (unsigned)rate->retrain_skips, (unsigned)rate->repair_holds);')
open(p, "w").write(s); print("bench: repair_holds added for this build")
PYB
    git -C $WT -c user.name=rig -c user.email=rig@localhost commit -q -am "bench: repair_holds (local, not pushed)" >>$L/launch.log 2>&1
  fi
  for h in $CLI $SRV; do ssh -n $O $h "rm -rf ~/t1pi_bin_ab_$v && cp -a ~/t1pi_bin ~/t1pi_bin_ab_$v"; done
  ssh -n $O $CLI "rm -rf ~/t1pi_src_$v && mkdir -p ~/t1pi_src_$v"
  git -C $WT archive HEAD | ssh $O $CLI "tar -x -C ~/t1pi_src_$v"
  ssh -n $O $CLI "cd ~/t1pi_src_$v && cc -O2 -DNDEBUG -Wall -Dtt_RATE_TRACE -DR4_TRACE -Dtt_MAX_BUFFER_LENGTH=65507 -Dtt_LARGE_SAMPLES=1 -Dtt_SEGMENT_ENABLED=0 -Dtt_RELIABLE_STATS -Iinclude -Isrc -o ~/t1pi_bin_ab_$v/large_trace examples/perf_hil/experiments/large_sample_bench.c src/tickle.c src/encoding.c src/log.c src/hal_linux.c -lpthread -lm" >>$L/build.log 2>&1 || { st S2AB_FAIL "build $v"; exit 1; }
  ssh -n $O $CLI "cat ~/t1pi_bin_ab_$v/large_trace" | ssh $O $SRV "cat > ~/t1pi_bin_ab_$v/large_trace && chmod +x ~/t1pi_bin_ab_$v/large_trace"
done
flock -u 9
st S2AB_RUNNING "builds: $BUILDS"
cd $T
export CELLS=rel_large COPIES=A ROUNDS=3 FIRST_ROUND=1 LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
for w in S2 S1 N2 P3 N4 M2; do
  for b in $BUILDS; do
    case $w in
    S1 | S2 | M2) WTC_PI_BIN=t1pi_bin_ab_$b DUR_LARGE=60 ARMS=$w OUT=$L/$b/$w/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
    N2 | N4) WTC_PI_BIN=t1pi_bin_ab_$b NETEM_SCHEDULE=$w DUR_LARGE=180 ARMS=$w OUT=$L/$b/$w/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
    P3) read -r dur steps < <(python3 wtc_schedules.py P3); WTC_PI_BIN=t1pi_bin_ab_$b RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$L/$b/P3/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
    esac >> $L/run.log 2>&1
    echo "CELL_DONE $b $w $(date +%H:%M)" >> $L/launch.log
  done
done
nb=$(echo $BUILDS | wc -w); n=$(find $L -name "*.done" | wc -l); [ "$n" -ge $((nb * 36)) ] || { st S2AB_FAIL "only $n of $((nb * 36)) runs done"; exit 1; }
for b in $BUILDS; do for c in S2/rl1m/rel_large/S2 S1/rl1m/rel_large/S1 N2/rl1m/rel_large/N2 P3/rl1m/rel_large/M1 N4/rl1m/rel_large/N4 M2/rl1m/rel_large/M2; do
  for f in $(cd $D10/$c && ls | grep -E "^r[0-9]+_(cyclonedds|fastdds)_A\."); do cp -p $D10/$c/$f $L/$b/$c/$f; done; done; done
for b in $BUILDS; do
  refs=""; for o in $BUILDS; do [ $o != $b ] && refs="$refs $o=$L/$o"; done
  FRESH_DDS=1 python3 wtc_train_score.py $L/$b $RR $refs 519fd93f=$P519 > $L/score_$b.md 2>>$L/score.err
  python3 wtc_tap_read.py $L/$b --json $L/tap_$b.json > $L/tap_$b.md 2>>$L/score.err
done
st S2AB_DONE "builds: $BUILDS runs $n"
