#!/usr/bin/env bash
# P5a candidate A/B (coordinator 2026-12-02): ab/algo-2.3-p5a (delivery readings capped after a drop-guard cut) against the burst-cap build
# (8d4a5d71, the build on the Pis after launch_train11) on P5a, S2 and N4 1 MiB, 3 runs per arm, both TickLE arms, the builds alternating per
# cell; DDS = the bdec801c full run's fresh CycloneDDS / Fast DDS runs (wtc_train10). Tap counts per run. Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_ab_p5a_20261202; mkdir -p $L
RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full; P519=$RR/wtc_train5_20261130/full
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"; CLI=ci@10.1.1.214; SRV=ci@10.1.1.213
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st AB_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; T=$W/examples/perf_hil/experiments/wifitc
st AB_PREP
cd $W && git fetch -q origin ab/algo-2.3-p5a 2>>$L/launch.log || { st AB_FAIL "no branch ab/algo-2.3-p5a on origin"; exit 1; }
CAND=$(git rev-parse --short origin/ab/algo-2.3-p5a); BASE=$(git rev-parse --short origin/ab/algo-2.3); HEADT=$(git rev-parse --short HEAD)
git merge-base --is-ancestor origin/ab/algo-2.3 HEAD || { st AB_FAIL "ab/wifi-adaptive-s1 does not contain ab/algo-2.3 $BASE"; exit 1; }
echo "candidate=$CAND base(algo-2.3)=$BASE harness tree=$HEADT" >> $L/launch.log
# the candidate's tree: a throwaway detached worktree = this harness tree + the candidate branch (the merge commit is on no branch, not pushed)
WT=$HOME/tmp_build/ab_p5a_wt; git worktree remove --force $WT 2>/dev/null; rm -rf $WT
git worktree add -q --detach $WT HEAD >>$L/launch.log 2>&1 || { st AB_FAIL "worktree"; exit 1; }
git -C $WT -c user.name=rig -c user.email=rig@localhost merge -q --no-edit origin/ab/algo-2.3-p5a >>$L/launch.log 2>&1 || { st AB_FAIL "candidate does not merge"; exit 1; }
CT=$(git -C $WT rev-parse --short HEAD)
st AB_BUILD "candidate=$CAND tree=$CT"
exec 9>/tmp/rig.lock; flock -w 600 9 || { st AB_FAIL "rig lock"; exit 1; }
for h in $CLI $SRV; do ssh -n $O $h 'rm -rf ~/t1pi_bin_ab_base ~/t1pi_bin_ab_p5a && cp -a ~/t1pi_bin ~/t1pi_bin_ab_base && cp -a ~/t1pi_bin ~/t1pi_bin_ab_p5a' || { st AB_FAIL "copy bins"; exit 1; }; done
ssh -n $O $CLI 'rm -rf ~/t1pi_src_p5a && mkdir -p ~/t1pi_src_p5a'
git -C $WT archive HEAD | ssh $O $CLI 'tar -x -C ~/t1pi_src_p5a'
ssh -n $O $CLI 'cd ~/t1pi_src_p5a && cc -O2 -DNDEBUG -Wall -Dtt_RATE_TRACE -DR4_TRACE -Dtt_MAX_BUFFER_LENGTH=65507 -Dtt_LARGE_SAMPLES=1 -Dtt_SEGMENT_ENABLED=0 -Dtt_RELIABLE_STATS -Iinclude -Isrc -o ~/t1pi_bin_ab_p5a/large_trace examples/perf_hil/experiments/large_sample_bench.c src/tickle.c src/encoding.c src/log.c src/hal_linux.c -lpthread -lm' >>$L/build.log 2>&1 || { st AB_FAIL "candidate build"; exit 1; }
ssh -n $O $CLI 'cat ~/t1pi_bin_ab_p5a/large_trace' | ssh $O $SRV 'cat > ~/t1pi_bin_ab_p5a/large_trace && chmod +x ~/t1pi_bin_ab_p5a/large_trace'
for h in $CLI $SRV; do ssh -n $O $h 'md5sum ~/t1pi_bin_ab_base/large_trace ~/t1pi_bin_ab_p5a/large_trace'; done >> $L/build.log
flock -u 9
st AB_RUNNING "candidate=$CAND base=$BASE"
cd $T
export CELLS=rel_large COPIES=A ROUNDS=3 FIRST_ROUND=1 LARGE_BIN=large_trace TAPSTATS=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
for w in P5a S2 N4; do
  for b in base p5a; do
    case $w in
    S2) WTC_PI_BIN=t1pi_bin_ab_$b DUR_LARGE=60 ARMS=S2 OUT=$L/$b/S2/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
    N4) WTC_PI_BIN=t1pi_bin_ab_$b NETEM_SCHEDULE=N4 DUR_LARGE=180 ARMS=N4 OUT=$L/$b/N4/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
    P5a) read -r dur steps < <(python3 wtc_schedules.py P5a); WTC_PI_BIN=t1pi_bin_ab_$b RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$L/$b/P5a/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
    esac
    echo "CELL_DONE $b $w $(date +%H:%M)" >> $L/launch.log
  done
done
n=$(find $L/base $L/p5a -name "*.done" | wc -l); [ "$n" -ge 36 ] || { st AB_FAIL "only $n of 36 runs done"; exit 1; }
for b in base p5a; do for c in P5a/rl1m/rel_large/M1 S2/rl1m/rel_large/S2 N4/rl1m/rel_large/N4; do
  for f in $(cd $D10/$c && ls | grep -E "^r[0-9]+_(cyclonedds|fastdds)_A\."); do cp -p $D10/$c/$f $L/$b/$c/$f; done; done; done
FRESH_DDS=1 python3 wtc_train_score.py $L/p5a $RR base=$L/base 519fd93f=$P519 > $L/score.md 2>$L/score.err || { st AB_FAIL "scorer"; exit 1; }
for b in base p5a; do python3 wtc_tap_read.py $L/$b --json $L/tap_$b.json > $L/tap_$b.md 2>>$L/score.err; done
st AB_DONE "candidate=$CAND base=$BASE"
