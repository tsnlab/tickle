#!/usr/bin/env bash
# S2 settle + gate + full benchmark (coordinator 2026-12-03). After the re-gate (wtc_regate_2e20_20261203):
#  1. rebuild the Pis from ab/wifi-adaptive-s1 HEAD (2e200dcf + bench 47d1ed51: burst_budget / cur_burst on RESULT) and build bdec801c's
#     library with the same bench into t1pi_bin_bdec;
#  2. S2 1 MiB, both TickLE arms, 3 more runs per arm on each build, interleaved round by round on the same rig state;
#  3. gate (max(2 %, 1 ms) on pooled per-run p50 medians vs bdec801c): S2 1 MiB (2e200dcf: smoke + S2 A/B arm b + new; bdec801c: full +
#     smoke + new = 7) and the re-gate cells N4 1 MiB, P5b 1 MiB, P5a 128 KiB (smoke + re-gate vs bdec801c full + smoke). P5a 128 KiB forced
#     MTU is an accepted exception (coordinator 2026-12-03), reported, not gated;
#  4. on pass: the 180-run TickLE full benchmark (DDS reused from wtc_train10). Terminal marker on every path.
L=$HOME/rig_results_safe/wtc_s2settle_20261203; mkdir -p $L
RR=$HOME/rig_results_safe; D10=$RR/wtc_train10_20261202/full; P519=$RR/wtc_train5_20261130/full; P86=$RR/wtc_train4_20261130/full; F=$RR/wtc_train12_20261203/full
K=~/.ssh/tickle_ci_ed25519; O="-i $K -o StrictHostKeyChecking=no -o BatchMode=yes"; CLI=ci@10.1.1.214; SRV=ci@10.1.1.213
st() { echo "$1 $(date +%H:%M) ${2:-}" > $L/launch.status; echo "$(date +%T) $1 ${2:-}" >> $L/launch.log; }
trap 'grep -qE "_FAIL|_DONE" $L/launch.status 2>/dev/null || st S2SETTLE_FAIL "launcher exited early"' EXIT
W=~/tmp_build/wad; X=$W/examples/perf_hil/experiments; T=$X/wifitc
grep -q REGATE_DONE $RR/wtc_regate_2e20_20261203/launch.status || { st S2SETTLE_FAIL "re-gate not done"; exit 1; }
cd $W; LIB=$(git rev-parse --short origin/ab/algo-2.3); TREE=$(git rev-parse --short HEAD)
[ "$LIB" = 2e200dcf ] || { st S2SETTLE_FAIL "origin/ab/algo-2.3 is $LIB"; exit 1; }
git merge-base --is-ancestor 47d1ed51 HEAD || { st S2SETTLE_FAIL "tree lacks the bench commit 47d1ed51"; exit 1; }
st BUILDING "lib=$LIB tree=$TREE (+ bdec801c with the same bench)"
flock -w 600 /tmp/rig.lock bash -c "$X/t1pi/t1pi_build.sh && $T/wtc_build_trace.sh" >> $L/build.log 2>&1 || { st BUILD_FAIL "see build.log"; exit 1; }
grep -q LARGE_TRACE_OK $L/build.log || { st BUILD_FAIL "no LARGE_TRACE_OK"; exit 1; }
WT=$HOME/tmp_build/bdec_bench_wt; git worktree remove --force $WT 2>/dev/null; rm -rf $WT
git worktree add -q --detach $WT HEAD >>$L/launch.log 2>&1 && git -C $WT checkout -q bdec801c -- include src >>$L/launch.log 2>&1 || { st BUILD_FAIL "bdec801c worktree"; exit 1; }
exec 9>/tmp/rig.lock; flock -w 600 9 || { st BUILD_FAIL "rig lock"; exit 1; }
for h in $CLI $SRV; do ssh -n $O $h 'rm -rf ~/t1pi_bin_bdec && cp -a ~/t1pi_bin ~/t1pi_bin_bdec'; done
ssh -n $O $CLI 'rm -rf ~/t1pi_src_bdec && mkdir -p ~/t1pi_src_bdec'
tar -C $WT --exclude=.git -c include src examples/perf_hil/experiments/large_sample_bench.c | ssh $O $CLI 'tar -x -C ~/t1pi_src_bdec'
ssh -n $O $CLI 'cd ~/t1pi_src_bdec && cc -O2 -DNDEBUG -Wall -Dtt_RATE_TRACE -DR4_TRACE -Dtt_MAX_BUFFER_LENGTH=65507 -Dtt_LARGE_SAMPLES=1 -Dtt_SEGMENT_ENABLED=0 -Dtt_RELIABLE_STATS -Iinclude -Isrc -o ~/t1pi_bin_bdec/large_trace examples/perf_hil/experiments/large_sample_bench.c src/tickle.c src/encoding.c src/log.c src/hal_linux.c -lpthread -lm' >>$L/build.log 2>&1 || { st BUILD_FAIL "bdec801c build"; exit 1; }
ssh -n $O $CLI 'cat ~/t1pi_bin_bdec/large_trace' | ssh $O $SRV 'cat > ~/t1pi_bin_bdec/large_trace && chmod +x ~/t1pi_bin_bdec/large_trace'
for h in $CLI $SRV; do ssh -n $O $h 'md5sum ~/t1pi_bin/large_trace ~/t1pi_bin_bdec/large_trace'; done >> $L/build.log
flock -u 9; git worktree remove --force $WT
st S2_RUNNING "2e200dcf vs bdec801c, S2 1 MiB, 3 rounds interleaved"
cd $T
export CELLS=rel_large COPIES=A LARGE_BIN=large_trace TAPSTATS=1 PCAP=1 DDS_TRACE=1 FWS="tickle-ad tickle-ad-fmtu"
for r in 1 2 3; do
  for b in cur bdec; do
    [ $b = cur ] && pb=t1pi_bin || pb=t1pi_bin_bdec
    WTC_PI_BIN=$pb FIRST_ROUND=$r ROUNDS=$r DUR_LARGE=60 ARMS=S2 OUT=$L/$b/S2/rl1m LARGE_SZ=1048576 ./wtc_run.sh >> $L/run.log 2>&1
    echo "ROUND_DONE $r $b $(date +%H:%M)" >> $L/launch.log
  done
done
n=$(find $L/cur $L/bdec -name "*.done" | wc -l); [ "$n" -ge 12 ] || { st S2SETTLE_FAIL "only $n of 12 runs done"; exit 1; }
python3 - $L > $L/gate2.txt 2>&1 <<'PY'
import sys, os, statistics as st
sys.path.insert(0, os.path.expanduser("~/tmp_build/wad/examples/perf_hil/experiments/wifitc")); import wtc_ab_summary as S
L = sys.argv[1]; H = os.path.expanduser("~/rig_results_safe")
CAND = {"S2": [H+"/wtc_train12_20261203/smoke", H+"/wtc_ab_s2_20261202/s2b", L+"/cur"],
        "N4": [H+"/wtc_train12_20261203/smoke", H+"/wtc_regate_2e20_20261203/runs"], "P5b": [H+"/wtc_train12_20261203/smoke", H+"/wtc_regate_2e20_20261203/runs"],
        "P5a": [H+"/wtc_train12_20261203/smoke", H+"/wtc_regate_2e20_20261203/runs"]}
REF = {"S2": [H+"/wtc_train10_20261202/full", H+"/wtc_train9_20261201/smoke", L+"/bdec"],
       "N4": [H+"/wtc_train10_20261202/full", H+"/wtc_train9_20261201/smoke"], "P5b": [H+"/wtc_train10_20261202/full", H+"/wtc_train9_20261201/smoke"],
       "P5a": [H+"/wtc_train10_20261202/full", H+"/wtc_train9_20261201/smoke"]}
SIZE = {"S2": "rl1m", "N4": "rl1m", "P5b": "rl1m", "P5a": "rl128k"}
fails = []
sys.path.insert(0, os.path.expanduser("~/tmp_build/wad/examples/perf_hil/experiments/wifitc")); from wtc_prematch import prematch
def runs(roots, w, arm):
    out = []
    for root in roots:
        for b in S.cellruns(root, w, SIZE[w], S.prof(w), arm):
            x = S.run(b); pub = 0
            for d in S.kvs(b + ".near"): pub = int(float(d.get("published", pub) or pub))
            x["undelivered"] = max(0, pub - x["n"] - prematch(b, arm, pub)[0]); out.append(x)
    return out
for w in ("S2", "N4", "P5b", "P5a"):
    for an, arm in S.ARMS:
        c = runs(CAND[w], w, arm); r = runs(REF[w], w, arm)
        cm = S.med(x["p50"] for x in c); rm = S.med(x["p50"] for x in r); lim = max(rm * 1.02, rm + 1.0)
        und = sum(x["undelivered"] for x in c)
        if und: fails.append(f"{w}/{an}: {und} undelivered")
        exc = (w, an) == ("P5a", "fmtu")
        ok = cm <= lim
        v = "ok" if ok else ("ACCEPTED EXCEPTION (coordinator 2026-12-03)" if exc else "FAIL")
        print(f"{w} {SIZE[w]} {an}: 2e200dcf {len(c)} runs median {cm:,.0f} ({', '.join('%.0f' % x['p50'] for x in c)}); bdec801c {len(r)} runs median {rm:,.0f} ({', '.join('%.0f' % x['p50'] for x in r)}); limit {lim:,.1f} -> {v}; undelivered {und}")
        if not ok and not exc: fails.append(f"{w}/{an}")
print("\nS2 1 MiB burst budget at the end of each new run (RESULT burst_budget / cur_burst):")
for lab, root in (("2e200dcf", L+"/cur"), ("bdec801c", L+"/bdec")):
    for an, arm in S.ARMS:
        for b in S.cellruns(root, "S2", "rl1m", "S2", arm):
            k = {}
            for d in S.kvs(b + ".near"): k.update(d)
            print(f"  {lab} {an} {b.split('/')[-1][:2]}: burst_budget={k.get('burst_budget')} cur_burst={k.get('cur_burst')} retransmitted={k.get('retransmitted')}")
print("GATE2", "PASS" if not fails else "FAIL", " ".join(fails)); sys.exit(1 if fails else 0)
PY
rc=$?
[ $rc = 0 ] || { st GATE2_FAIL "see gate2.txt"; exit 1; }
st GATE2_PASS "lib=$LIB tree=$TREE"; sleep 2
unset PCAP FWS
mkdir -p $F
st TR_RUNNING "lib=$LIB tree=$TREE started $(date +%m-%dT%H:%M)"
NO_FIXED=1 TAPSTATS=1 DDS_TRACE=1 OUT_BASE=$F ./wtc_chainTR.sh > $F/chainTR.out 2>&1
grep -q TR_DONE $F/chainTR.out || { st TR_FAIL "see $F/chainTR.out"; exit 1; }
for c in $(cd $F && find . -mindepth 4 -maxdepth 4 -type d -path "*/rel_large/*"); do [ -d $D10/$c ] || continue
  for f in $(cd $D10/$c && ls | grep -E "^r[0-9]+_(cyclonedds|fastdds)_A\."); do cp -p $D10/$c/$f $F/$c/$f; done; done
FRESH_DDS=1 python3 wtc_train_score.py $F $RR 519fd93f=$P519 bdec801c=$D10 86e92d39=$P86 > $L/score.md 2>$L/score.err && python3 wtc_train_compact.py $L/score.md > $L/score_compact.md && python3 wtc_tap_read.py $F --json $L/tap.json > $L/tap_runs.md || { st SCORE_FAIL "full scorer"; exit 1; }
st TR_DONE "runs $(find $F -name '*.done' | wc -l) (incl. the reused DDS)"
