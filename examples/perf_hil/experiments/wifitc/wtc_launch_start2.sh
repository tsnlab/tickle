#!/usr/bin/env bash
# S1 start-up fix (ab/algo-2.3-start2, on top of de3a0c55), coordinator 2026-12-03:
#  1. build the candidate into t1pi_bin_start2; S1 and S2 1 MiB, both TickLE arms, 4 rounds each interleaved with 2e200dcf (t1pi_bin_ab_s2b),
#     pcaps on; pass: 0 start-up collapses and 0 undelivered samples on the candidate;
#  2. merge the START fix into ab/wifi-adaptive-s1, rebuild the Pis, the same 44-run smoke and gate (refs 519fd93f + bdec801c, P3 AUTO
#     retransmissions <= 600, P5a 128 KiB forced MTU = accepted exception), DDS reused from wtc_train10;
#     single-run AUTO misses on N4 1 MiB, P5b 1 MiB or N2 128 KiB are re-gated with 3 runs before they count;
#  3. on GATE_PASS: the 180-run TickLE full benchmark (DDS reused). Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_start2_20261203; FC=$L/freq; SM=$L/smoke; F=$L/full; mkdir -p $FC $SM $F
RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full; P519=$RR/wtc_train5_20261130/full; P86=$RR/wtc_train4_20261130/full
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"; CLI=ci@10.1.1.214; SRV=ci@10.1.1.213
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st LAUNCH_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; X=$W/examples/perf_hil/experiments; T=$X/wifitc
cd $W && git fetch -q origin ab/algo-2.3-start2 2>>$L/launch.log || { st FREQ_FAIL "no ab/algo-2.3-start2 on origin"; exit 1; }
CAND=$(git rev-parse --short origin/ab/algo-2.3-start2)
git merge-base --is-ancestor de3a0c55 origin/ab/algo-2.3-start2 || { st FREQ_FAIL "ab/algo-2.3-start2 $CAND is not on top of de3a0c55"; exit 1; }
echo "candidate=$CAND" >> $L/launch.log
# --- 1. frequency check
st FREQ_BUILD "candidate=$CAND"
WT=$HOME/tmp_build/start2_wt; git worktree remove --force $WT 2>/dev/null; rm -rf $WT
git worktree add -q --detach $WT HEAD >>$L/launch.log 2>&1 && git -C $WT -c user.name=rig -c user.email=rig@localhost merge -q --no-edit origin/ab/algo-2.3-start2 >>$L/launch.log 2>&1 || { st FREQ_FAIL "candidate worktree/merge"; exit 1; }
exec 9>/tmp/rig.lock; flock -w 600 9 || { st FREQ_FAIL "rig lock"; exit 1; }
for h in $CLI $SRV; do ssh -n $O $h 'rm -rf ~/t1pi_bin_start2 && cp -a ~/t1pi_bin ~/t1pi_bin_start2'; done
ssh -n $O $CLI 'rm -rf ~/t1pi_src_start2 && mkdir -p ~/t1pi_src_start2'
git -C $WT archive HEAD | ssh $O $CLI 'tar -x -C ~/t1pi_src_start2'
ssh -n $O $CLI 'cd ~/t1pi_src_start2 && cc -O2 -DNDEBUG -Wall -Dtt_RATE_TRACE -DR4_TRACE -Dtt_MAX_BUFFER_LENGTH=65507 -Dtt_LARGE_SAMPLES=1 -Dtt_SEGMENT_ENABLED=0 -Dtt_RELIABLE_STATS -Iinclude -Isrc -o ~/t1pi_bin_start2/large_trace examples/perf_hil/experiments/large_sample_bench.c src/tickle.c src/encoding.c src/log.c src/hal_linux.c -lpthread -lm' >>$L/build.log 2>&1 || { st FREQ_FAIL "candidate build"; exit 1; }
ssh -n $O $CLI 'cat ~/t1pi_bin_start2/large_trace' | ssh $O $SRV 'cat > ~/t1pi_bin_start2/large_trace && chmod +x ~/t1pi_bin_start2/large_trace'
flock -u 9; git worktree remove --force $WT
ssh -n $O $CLI '[ -x ~/t1pi_bin_ab_s2b/large_trace ]' || { st FREQ_FAIL "2e200dcf binary t1pi_bin_ab_s2b missing"; exit 1; }
st FREQ_RUNNING "candidate=$CAND vs 2e200dcf, S1 + S2 1 MiB, 4 rounds each"
cd $T
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
for w in S1 S2; do for r in 1 2 3 4; do for b in start b2e20; do
  [ $b = start ] && pb=t1pi_bin_start2 || pb=t1pi_bin_ab_s2b
  WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=$w OUT=$FC/$b/$w/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1
  echo "ROUND_DONE $w $r $b $(date +%H:%M)" >> $L/launch.log
done; done; done
n=$(find $FC -name "*.done" | wc -l); [ "$n" -ge 32 ] || { st FREQ_FAIL "only $n of 32 runs"; exit 1; }
{ for w in S1 S2; do echo "== $w"; python3 wtc_collapse.py --cell=$w start=$FC/start b2e20=$FC/b2e20; done
  echo "== undelivered, candidate"; python3 wtc_undelivered.py $FC/start S1:rl1m S2:rl1m
  echo "== undelivered, 2e200dcf"; python3 wtc_undelivered.py $FC/b2e20 S1:rl1m S2:rl1m; } > $L/freq.txt 2>&1
REF2E="$RR/wtc_train12_20261203/smoke,$RR/wtc_ab_s2_20261202/s2b,$RR/wtc_regate_2e20_20261203/runs"; REFBD="$D10,$RR/wtc_train9_20261201/smoke,$RR/wtc_s2settle_20261203/bdec"
python3 wtc_tails.py cand=$FC/start --ref 2e200dcf=$FC/b2e20,$REF2E --ref bdec801c=$REFBD --cells S1:rl1m,S2:rl1m > $L/freq_tails.md 2>&1  # report only
c=$(grep "^TOTAL start:" $L/freq.txt | awk '{s+=$3} END {print s+0}')
u=$(sed -n '/== undelivered, candidate/,/== undelivered, 2e200dcf/p' $L/freq.txt | grep "^TOTAL undelivered" | awk '{print $3}')
[ "$c" = 0 ] && [ "$u" = 0 ] || { st FREQ_FAIL "candidate: $c collapse(s), $u undelivered; see freq.txt"; exit 1; }
st FREQ_PASS "0 collapses, 0 undelivered on $CAND (S1 + S2)"
# --- 2. smoke
cd $W && git merge -q --no-edit -m "Merge branch 'ab/algo-2.3-start2' ($CAND, START fix) into ab/wifi-adaptive-s1 for the 2.3.0 smoke

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>" origin/ab/algo-2.3-start2 >>$L/launch.log 2>&1 || { git merge --abort 2>/dev/null; st MERGE_FAIL; exit 1; }
git push -q origin ab/wifi-adaptive-s1 >>$L/launch.log 2>&1 || { st PUSH_FAIL; exit 1; }
TREE=$(git rev-parse --short HEAD)
st BUILDING "candidate=$CAND tree=$TREE"
flock -w 600 /tmp/rig.lock bash -c "$X/t1pi/t1pi_build.sh && $T/wtc_build_trace.sh" >> $L/build.log 2>&1 || { st BUILD_FAIL "see build.log"; exit 1; }
grep -q LARGE_TRACE_OK $L/build.log || { st BUILD_FAIL "no LARGE_TRACE_OK"; exit 1; }
st SMOKE_RUNNING "candidate=$CAND tree=$TREE"
cd $T
cell() { local w=$1 n=$2 z; [ $n = rl1m ] && z=1048576 || z=131072
    case $w in
    S1 | S2 | M1 | M2) ROUNDS=$3 FIRST_ROUND=1 DUR_LARGE=60 ARMS=$w OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    RS) ROUNDS=$3 FIRST_ROUND=1 RATE_STEP="45:4 90:30" DUR_LARGE=135 ARMS=M1 OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    N*) ROUNDS=$3 FIRST_ROUND=1 NETEM_SCHEDULE=$w DUR_LARGE=180 ARMS=$w OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    P*) read -r dur steps < <(python3 wtc_schedules.py "$w"); ROUNDS=$3 FIRST_ROUND=1 RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    esac >> $L/run.log 2>&1
    echo "CELL_DONE $w $n $(date +%H:%M)" >> $L/launch.log; }
cell P3 rl1m 3; cell P4 rl128k 3; cell S2 rl1m 3; cell M2 rl1m 3
for w in S1 P5a P5b N4 RS P6; do cell $w rl1m 1; done
for w in P5a P6 N2 M1; do cell $w rl128k 1; done
n=$(find $SM -name "*.done" | wc -l); [ "$n" -ge 44 ] || { st SMOKE_FAIL "only $n of 44 runs"; exit 1; }
copy_dds() { local d=$1 c; for c in $(cd $d && find . -mindepth 4 -maxdepth 4 -type d -path "*/rel_large/*"); do [ -d $D10/$c ] || continue
  for f in $(cd $D10/$c && ls | grep -E "^r[0-9]+_(cyclonedds|fastdds)_A\."); do cp -p $D10/$c/$f $d/$c/$f; done; done; }
copy_dds $SM
FRESH_DDS=1 python3 wtc_train_score.py $SM $RR 519fd93f=$P519 bdec801c=$D10 86e92d39=$P86 > $L/smoke_score.md 2>$L/smoke_score.err || { st SCORE_FAIL "smoke scorer"; exit 1; }
python3 wtc_tap_read.py $SM --json $L/smoke_tap.json > $L/smoke_tap.md 2>>$L/smoke_score.err || { st SCORE_FAIL "tap reader"; exit 1; }
python3 wtc_collapse.py smoke=$SM >> $L/freq.txt 2>&1
TAILCELLS=P3:rl1m,P4:rl128k,S2:rl1m,M2:rl1m,S1:rl1m,P5a:rl1m,P5b:rl1m,N4:rl1m,RS:rl1m,P6:rl1m,P5a:rl128k,P6:rl128k,N2:rl128k,M1:rl128k
python3 wtc_tails.py cand=$SM --ref 2e200dcf=$REF2E --ref bdec801c=$REFBD --cells $TAILCELLS > $L/smoke_tails.md 2>&1  # report only
python3 wtc_train23_gate.py $L/smoke_score.md $L/smoke_tap.json --refs 519fd93f,bdec801c --retx P3:rl1m:AUTO:600 --except P5a:rl128k:fmtu > $L/gate.txt 2>&1; rc=$?
if [ $rc != 0 ]; then
  # re-gate single-run AUTO misses on N4 1 MiB / P5b 1 MiB / N2 128 KiB with 3 runs (coordinator 2026-12-03); anything else fails now
  others=$(grep "^FAIL" $L/gate.txt | grep -vE "^FAIL (N4/rl1m/AUTO|P5b/rl1m/AUTO|N2/rl128k/AUTO): p50 " | wc -l)
  [ "$others" = 0 ] || { st GATE_FAIL "candidate=$CAND (not only re-gatable misses)"; exit 1; }
  st REGATE_RUNNING "$(grep '^FAIL' $L/gate.txt | cut -d: -f1 | sed 's/FAIL //' | tr '\n' ' ')"
  for c in $(grep "^FAIL" $L/gate.txt | cut -d: -f1 | sed 's/FAIL //' | cut -d/ -f1,2 | sort -u); do
    w=${c%/*}; n=${c#*/}; z=$([ $n = rl1m ] && echo 1048576 || echo 131072)
    case $w in
    N*) FIRST_ROUND=2 ROUNDS=3 NETEM_SCHEDULE=$w DUR_LARGE=180 ARMS=$w OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    P*) read -r dur steps < <(python3 wtc_schedules.py "$w"); FIRST_ROUND=2 ROUNDS=3 RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    esac >> $L/run.log 2>&1
  done
  FRESH_DDS=1 python3 wtc_train_score.py $SM $RR 519fd93f=$P519 bdec801c=$D10 86e92d39=$P86 > $L/smoke_score.md 2>>$L/smoke_score.err || { st SCORE_FAIL "re-gate scorer"; exit 1; }
  python3 wtc_tap_read.py $SM --json $L/smoke_tap.json > $L/smoke_tap.md 2>>$L/smoke_score.err
  python3 wtc_tails.py cand=$SM --ref 2e200dcf=$REF2E --ref bdec801c=$REFBD --cells $TAILCELLS > $L/smoke_tails.md 2>&1
  python3 wtc_train23_gate.py $L/smoke_score.md $L/smoke_tap.json --refs 519fd93f,bdec801c --retx P3:rl1m:AUTO:600 --except P5a:rl128k:fmtu > $L/gate_regate.txt 2>&1 || { st GATE_FAIL "candidate=$CAND after the 3-run re-gate"; exit 1; }
fi
st GATE_PASS "candidate=$CAND tree=$TREE"; sleep 2
unset PCAP FWS ROUNDS FIRST_ROUND
st TR_RUNNING "candidate=$CAND tree=$TREE started $(date +%m-%dT%H:%M)"
NO_FIXED=1 TAPSTATS=1 DDS_TRACE=1 OUT_BASE=$F ./wtc_chainTR.sh > $F/chainTR.out 2>&1
grep -q TR_DONE $F/chainTR.out || { st TR_FAIL "see full/chainTR.out"; exit 1; }
copy_dds $F
FRESH_DDS=1 python3 wtc_train_score.py $F $RR 519fd93f=$P519 bdec801c=$D10 86e92d39=$P86 > $L/score.md 2>$L/score.err && python3 wtc_train_compact.py $L/score.md > $L/score_compact.md && python3 wtc_tap_read.py $F --json $L/tap.json > $L/tap_runs.md || { st SCORE_FAIL "full scorer"; exit 1; }
st TR_DONE "runs $(find $F -name '*.done' | wc -l) (incl. the reused DDS)"
