#!/usr/bin/env bash
# 391ecb74 add-on (coordinator 2026-12-03): the tail A/B winner (WIN_BIN on the Pis, WIN_LABEL) vs the winner + 391ecb74's change (CAND_REF,
# built here), M1 128 KiB, S1 1 MiB, S2 1 MiB, both TickLE arms, 3 rounds interleaved, pcaps on. Report p50 / p99 / max (+ both DDS stacks),
# collapses, undelivered. Report only. Terminal marker on every path.
: "${WIN_BIN:?WIN_BIN}" "${WIN_LABEL:?WIN_LABEL}" "${CAND_REF:?CAND_REF}"
L=$HOME/rig_results_safe/wtc_ab_391e_20261203; mkdir -p $L
RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"; CLI=ci@10.1.1.214; SRV=ci@10.1.1.213
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st AB391_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; T=$W/examples/perf_hil/experiments/wifitc
cd $W && git fetch -q origin 'refs/heads/ab/algo-2.3*:refs/remotes/origin/ab/algo-2.3*' 2>>$L/launch.log
git cat-file -e $CAND_REF^{commit} 2>/dev/null || { st AB391_FAIL "$CAND_REF not found"; exit 1; }
for h in $CLI $SRV; do ssh -n $O $h "[ -x ~/$WIN_BIN/large_trace ]" || { st AB391_FAIL "$WIN_BIN missing on $h"; exit 1; }; done
st AB391_BUILD "cand=$CAND_REF vs $WIN_LABEL"
WT=$HOME/tmp_build/c391_wt; git worktree remove --force $WT 2>/dev/null; rm -rf $WT
git worktree add -q --detach $WT HEAD >>$L/launch.log 2>&1 && git -C $WT -c user.name=rig -c user.email=rig@localhost merge -q --no-edit $CAND_REF >>$L/launch.log 2>&1 || { st AB391_FAIL "merge $CAND_REF"; exit 1; }
exec 9>/tmp/rig.lock; flock -w 600 9 || { st AB391_FAIL "rig lock"; exit 1; }
for h in $CLI $SRV; do ssh -n $O $h 'rm -rf ~/t1pi_bin_391 && cp -a ~/t1pi_bin ~/t1pi_bin_391'; done
ssh -n $O $CLI 'rm -rf ~/t1pi_src_391 && mkdir -p ~/t1pi_src_391'; git -C $WT archive HEAD | ssh $O $CLI 'tar -x -C ~/t1pi_src_391'
ssh -n $O $CLI 'cd ~/t1pi_src_391 && cc -O2 -DNDEBUG -Wall -Dtt_RATE_TRACE -DR4_TRACE -Dtt_MAX_BUFFER_LENGTH=65507 -Dtt_LARGE_SAMPLES=1 -Dtt_SEGMENT_ENABLED=0 -Dtt_RELIABLE_STATS -Iinclude -Isrc -o ~/t1pi_bin_391/large_trace examples/perf_hil/experiments/large_sample_bench.c src/tickle.c src/encoding.c src/log.c src/hal_linux.c -lpthread -lm' >>$L/build.log 2>&1 || { st AB391_FAIL "build"; exit 1; }
ssh -n $O $CLI 'cat ~/t1pi_bin_391/large_trace' | ssh $O $SRV 'cat > ~/t1pi_bin_391/large_trace && chmod +x ~/t1pi_bin_391/large_trace'
flock -u 9; git worktree remove --force $WT
st AB391_RUNNING "cand=$CAND_REF vs $WIN_LABEL"
cd $T
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
for c in M1:rl128k S1:rl1m S2:rl1m; do w=${c%:*}; n=${c#*:}; z=$([ $n = rl1m ] && echo 1048576 || echo 131072)
  for r in 1 2 3; do for b in c391 win; do
    [ $b = c391 ] && pb=t1pi_bin_391 || pb=$WIN_BIN
    WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=$w OUT=$L/$b/$w/$n LARGE_SZ=$z ./wtc_run.sh >> $L/run.log 2>&1
    echo "ROUND_DONE $c $r $b $(date +%H:%M)" >> $L/launch.log
  done; done; done
n=$(find $L/c391 $L/win -name "*.done" | wc -l); [ "$n" -ge 36 ] || { st AB391_FAIL "only $n of 36 runs"; exit 1; }
python3 wtc_tails.py cand=$L/c391 --ref $WIN_LABEL=$L/win --cells M1:rl128k,S1:rl1m,S2:rl1m --dds $D10 > $L/tails.md 2>&1
{ for w in S1 S2; do python3 wtc_collapse.py --cell=$w c391=$L/c391 $WIN_LABEL=$L/win | grep TOTAL; done
  for b in c391 win; do echo "$b:"; python3 wtc_undelivered.py $L/$b M1:rl128k S1:rl1m S2:rl1m | tail -2; done; } > $L/collapse.txt 2>&1
st AB391_DONE "cand=$CAND_REF vs $WIN_LABEL"
