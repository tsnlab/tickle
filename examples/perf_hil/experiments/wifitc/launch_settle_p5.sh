#!/usr/bin/env bash
# Settle P5b 1 MiB and P5a 128 KiB (2026-12-03): aa394c1e (t1pi_bin) vs bdec801c (t1pi_bin_bdec, same bench), both TickLE arms, 3 rounds
# interleaved; then pooled medians (aa394c1e smoke + these; bdec801c full + smoke + these) with max(2 %, 1 ms). Report only: the full
# benchmark is not started from here. Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_settle_p5_20261203; mkdir -p $L
RR=$HOME/rig_results_safe
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st P5SETTLE_FAIL "launcher exited early"' EXIT
for h in ci@10.1.1.214 ci@10.1.1.213; do ssh -n -i ~/.ssh/tickle_ci_ed25519 -o BatchMode=yes $h '[ -x ~/t1pi_bin_bdec/large_trace ]' || { st P5SETTLE_FAIL "bdec801c binary missing on $h"; exit 1; }; done
T=~/tmp_build/wad/examples/perf_hil/experiments/wifitc; cd $T
st P5SETTLE_RUNNING
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
read -r d5b s5b < <(python3 wtc_schedules.py P5b); read -r d5a s5a < <(python3 wtc_schedules.py P5a)
for r in 1 2 3; do for b in cand bdec; do
  [ $b = cand ] && pb=t1pi_bin || pb=t1pi_bin_bdec
  WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r RATE_STEP="$s5b" DUR_LARGE=$d5b ARMS=M1 OUT=$L/$b/P5b/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1
  WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r RATE_STEP="$s5a" DUR_LARGE=$d5a ARMS=M1 OUT=$L/$b/P5a/rl128k LARGE_SZ=131072 ./wtc_run.sh >> $L/run.log 2>&1
  echo "ROUND_DONE $r $b $(date +%H:%M)" >> $L/launch.log
done; done
n=$(find $L -name "*.done" | wc -l); [ "$n" -ge 24 ] || { st P5SETTLE_FAIL "only $n of 24 runs"; exit 1; }
python3 - $L > $L/settle.txt 2>&1 <<'PY'
import os, sys
sys.path.insert(0, os.path.expanduser("~/tmp_build/wad/examples/perf_hil/experiments/wifitc")); import wtc_ab_summary as S
L = sys.argv[1]; H = os.path.expanduser("~/rig_results_safe")
cand = [H + "/wtc_start2_20261203/smoke", L + "/cand"]; ref = [H + "/wtc_train10_20261202/full", H + "/wtc_train9_20261201/smoke", L + "/bdec"]
for w, size in (("P5b", "rl1m"), ("P5a", "rl128k")):
    for an, arm in S.ARMS:
        c = [S.run(b) for r in cand for b in S.cellruns(r, w, size, "M1", arm)]; f = [S.run(b) for r in ref for b in S.cellruns(r, w, size, "M1", arm)]
        cm = S.med(x["p50"] for x in c); rm = S.med(x["p50"] for x in f); lim = max(rm * 1.02, rm + 1)
        exc = (w, an) == ("P5a", "fmtu")
        print(f"{w} {size} {an}: aa394c1e {len(c)} runs median {cm:,.0f} ({', '.join('%.0f' % x['p50'] for x in c)}); bdec801c {len(f)} runs median {rm:,.0f} ({', '.join('%.0f' % x['p50'] for x in f)}); limit {lim:,.1f} -> {'ok' if cm <= lim else ('ACCEPTED EXCEPTION' if exc else 'WORSE')}")
PY
st P5SETTLE_DONE "$(grep -c WORSE $L/settle.txt) cell(s) worse"
