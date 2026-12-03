#!/usr/bin/env bash
# Full benchmark on aa394c1e (coordinator 2026-12-03, after the P5 settle check): the 180-run TickLE run on the build on the Pis (t1pi_bin =
# aa394c1e, built at the smoke), DDS reused from wtc_train10; scorer, tap counts, tails (p50/p99/max vs 2e200dcf, bdec801c and both DDS
# stacks). Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_start2_20261203; F=$L/full; mkdir -p $F
RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full; P519=$RR/wtc_train5_20261130/full; P86=$RR/wtc_train4_20261130/full
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st TR_FAIL "full launcher exited early"' EXIT
T=~/tmp_build/wad/examples/perf_hil/experiments/wifitc; cd $T
CAND=$(git -C ~/tmp_build/wad rev-parse --short origin/ab/algo-2.3-start2)
st TR_RUNNING "candidate=$CAND started $(date +%m-%dT%H:%M)"
NO_FIXED=1 TAPSTATS=1 DDS_TRACE=1 OUT_BASE=$F ./wtc_chainTR.sh > $F/chainTR.out 2>&1
grep -q TR_DONE $F/chainTR.out || { st TR_FAIL "see full/chainTR.out"; exit 1; }
for c in $(cd $F && find . -mindepth 4 -maxdepth 4 -type d -path "*/rel_large/*"); do [ -d $D10/$c ] || continue
  for f in $(cd $D10/$c && ls | grep -E "^r[0-9]+_(cyclonedds|fastdds)_A\."); do cp -p $D10/$c/$f $F/$c/$f; done; done
FRESH_DDS=1 python3 wtc_train_score.py $F $RR 519fd93f=$P519 bdec801c=$D10 86e92d39=$P86 > $L/score.md 2>$L/score.err && python3 wtc_train_compact.py $L/score.md > $L/score_compact.md && python3 wtc_tap_read.py $F --json $L/tap.json > $L/tap_runs.md || { st SCORE_FAIL "full scorer"; exit 1; }
CELLS=$(for w in RS N1 N2 N3 N4 P7 S1 M2 P3 P4 P5a P5b P6 M1 S2; do printf "%s:rl1m,%s:rl128k," $w $w; done | sed 's/,$//')
python3 wtc_tails.py cand=$F --ref bdec801c=$D10 --cells $CELLS --dds $D10 > $L/full_tails.md 2>&1
st TR_DONE "runs $(find $F -name '*.done' | wc -l) (incl. the reused DDS)"
