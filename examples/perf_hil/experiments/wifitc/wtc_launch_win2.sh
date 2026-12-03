#!/usr/bin/env bash
# Winner smoke + full run + oc research A/B (coordinator 2026-12-03). WIN_BRANCH = ab/algo-2.3-start2 (aa394c1e) or ab/algo-2.3-start3 (c64ae3be).
#  1. merge WIN_BRANCH into ab/wifi-adaptive-s1, rebuild the Pis, 48-run smoke (3 runs per arm on P3, S2, M2, P5b 1 MiB and P4 128 KiB, 1 elsewhere);
#  2. gate: refs 519fd93f + bdec801c, P3 AUTO retransmissions <= 600, P5a 128 KiB both arms = accepted exceptions; a 1-run cell that misses
#     gets runs 2-3 and is re-gated; P5b 1 MiB AUTO tail condition (relaxed, coordinator 2026-12-03): pooled candidate p99 / max not worse than
#     bdec801c's 7 runs by the tail rule (p99 > 1.2x and +50 ms, or max > 1.25x and +100 ms), recorded in p5b_tail.txt;
#  3. on GATE_PASS: the 180-run TickLE full benchmark (DDS reused from wtc_train10), tails vs bdec801c and both DDS stacks;
#  4. after TR_DONE: research A/B of ab/algo-2.3-oc pinned at dcfdff98 (the spread variant; RESEARCH ONLY, not a candidate) vs the winner on P5a, P5b, S2, N4, P6 1 MiB, 3 runs per arm, report only.
# Terminal marker on every path.
: "${WIN_BRANCH:?WIN_BRANCH}"   # the branch to fetch; WIN_REF (optional): a commit on it to merge instead of its head (e.g. 7fb539cc on ab/algo-2.3-tail)
L=$HOME/rig_results_safe/wtc_win2_20261204; SM=$L/smoke; F=$L/full; AB=$L/ab_oc; mkdir -p $SM $F $AB
RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full; P519=$RR/wtc_train5_20261130/full; P86=$RR/wtc_train4_20261130/full
REFBD="$D10,$RR/wtc_train9_20261201/smoke,$RR/wtc_settle_p5_20261203/bdec,$RR/wtc_s2settle_20261203/bdec"
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"; CLI=ci@10.1.1.214; SRV=ci@10.1.1.213
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st LAUNCH_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; X=$W/examples/perf_hil/experiments; T=$X/wifitc
GATE="--refs 519fd93f,bdec801c --retx P3:rl1m:AUTO:600 --except P5a:rl128k:fmtu,P5a:rl128k:AUTO"
st MERGING "$WIN_BRANCH"
cd $W && git fetch -q origin $WIN_BRANCH || { st MERGE_FAIL "no $WIN_BRANCH"; exit 1; }
REF=${WIN_REF:-origin/$WIN_BRANCH}
git merge-base --is-ancestor $REF origin/$WIN_BRANCH || { st MERGE_FAIL "$REF is not on $WIN_BRANCH"; exit 1; }
CAND=$(git rev-parse --short $REF)
git merge -q --no-edit -m "Merge $WIN_BRANCH at $CAND into ab/wifi-adaptive-s1 for the 2.3.0 winner smoke

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>" $REF >>$L/launch.log 2>&1 || { git merge --abort 2>/dev/null; st MERGE_FAIL; exit 1; }
git push -q origin ab/wifi-adaptive-s1 >>$L/launch.log 2>&1 || { st PUSH_FAIL; exit 1; }
TREE=$(git rev-parse --short HEAD); echo "candidate=$CAND tree=$TREE" >> $L/launch.log
st BUILDING "candidate=$CAND tree=$TREE"
flock -w 600 /tmp/rig.lock bash -c "$X/t1pi/t1pi_build.sh && $T/wtc_build_trace.sh" >> $L/build.log 2>&1 || { st BUILD_FAIL "see build.log"; exit 1; }
grep -q LARGE_TRACE_OK $L/build.log || { st BUILD_FAIL "no LARGE_TRACE_OK"; exit 1; }
st SMOKE_RUNNING "candidate=$CAND tree=$TREE"
cd $T
cell() { local w=$1 n=$2 z; [ $n = rl1m ] && z=1048576 || z=131072
    case $w in
    S1 | S2 | M1 | M2) FIRST_ROUND=$3 ROUNDS=$4 DUR_LARGE=60 ARMS=$w OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    RS) FIRST_ROUND=$3 ROUNDS=$4 RATE_STEP="45:4 90:30" DUR_LARGE=135 ARMS=M1 OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    N*) FIRST_ROUND=$3 ROUNDS=$4 NETEM_SCHEDULE=$w DUR_LARGE=180 ARMS=$w OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    P*) read -r dur steps < <(python3 wtc_schedules.py "$w"); FIRST_ROUND=$3 ROUNDS=$4 RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$SM/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    esac >> $L/run.log 2>&1
    echo "CELL_DONE $w $n $3-$4 $(date +%H:%M)" >> $L/launch.log; }
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
cell P3 rl1m 1 3; cell P4 rl128k 1 3; cell S2 rl1m 1 3; cell M2 rl1m 1 3; cell P5b rl1m 1 3
for w in S1 P5a N4 RS P6; do cell $w rl1m 1 1; done
for w in P5a P6 N2 M1; do cell $w rl128k 1 1; done
n=$(find $SM -name "*.done" | wc -l); [ "$n" -ge 48 ] || { st SMOKE_FAIL "only $n of 48 runs"; exit 1; }
copy_dds() { local d=$1 c; for c in $(cd $d && find . -mindepth 4 -maxdepth 4 -type d -path "*/rel_large/*"); do [ -d $D10/$c ] || continue
  for f in $(cd $D10/$c && ls | grep -E "^r[0-9]+_(cyclonedds|fastdds)_A\."); do cp -p $D10/$c/$f $d/$c/$f; done; done; }
copy_dds $SM
score() { FRESH_DDS=1 python3 wtc_train_score.py $SM $RR 519fd93f=$P519 bdec801c=$D10 86e92d39=$P86 > $L/smoke_score.md 2>>$L/smoke_score.err && python3 wtc_tap_read.py $SM --json $L/smoke_tap.json > $L/smoke_tap.md 2>>$L/smoke_score.err; }
score || { st SCORE_FAIL "smoke scorer"; exit 1; }
python3 wtc_train23_gate.py $L/smoke_score.md $L/smoke_tap.json $GATE > $L/gate.txt 2>&1; rc=$?
if [ $rc != 0 ]; then
  bad=""; regate=""
  for c in $(grep "^FAIL" $L/gate.txt | grep -E ": p50 |: fwd bytes/byte " | cut -d: -f1 | sed 's/FAIL //' | cut -d/ -f1,2 | sort -u); do
    case $c in P3/rl1m | P4/rl128k | S2/rl1m | M2/rl1m | P5b/rl1m) bad="$bad $c" ;; *) regate="$regate $c" ;; esac; done
  other=$(grep "^FAIL" $L/gate.txt | grep -vcE ": p50 |: fwd bytes/byte ")
  [ -z "$bad" ] && [ "$other" = 0 ] || { st GATE_FAIL "candidate=$CAND (3-run cells:${bad:- none}; other fails: $other)"; exit 1; }
  st REGATE_RUNNING "$regate"
  for c in $regate; do cell ${c%/*} ${c#*/} 2 3; done
  score || { st SCORE_FAIL "re-gate scorer"; exit 1; }
  python3 wtc_train23_gate.py $L/smoke_score.md $L/smoke_tap.json $GATE > $L/gate_regate.txt 2>&1 || { st GATE_FAIL "candidate=$CAND after the 3-run re-gate"; exit 1; }
fi
python3 wtc_tails.py cand=$SM --ref bdec801c=$REFBD --cells P5b:rl1m > $L/p5b_tail.txt 2>&1
grep -q "P5b rl1m AUTO" <(grep "^TAIL FLAGS" $L/p5b_tail.txt) && { st GATE_FAIL "candidate=$CAND: P5b 1 MiB AUTO tail worse than bdec801c (p5b_tail.txt)"; exit 1; }
python3 wtc_tails.py cand=$SM --ref bdec801c=$REFBD --cells P3:rl1m,P4:rl128k,S2:rl1m,M2:rl1m,S1:rl1m,P5a:rl1m,P5b:rl1m,N4:rl1m,RS:rl1m,P6:rl1m,P5a:rl128k,P6:rl128k,N2:rl128k,M1:rl128k --dds $D10 > $L/smoke_tails.md 2>&1
st GATE_PASS "candidate=$CAND tree=$TREE"; sleep 2
unset PCAP FWS FIRST_ROUND ROUNDS
st TR_RUNNING "candidate=$CAND tree=$TREE started $(date +%m-%dT%H:%M)"
NO_FIXED=1 TAPSTATS=1 DDS_TRACE=1 OUT_BASE=$F ./wtc_chainTR.sh > $F/chainTR.out 2>&1
grep -q TR_DONE $F/chainTR.out || { st TR_FAIL "see full/chainTR.out"; exit 1; }
SMX=$SM; SM=$F; copy_dds $F; SM=$SMX
FRESH_DDS=1 python3 wtc_train_score.py $F $RR 519fd93f=$P519 bdec801c=$D10 86e92d39=$P86 > $L/score.md 2>$L/score.err && python3 wtc_train_compact.py $L/score.md > $L/score_compact.md && python3 wtc_tap_read.py $F --json $L/tap.json > $L/tap_runs.md || { st SCORE_FAIL "full scorer"; exit 1; }
CC=$(for w in RS N1 N2 N3 N4 P7 S1 M2 P3 P4 P5a P5b P6 M1 S2; do printf "%s:rl1m,%s:rl128k," $w $w; done | sed 's/,$//')
python3 wtc_tails.py cand=$F --ref bdec801c=$D10 --cells $CC --dds $D10 > $L/full_tails.md 2>&1
st TR_COMPLETE "runs $(find $F -name '*.done' | wc -l)"
# --- 4. oc research A/B (report only)
cd $W && git fetch -q origin ab/algo-2.3-oc || { st ABOC_FAIL "no ab/algo-2.3-oc"; exit 1; }
git cat-file -e dcfdff98^{commit} 2>/dev/null && git merge-base --is-ancestor dcfdff98 origin/ab/algo-2.3-oc || { st ABOC_FAIL "dcfdff98 not on origin/ab/algo-2.3-oc"; exit 1; }
OC=dcfdff98
WT=$HOME/tmp_build/oc_wt; git worktree remove --force $WT 2>/dev/null; rm -rf $WT
git worktree add -q --detach $WT HEAD >>$L/launch.log 2>&1 && git -C $WT -c user.name=rig -c user.email=rig@localhost merge -q --no-edit dcfdff98 >>$L/launch.log 2>&1 || { st ABOC_FAIL "oc merge"; exit 1; }
exec 9>/tmp/rig.lock; flock -w 600 9 || { st ABOC_FAIL "rig lock"; exit 1; }
for h in $CLI $SRV; do ssh -n $O $h 'rm -rf ~/t1pi_bin_oc && cp -a ~/t1pi_bin ~/t1pi_bin_oc'; done
ssh -n $O $CLI 'rm -rf ~/t1pi_src_oc && mkdir -p ~/t1pi_src_oc'; git -C $WT archive HEAD | ssh $O $CLI 'tar -x -C ~/t1pi_src_oc'
ssh -n $O $CLI 'cd ~/t1pi_src_oc && cc -O2 -DNDEBUG -Wall -Dtt_RATE_TRACE -DR4_TRACE -Dtt_MAX_BUFFER_LENGTH=65507 -Dtt_LARGE_SAMPLES=1 -Dtt_SEGMENT_ENABLED=0 -Dtt_RELIABLE_STATS -Iinclude -Isrc -o ~/t1pi_bin_oc/large_trace examples/perf_hil/experiments/large_sample_bench.c src/tickle.c src/encoding.c src/log.c src/hal_linux.c -lpthread -lm' >>$L/build.log 2>&1 || { st ABOC_FAIL "oc build"; exit 1; }
ssh -n $O $CLI 'cat ~/t1pi_bin_oc/large_trace' | ssh $O $SRV 'cat > ~/t1pi_bin_oc/large_trace && chmod +x ~/t1pi_bin_oc/large_trace'
flock -u 9; git worktree remove --force $WT
st ABOC_RUNNING "oc=$OC vs $CAND"
cd $T
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
for w in P5a P5b S2 N4 P6; do for r in 1 2 3; do for b in oc win; do
  [ $b = oc ] && pb=t1pi_bin_oc || pb=t1pi_bin
  case $w in
  S2) WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=S2 OUT=$AB/$b/S2/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
  N4) WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r NETEM_SCHEDULE=N4 DUR_LARGE=180 ARMS=N4 OUT=$AB/$b/N4/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
  P*) read -r dur steps < <(python3 wtc_schedules.py $w); WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$AB/$b/$w/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
  esac >> $L/run.log 2>&1
done; done; done
python3 wtc_tails.py cand=$AB/oc --ref winner=$AB/win --cells P5a:rl1m,P5b:rl1m,S2:rl1m,N4:rl1m,P6:rl1m --dds $D10 > $L/ab_oc_tails.md 2>&1
st TR_DONE "full run + oc research A/B done (oc=$OC)"
