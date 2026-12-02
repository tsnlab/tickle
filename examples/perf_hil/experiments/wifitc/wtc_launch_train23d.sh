#!/usr/bin/env bash
# P4 128 KiB x3 per arm (AUTO, fmtu) on the bdec801c build already on the Pis (smoke 3, wtc_train9_20261201), re-gated on the 3-run median
# (max(2 %, 1 ms) vs 519fd93f, 0 undelivered with the pre-match rule); on P4_PASS the 360-run full benchmark (two new arms + DDS, tap counts).
# Every exit path writes a terminal marker to $L/launch.status.
L=$HOME/rig_results_safe/wtc_train10_20261202; P=$L/p4; F=$L/full; mkdir -p $P $F
RR=$HOME/rig_results_safe; P519=$RR/wtc_train5_20261130/full; P86=$RR/wtc_train4_20261130/full
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st LAUNCH_FAIL "launcher exited early"' EXIT
T=~/tmp_build/wad/examples/perf_hil/experiments/wifitc; cd $T
TREE=$(git -C ~/tmp_build/wad rev-parse --short HEAD); LIB=$(git -C ~/tmp_build/wad rev-parse --short origin/ab/algo-2.3)
st P4_RUNNING "lib=$LIB tree=$TREE (Pis built at smoke 3)"
read -r dur steps < <(python3 wtc_schedules.py P4)
CELLS=rel_large COPIES=A ROUNDS=3 FIRST_ROUND=1 LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu" \
  RATE_STEP="$steps" DUR_LARGE=$dur ARMS=M1 OUT=$P/P4/rl128k LARGE_SZ=131072 ./wtc_run.sh >> $L/p4_run.log 2>&1
n=$(find $P -name "*.done" | wc -l); [ "$n" -ge 6 ] || { st P4_FAIL "only $n of 6 runs done"; exit 1; }
python3 wtc_train_score.py $P $RR 519fd93f=$P519 86e92d39=$P86 > $L/p4_score.md 2>$L/p4_score.err || { st SCORE_FAIL "scorer"; exit 1; }
python3 - $L/p4_score.md > $L/p4_gate.txt 2>&1 <<'PY'
import re, statistics as st, sys
md = open(sys.argv[1]).read(); blk = md.split("### P4, 128 KiB")[1].split("\n### ")[0]
rows = {c[0]: c for c in ([x.strip() for x in l.strip("|").split("|")] for l in blk.splitlines() if l.startswith("| ") and not l.startswith("| arm")) if len(c) > 4 and c[1] != "0"}
num = lambda x: float(x.replace(",", ""))
fails = []
for a in ("AUTO", "fmtu"):
    r = rows[a]; runs = [num(x) for x in r[4].split(", ")]; med = st.median(runs)
    ref = st.median(num(x) for x in rows[a + "@519fd93f"][4].split(", ")); lim = max(ref * 1.02, ref + 1.0)
    und = int(r[2].split("/")[0]); pm = r[-1]
    ok = med <= lim and und == 0
    print(f"P4 128 KiB {a}: per-run p50 {', '.join('%.0f' % x for x in runs)} -> median {med:.0f} ms; 519fd93f median {ref:.0f} (limit {lim:.1f}); undelivered {r[2]}, pre-match excluded {pm} -> {'ok' if ok else 'FAIL'}")
    if not ok: fails.append(a)
print("P4 GATE", "PASS" if not fails else "FAIL"); sys.exit(1 if fails else 0)
PY
rc=$?
if [ $rc != 0 ]; then st P4_GATE_FAIL "lib=$LIB"; exit 1; fi
st P4_GATE_PASS "lib=$LIB tree=$TREE"; sleep 2
st TR_RUNNING "lib=$LIB tree=$TREE started $(date +%m-%dT%H:%M)"
NO_FIXED=1 EXTRA_FW="cyclonedds fastdds" TAPSTATS=1 DDS_TRACE=1 OUT_BASE=$F ./wtc_chainTR.sh > $F/chainTR.out 2>&1
if grep -q TR_DONE $F/chainTR.out; then st TR_DONE "runs $(find $F -name '*.done' | wc -l)"; else st TR_FAIL "see full/chainTR.out"; fi
