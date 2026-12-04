#!/usr/bin/env bash
# Karn A/B (coordinator via the implementer, 2026-12-04), report only: ab/algo-2.3-karn 9b8e807e (the queue guard takes no rtt sample from a unit
# sent before the writer's last repair while the link delivers what is sent; falls back after 32 rtts) vs 7fb539cc (t1pi_bin_tail_a), both TickLE arms, interleaved per round, pcaps on. cells: S2 1 MiB x6
# rounds; S1, P6, P4, P7, P5a, P5b 1 MiB and M1 128 KiB x3 rounds. Also: rate_queue_trips per run. Score: collapses, undelivered, p50 / p99 / max vs the DDS stacks; P5a / P4 / P7 p50 vs
# 7fb539cc and CycloneDDS stated explicitly. Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_ab_karn_20261204; mkdir -p $L; RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"; CLI=ci@10.1.1.214; SRV=ci@10.1.1.213
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st ABK_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; T=$W/examples/perf_hil/experiments/wifitc
cd $W && git fetch -q origin ab/algo-2.3-karn || { st ABK_FAIL "no ab/algo-2.3-karn"; exit 1; }
git cat-file -e 9b8e807e^{commit} && git merge-base --is-ancestor 9b8e807e origin/ab/algo-2.3-karn && git merge-base --is-ancestor 7fb539cc 9b8e807e || { st ABK_FAIL "9b8e807e not on the branch or not on 7fb539cc"; exit 1; }
st ABK_BUILD "9b8e807e"
WT=$HOME/tmp_build/karn_wt; git worktree remove --force $WT 2>/dev/null; rm -rf $WT
git worktree add -q --detach $WT HEAD >>$L/launch.log 2>&1 && git -C $WT -c user.name=rig -c user.email=rig@localhost merge -q --no-edit 9b8e807e >>$L/launch.log 2>&1 || { st ABK_FAIL "merge"; exit 1; }
exec 9>/tmp/rig.lock; flock -w 600 9 || { st ABK_FAIL "rig lock"; exit 1; }
for h in $CLI $SRV; do ssh -n $O $h '[ -x ~/t1pi_bin_tail_a/large_trace ] && rm -rf ~/t1pi_bin_karn && cp -a ~/t1pi_bin_tail_a ~/t1pi_bin_karn' || { st ABK_FAIL "base binary on $h"; exit 1; }; done
ssh -n $O $CLI 'rm -rf ~/t1pi_src_karn && mkdir -p ~/t1pi_src_karn'; git -C $WT archive HEAD | ssh $O $CLI 'tar -x -C ~/t1pi_src_karn'
ssh -n $O $CLI 'cd ~/t1pi_src_karn && cc -O2 -DNDEBUG -Wall -Dtt_RATE_TRACE -DR4_TRACE -Dtt_MAX_BUFFER_LENGTH=65507 -Dtt_LARGE_SAMPLES=1 -Dtt_SEGMENT_ENABLED=0 -Dtt_RELIABLE_STATS -Iinclude -Isrc -o ~/t1pi_bin_karn/large_trace examples/perf_hil/experiments/large_sample_bench.c src/tickle.c src/encoding.c src/log.c src/hal_linux.c -lpthread -lm' >>$L/build.log 2>&1 || { st ABK_FAIL "build"; exit 1; }
ssh -n $O $CLI 'cat ~/t1pi_bin_karn/large_trace' | ssh $O $SRV 'cat > ~/t1pi_bin_karn/large_trace && chmod +x ~/t1pi_bin_karn/large_trace'
flock -u 9; git worktree remove --force $WT
st ABK_RUNNING "9b8e807e vs 7fb539cc"
cd $T
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
for c in S2:rl1m:6 S1:rl1m:3 P6:rl1m:3 P4:rl1m:3 P7:rl1m:3 P5a:rl1m:3 P5b:rl1m:3 M1:rl128k:3; do w=${c%%:*}; n=$(echo $c | cut -d: -f2); nr=${c##*:}; z=$([ $n = rl1m ] && echo 1048576 || echo 131072)
  for r in $(seq 1 $nr); do for b in karn a7; do
    [ $b = karn ] && pb=t1pi_bin_karn || pb=t1pi_bin_tail_a
    case $w in
    S1 | S2 | M1) WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=$w OUT=$L/$b/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    P*) read -r dur steps < <(python3 wtc_schedules.py $w); WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$L/$b/$w/$n LARGE_SZ=$z ./wtc_run.sh ;;
    esac >> $L/run.log 2>&1
    echo "ROUND_DONE $w $r $b $(date +%H:%M)" >> $L/launch.log
  done; done; done
n=$(find $L/karn $L/a7 -name "*.done" | wc -l); [ "$n" -ge 108 ] || { st ABK_FAIL "only $n of 108 runs"; exit 1; }
CC=S2:rl1m,S1:rl1m,P6:rl1m,P4:rl1m,P7:rl1m,P5a:rl1m,P5b:rl1m,M1:rl128k
python3 wtc_tails.py cand=$L/karn --ref 7fb539cc=$L/a7 --cells $CC --dds $D10 > $L/tails.md 2>&1
python3 - $L > $L/queue_trips.md 2>&1 <<'PYQ'
import os, sys, statistics as st
sys.path.insert(0, os.path.expanduser("~/tmp_build/wad/examples/perf_hil/experiments/wifitc")); import wtc_ab_summary as S
L = sys.argv[1]
print("| cell | arm | 9b8e807e rate_queue_trips per run (median) | 7fb539cc per run (median) |"); print("|---|---|---|---|")
for w, size in (("S2","rl1m"),("S1","rl1m"),("P6","rl1m"),("P4","rl1m"),("P7","rl1m"),("P5a","rl1m"),("P5b","rl1m"),("M1","rl128k")):
    for an, arm in S.ARMS:
        cols = []
        for b in ("karn", "a7"):
            v = []
            for run in S.cellruns(L + "/" + b, w, size, S.prof(w), arm):
                k = {}
                for d in S.kvs(run + ".near"): k.update(d)
                v.append(int(float(k.get("rate_queue_trips", 0) or 0)))
            cols.append(", ".join(map(str, v)) + (f" ({st.median(v):g})" if v else ""))
        print(f"| {w} {size} | {an} | {cols[0]} | {cols[1]} |")
PYQ
{ for w in S1 S2; do python3 wtc_collapse.py --cell=$w karn=$L/karn 7fb539cc=$L/a7 | grep -E "TOTAL|COLLAPSE"; done
  for b in karn a7; do echo "undelivered $b:"; python3 wtc_undelivered.py $L/$b S2:rl1m S1:rl1m P6:rl1m P4:rl1m P7:rl1m P5a:rl1m P5b:rl1m M1:rl128k | tail -3; done; } > $L/collapse.txt 2>&1
st ABK_DONE "9b8e807e vs 7fb539cc"
