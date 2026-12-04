#!/usr/bin/env bash
# Karn start-up fix A/B (coordinator 2026-12-05), report only: ff0e0c53 (ab/algo-2.3-karn2: Karn only after the guard has 3 samples, built here
# into t1pi_bin_karn2) vs 9b8e807e (Karn, t1pi_bin_karn) vs 7fb539cc (ab/algo-2.3, t1pi_bin_tail_a), builds interleaved per round, pcaps on.
# Cells (all 1 MiB): S2 AUTO x12, S1 AUTO x6, S2 fmtu x3, P6 AUTO+fmtu x3, P7 fmtu x3 rounds. Report: per run first-sample latency, time of the
# first queue-guard trip, queue trips; collapses, undelivered; pooled p50/p99/max vs CycloneDDS / Fast DDS. Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_ab_karn2_20261205; mkdir -p $L; RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"; CLI=ci@10.1.1.214; SRV=ci@10.1.1.213
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st ABK2_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; T=$W/examples/perf_hil/experiments/wifitc
cd $W && git fetch -q origin ab/algo-2.3-karn2 ab/algo-2.3-karn || { st ABK2_FAIL "fetch"; exit 1; }
git cat-file -e ff0e0c53^{commit} && git merge-base --is-ancestor ff0e0c53 origin/ab/algo-2.3-karn2 && git merge-base --is-ancestor 7fb539cc ff0e0c53 || { st ABK2_FAIL "ff0e0c53 not on ab/algo-2.3-karn2 or not on 7fb539cc"; exit 1; }
for h in $CLI $SRV; do ssh -n $O $h '[ -x ~/t1pi_bin_karn/large_trace ] && [ -x ~/t1pi_bin_tail_a/large_trace ]' || { st ABK2_FAIL "9b8e807e / 7fb539cc binaries missing on $h"; exit 1; }; done
st ABK2_BUILD "ff0e0c53"
WT=$HOME/tmp_build/karn2_wt; git worktree remove --force $WT 2>/dev/null; rm -rf $WT
git worktree add -q --detach $WT HEAD >>$L/launch.log 2>&1 && git -C $WT -c user.name=rig -c user.email=rig@localhost merge -q --no-edit ff0e0c53 >>$L/launch.log 2>&1 || { st ABK2_FAIL "merge"; exit 1; }
exec 9>/tmp/rig.lock; flock -w 600 9 || { st ABK2_FAIL "rig lock"; exit 1; }
for h in $CLI $SRV; do ssh -n $O $h 'rm -rf ~/t1pi_bin_karn2 && cp -a ~/t1pi_bin_tail_a ~/t1pi_bin_karn2'; done
ssh -n $O $CLI 'rm -rf ~/t1pi_src_karn2 && mkdir -p ~/t1pi_src_karn2'; git -C $WT archive HEAD | ssh $O $CLI 'tar -x -C ~/t1pi_src_karn2'
ssh -n $O $CLI 'cd ~/t1pi_src_karn2 && cc -O2 -DNDEBUG -Wall -Dtt_RATE_TRACE -DR4_TRACE -Dtt_MAX_BUFFER_LENGTH=65507 -Dtt_LARGE_SAMPLES=1 -Dtt_SEGMENT_ENABLED=0 -Dtt_RELIABLE_STATS -Iinclude -Isrc -o ~/t1pi_bin_karn2/large_trace examples/perf_hil/experiments/large_sample_bench.c src/tickle.c src/encoding.c src/log.c src/hal_linux.c -lpthread -lm' >>$L/build.log 2>&1 || { st ABK2_FAIL "build"; exit 1; }
ssh -n $O $CLI 'cat ~/t1pi_bin_karn2/large_trace' | ssh $O $SRV 'cat > ~/t1pi_bin_karn2/large_trace && chmod +x ~/t1pi_bin_karn2/large_trace'
flock -u 9; git worktree remove --force $WT
st ABK2_RUNNING "ff0e0c53 vs 9b8e807e vs 7fb539cc"
cd $T
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1
for c in S2:tickle-ad:12 S1:tickle-ad:6 S2:tickle-ad-fmtu:3 P6:tickle-ad:3 P6:tickle-ad-fmtu:3 P7:tickle-ad-fmtu:3; do
  w=${c%%:*}; fw=$(echo $c | cut -d: -f2); nr=${c##*:}
  for r in $(seq 1 $nr); do for b in karn2 karn a7; do
    case $b in karn2) pb=t1pi_bin_karn2 ;; karn) pb=t1pi_bin_karn ;; a7) pb=t1pi_bin_tail_a ;; esac
    case $w in
    S1 | S2) FWS=$fw WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=$w OUT=$L/$b/$w/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
    P*) read -r dur steps < <(python3 wtc_schedules.py $w); FWS=$fw WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$L/$b/$w/rl1m LARGE_SZ=1048576 ./wtc_run.sh ;;
    esac >> $L/run.log 2>&1
    echo "ROUND_DONE $c $r $b $(date +%H:%M)" >> $L/launch.log
  done; done; done
n=$(find $L/karn2 $L/karn $L/a7 -name "*.done" | wc -l); [ "$n" -ge 90 ] || { st ABK2_FAIL "only $n of 90 runs"; exit 1; }
CC=S2:rl1m,S1:rl1m,P6:rl1m,P7:rl1m
python3 wtc_tails.py cand=$L/karn2 --ref 9b8e807e=$L/karn --ref 7fb539cc=$L/a7 --cells $CC --dds $D10 > $L/tails_karn2.md 2>&1
python3 wtc_tails.py cand=$L/karn --ref 7fb539cc=$L/a7 --cells $CC > $L/tails_karn.md 2>&1
python3 - $L > $L/per_run.md 2>&1 <<'PYR'
import os, sys, statistics as st
sys.path.insert(0, os.path.expanduser("~/tmp_build/wad/examples/perf_hil/experiments/wifitc")); import wtc_ab_summary as S
L = sys.argv[1]
print("| cell | arm | build | run | p50 ms | first sample ms | first queue-guard trip (s from first round) | queue trips | max ms |"); print("|---|---|---|---|---|---|---|---|---|")
for w in ("S2", "S1", "P6", "P7"):
    for an, arm in S.ARMS:
        for lab, b in (("ff0e0c53", "karn2"), ("9b8e807e", "karn"), ("7fb539cc", "a7")):
            for run in S.cellruns(L + "/" + b, w, "rl1m", S.prof(w), arm):
                r = S.run(run); k = {}
                for d in S.kvs(run + ".near"): k.update(d)
                t0 = float(r["tr"][0]["t_ms"]) if r["tr"] else 0; tq = next(((float(x["t_ms"]) - t0) / 1000 for x in r["tr"] if x.get("qover", "0") != "0"), None)
                print(f"| {w} 1 MiB | {an} | {lab} | {run.split('/')[-1][:3].rstrip('_')} | {S.f(r['p50'])} | {S.f(r['first'])} | {'-' if tq is None else f'{tq:.2f}'} | {k.get('rate_queue_trips')} | {S.f(max(r['lats']) if r['lats'] else None)} |")
PYR
{ for w in S1 S2; do python3 wtc_collapse.py --cell=$w karn2=$L/karn2 karn=$L/karn 7fb539cc=$L/a7 | grep -E "TOTAL|COLLAPSE"; done
  for b in karn2 karn a7; do echo "undelivered $b:"; python3 wtc_undelivered.py $L/$b S2:rl1m S1:rl1m P6:rl1m P7:rl1m | tail -3; done; } > $L/collapse.txt 2>&1
st ABK2_DONE "ff0e0c53 vs 9b8e807e vs 7fb539cc"
