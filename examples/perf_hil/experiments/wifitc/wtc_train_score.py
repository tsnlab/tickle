#!/usr/bin/env python3
"""Scorer for the packet-train benchmark (wtc_chainTR.sh, ab/algo-impl 86e92d39) against the reused baselines.
Arms: new AUTO (tickle-ad), new forced MTU (tickle-ad-fmtu), ADAPTIVE 448b685f, fixed 95 %, CycloneDDS, Fast DDS.
Per workload and payload: runs, undelivered, p50 / p90 / max latency (pooled over runs), per-run p50, retransmissions (median per run),
rate tracking for the adaptive arms (RATETRACE rate_kbit time-weighted by el_ms against capacity = nominal netem rate x 0.991; an outage
step, loss 100 %, is excluded): median ratio, share within +-30 %, above 1.3x, below 0.7x; start-up: first-sample latency and the time from
the first round until the rate first sits within +-30 % of capacity for 3 consecutive rounds. Verdict: strict per-run p50 (WIN = every run
of the arm below every run of the rival, LOSE = the reverse, else TIE; a run with fewer than 3 delivered samples counts as infinity;
the A/A VOID rule does not apply, one copy per arm). Usage: wtc_train_score.py <full dir> <rig_results_safe dir> > out.md"""
import glob, os, re, statistics as st, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wtc_prematch import prematch  # samples published before the reader matched (coordinator, 2026-12-01)
F, R = sys.argv[1], sys.argv[2]
# optional: the earlier full run whose fixed 95 % arm (RS, P3-P7) is reused, and whose AUTO / fmtu arms are the comparison column
# argv[3:]: earlier full runs to compare against, as label=dir (or a bare dir, label "prev"); the fixed 95 % arm (RS, P3-P7) is reused from
# the last one given (the run that has it)
PREVS = [(a.split("=", 1) if "=" in a else ("prev", a)) for a in sys.argv[3:]]
PREV = PREVS[0][1] if PREVS else None
FIXD = PREVS[-1][1] if PREVS else F
PL = [l for l, _ in PREVS]
CARRIED = 0.991; INF = float("inf")
STATIC = {"S1": 4.0, "S2": 4.0, "M1": 30.0, "M2": 30.0}
WL = ["RS", "N1", "N2", "N3", "N4", "P7", "S1", "M2", "P3", "P4", "P5a", "P5b", "P6", "M1", "S2"]
ARMS = ["AUTO", "fmtu", "448b685f", "fixed95", "cyclonedds", "fastdds"] + [f"{a}@{l}" for l, _ in PREVS for a in ("AUTO", "fmtu")]
NOTE = {}

def prof(w): return w if (w in STATIC or w.startswith("N")) else "M1"

def arm_glob(w, size, arm):
    p = prof(w); new = f"{F}/{w}/{size}/rel_large/{p}"; fx = f"{FIXD}/{w}/{size}/rel_large/{p}"
    if arm in ("cyclonedds", "fastdds") and os.environ.get("FRESH_DDS") == "1":  # DDS re-measured in this run's session
        return glob.glob(f"{new}/r*_{arm}_A.done")
    if arm == "AUTO": return glob.glob(f"{new}/r*_tickle-ad_A.done")
    if arm == "fmtu": return glob.glob(f"{new}/r*_tickle-ad-fmtu_A.done")
    if "@" in arm:
        a, l = arm.split("@"); d = dict(PREVS)[l]
        return glob.glob(f"{d}/{w}/{size}/rel_large/{p}/r*_{'tickle-ad' if a == 'AUTO' else 'tickle-ad-fmtu'}_A.done")
    if w == "RS":
        if arm == "448b685f": return glob.glob(f"{R}/wtc_adaptive_reval2_20261125/RS/{size}/rel_large/M1/r*_tickle-ad_A.done")
        if arm == "fixed95": return glob.glob(f"{fx}/r*_tickle-k*_A.done")
        return glob.glob(f"{R}/wtc_ratestep_exact_20261124/{size}/rel_large/M1/r*_{arm}_A.done")
    if w.startswith("N"):
        d = f"{R}/wtc_5g_20261126/{w}/{size}/rel_large/{w}"
        return glob.glob(f"{d}/r*_{ {'448b685f':'tickle-ad','fixed95':'tickle-k*'}.get(arm, arm) }_A.done")
    if w.startswith("P"):
        if arm == "fixed95": return glob.glob(f"{fx}/r*_tickle-k*_A.done")
        d = f"{R}/wtc_varybw_20261126/{w}/{size}/rel_large/M1"
        return glob.glob(f"{d}/r*_{'tickle-ad' if arm == '448b685f' else arm}_A.done")
    # static
    if arm == "448b685f":
        if w in ("S1", "S2") and size == "rl128k":
            NOTE[(w, size)] = "448b685f has no S1/S2 128 KiB data: the 448b685f column here is 7c6e4fe3 (v7, 5 runs)"
            return glob.glob(f"{R}/wtc_adaptive_20261121_v7/D_all/rl128k/rel_large/{w}/r*_tickle-ad_A.done")
        sub = ("rl1m_S" if w[0] == "S" else "rl1m_M") if size == "rl1m" else "rl128k_M"
        return glob.glob(f"{R}/wtc_adaptive_reval2_20261125/ST/{sub}/rel_large/{w}/r*_tickle-ad_A.done")
    if arm == "fixed95": return glob.glob(f"{R}/wtc_20261117/C/{size}/rel_large/{w}/r*_tickle-p95_A.done")
    return glob.glob(f"{R}/wtc_20261117/A/{size}/rel_large/{w}/r*_{arm}_A.done")

def kv(p):
    try:
        for l in open(p, errors="replace"):
            if l.startswith("RESULT"): return dict(t.split("=", 1) for t in l.replace("RESULT:", "RESULT").split() if "=" in t)
    except OSError: pass
    return {}

def off_ms(b):
    v = []
    for s in (".clockoff", ".clockoff2"):
        try: v.append(float(re.search(r"offset_us=(-?[0-9.]+)", open(b + s).read()).group(1)))
        except Exception: pass
    return sum(v) / len(v) / 1000 if v else 0.0

def unwrap(x): return x - 18446744073709551.616 if x > 9223372036854775.0 else x

def lats(b):
    """per-sample latencies (ms) in index order where known; first-sample latency"""
    off = off_ms(b); got = {}
    try:
        for l in open(b + ".far", errors="replace"):
            if l.startswith("LAT "):
                f = dict(t.split("=") for t in l.split()[1:]); got[int(f["index"])] = (int(f["arrived_ns"]) - int(f["sent_ns"])) / 1e6 - off
    except OSError: pass
    if got:
        return [got[i] for i in sorted(got)], got.get(min(got))
    try: v = [unwrap(float(x)) / 1000 - off for x in open(b + ".lat.sub").read().split()]
    except OSError: v = []
    if v: return v, v[0]
    try:
        pubs = {int(q): int(s) for q, s in (l.split() for l in open(b + ".trace.pub"))}
        subs = {}
        for l in open(b + ".trace.sub"):
            q, s, r = l.split(); subs[int(q)] = (int(r) - int(s)) / 1e6 - off
        v = [subs[q] for q in sorted(subs)]
        return v, (v[0] if v else None)
    except (OSError, ValueError): return [], None

def markers(b, w):
    """[(mono_ns, cap_mbit, outage)] or None for static"""
    if w in STATIC: return None
    out = []
    if w.startswith("N"):
        try:
            for l in open(b + ".netemlog"):
                f = l.split()
                if len(f) >= 4: out.append((int(f[0]), int(f[1]) / 1000.0, f[3] == "100%"))
        except OSError: pass
        return out
    try: txt = open(b + ".steps").read()
    except OSError: return out
    mono = None
    for l in txt.splitlines():
        m = re.match(r"WTC_CLI_STEP_MONO_NS (\d+)", l)
        if m: mono = int(m.group(1)); continue
        m = re.search(r"step at=(\d+)s rate=(\d+)mbit", l)
        if m and mono is not None: out.append((mono, float(m.group(2)), False)); mono = None
    return out

def cap_at(mk, t, init):
    c = init
    for mono, r, o in mk:
        if mono <= t: c = (r, o)
        else: break
    return c

def tracking(b, w):
    """returns list of (ratio, weight) and the settle time (s)"""
    tr = []
    try:
        for l in open(b + ".near", errors="replace"):
            if l.startswith("RATETRACE"): tr.append(dict(t.split("=", 1) for t in l.split()[1:] if "=" in t))
    except OSError: return [], None
    if not tr: return [], None
    mk = markers(b, w); res = []; settle = None; run = 0; t0 = float(tr[0]["t_ms"])
    for x in tr:
        try: t_ms = float(x["t_ms"]) - float(x["el_ms"]) / 2; wgt = float(x["el_ms"]); r = float(x["rate_kbit"]) / 1000
        except Exception: continue
        if mk is None: cap, outage = STATIC[w], False
        elif not mk: continue
        else:
            if (w.startswith("N") and t_ms * 1e6 < mk[0][0] - 5e9) or t_ms * 1e6 > mk[-1][0] + 300e9: continue
            cap, outage = cap_at(mk, t_ms * 1e6, (30.0 if not w.startswith("N") else 60.0, False))
        if outage: continue
        q = r / (cap * CARRIED); res.append((q, wgt))
        if settle is None:
            run = run + 1 if 0.7 <= q <= 1.3 else 0
            if run >= 3: settle = (float(x["t_ms"]) - t0) / 1000
    return res, settle

def pct(v, p):
    v = sorted(v); return v[min(len(v) - 1, int(p / 100 * len(v)))] if v else None

def f0(x): return "-" if x is None else ("inf" if x == INF else f"{x:,.0f}")

score = {}  # (size, arm, rival) -> [W,T,L]
print("# Packet-train benchmark: scoring tables\n")
for size, sd in (("rl128k", "128 KiB"), ("rl1m", "1 MiB")):
    print(f"\n## {sd}\n")
    for w in WL:
        per = {}; rows = []
        for arm in ARMS:
            runs = sorted(arm_glob(w, size, arm))
            pooled = []; pooled_s = []; summ = False; meds = []; und = 0; pmt = 0; pub = 0; rtx = []; first = []; trk = []; sets = []
            for d in runs:
                b = d[:-5]; n = kv(b + ".near"); fa = kv(b + ".far")
                p = int(float(n.get("published", 0) or 0)); dl = int(float(fa.get("delivered", fa.get("scored", 0)) or 0))
                v, f1 = lats(b); pub += p
                pm, _ = prematch(b, arm, p); pmt += pm; und += max(0, p - dl - pm)  # pre-match samples: own column, not undelivered
                if not v and dl > 0 and "latency_median_us" in fa:  # old build without per-sample trace: per-run summaries
                    o = off_ms(b); summ = True
                    r50 = unwrap(float(fa["latency_median_us"])) / 1000 - o
                    pooled_s.append((r50, unwrap(float(fa["latency_p99_us"])) / 1000 - o, unwrap(float(fa.get("latency_max_us", fa["latency_p99_us"]))) / 1000 - o))
                    meds.append(r50 if dl >= 3 else INF)
                else:
                    pooled += v; meds.append(st.median(v) if len(v) >= 3 else INF)
                if "retransmitted" in n and arm not in ("cyclonedds", "fastdds"): rtx.append(float(n["retransmitted"]))
                if f1 is not None: first.append(f1)
                if arm in ("AUTO", "fmtu", "448b685f") or "@" in arm:
                    t, s = tracking(b, w); trk += t
                    if s is not None: sets.append(s)
            per[arm] = meds
            if not runs: rows.append(f"| {arm} | 0 | no data ||||||||||"); continue
            tk = "- | - | - | -"
            if trk:
                tot = sum(x[1] for x in trk); acc = 0; med = None
                for q, wt in sorted(trk):
                    acc += wt
                    if acc >= tot / 2: med = q; break
                wi = sum(wt for q, wt in trk if 0.7 <= q <= 1.3) / tot; hi = sum(wt for q, wt in trk if q > 1.3) / tot; lo = sum(wt for q, wt in trk if q < 0.7) / tot
                tk = f"{med:.2f} | {100*wi:.0f} % | {100*hi:.0f} % | {100*lo:.0f} %"
            stp = f"{f0(st.median(first)) if first else '-'} ms / " + (f"{st.median(sets):.1f} s" if sets else ("-" if (arm not in ('AUTO','fmtu','448b685f') and "@" not in arm) else "never"))
            lat = (f"{f0(st.median(pooled))} / {f0(pct(pooled,90))} / {f0(max(pooled))}" if pooled else
                   (f"{f0(st.median(x[0] for x in pooled_s))} / p99 {f0(st.median(x[1] for x in pooled_s))}† / {f0(max(x[2] for x in pooled_s))}" if pooled_s else "-"))
            rows.append(f"| {arm} | {len(runs)} | {und}/{pub} | {lat} | {', '.join(f0(m) for m in meds)} | {f0(st.median(rtx)) if rtx else '-'} | {tk} | {stp} | {pmt} |")
        print(f"\n### {w}, {sd}\n")
        if (w, size) in NOTE: print(f"*Note: {NOTE[(w, size)]}.*\n")
        print("| arm | runs | undelivered | p50 / p90 / max ms | per-run p50 ms | retx / run | rate/cap median | within +-30 % | >1.3x | <0.7x | start-up: first sample / settle | pre-match (excluded) |")
        print("|---|---|---|---|---|---|---|---|---|---|---|---|")
        for r in rows: print(r)
        vs = []
        for a in ("AUTO", "fmtu"):
            A = per.get(a) or []; parts = []
            for o in ("cyclonedds", "fastdds", "fixed95", "448b685f")  + tuple(f"{a}@{l}" for l in PL):
                O = per.get(o) or []
                if not A or not O: parts.append(f"{o} n/a"); continue
                if all(x < y for x in A for y in O): v = "WIN"
                elif all(y < x for x in A for y in O): v = "LOSE"
                else: v = "TIE"
                score.setdefault((size, a, o), [0, 0, 0])["WTL".index(v[0])] += 1
                parts.append(f"{o} **{v}**")
            vs.append(f"- **{a}** vs " + ", ".join(parts))
        print("\n" + "\n".join(vs))
print("\n† old build without a per-sample trace: median of the per-run p50, median of the per-run p99 (no p90), max of the per-run max.")
print("\n## Totals (WIN / TIE / LOSE over the 15 workloads, strict per-run p50)\n")
print("| payload | arm | vs CycloneDDS | vs Fast DDS | vs fixed 95 % | vs ADAPTIVE 448b685f |" + "".join(f" vs the same arm at {l} |" for l in PL))
print("|---|---|---|---|---|---|" + "---|" * len(PL))
for size, sd in (("rl128k", "128 KiB"), ("rl1m", "1 MiB")):
    for a in ("AUTO", "fmtu"):
        print(f"| {sd} | {a} | " + " | ".join("/".join(map(str, score.get((size, a, o), [0, 0, 0]))) for o in ("cyclonedds", "fastdds", "fixed95", "448b685f") + tuple(f"{a}@{l}" for l in PL)) + " |")
