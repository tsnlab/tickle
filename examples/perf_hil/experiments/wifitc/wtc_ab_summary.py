#!/usr/bin/env python3
"""Per-run and per-cell summaries straight from the run files, for the 2026-12-02 A/Bs and the noise check.
Per run: p50 (median of the per-sample latency, sender clock -> receiver clock, offset-corrected), first-sample latency, per-sample
latencies, retransmissions, deferred repairs (pacing_repairs_deferred), repair_holds (if printed), train counters, the first round with RATETRACE st != 0
(the rate controller left START; st is the controller state, not a train flag), forward tap bytes per delivered payload byte.
Usage: wtc_ab_summary.py <mode> ... (modes below)"""
import glob, json, os, re, statistics as st, sys

SZ = {"rl1m": 1048576, "rl128k": 131072}


def kvs(p):
    out = []
    try:
        for l in open(p, errors="replace"):
            if l.startswith("RESULT"): out.append(dict(t.split("=", 1) for t in l.replace("RESULT:", "RESULT").split() if "=" in t))
    except OSError: pass
    return out


def off_ms(b):
    v = []
    for s in (".clockoff", ".clockoff2"):
        try: v.append(float(re.search(r"offset_us=(-?[0-9.]+)", open(b + s).read()).group(1)))
        except Exception: pass
    return sum(v) / len(v) / 1000 if v else 0.0


def tc(p):
    try: m = re.search(r"Sent (\d+) bytes (\d+) pkt \(dropped (\d+)", open(p).read())
    except OSError: return None
    return tuple(map(int, m.groups())) if m else None


def run(b):
    o = off_ms(b); lat = {}
    for l in open(b + ".far", errors="replace"):
        if l.startswith("LAT "):
            f = dict(t.split("=") for t in l.split()[1:]); lat[int(f["index"])] = (int(f["sent_ns"]), (int(f["arrived_ns"]) - int(f["sent_ns"])) / 1e6 - o)
    if not lat:  # DDS (and old builds): per-sample latencies in .lat.sub, the receiver-minus-sender ns count as an unsigned 64-bit us value
        try:
            for i, x in enumerate(open(b + ".lat.sub").read().split()):
                u = float(x); u = u - 18446744073709551.616 if u > 9223372036854775.0 else u
                lat[i] = (0, u / 1000 - o)
        except OSError: pass
    allk = {}
    for r in kvs(b + ".near"): allk.update(r)
    tr = [dict(t.split("=", 1) for t in l.split()[1:] if "=" in t) for l in open(b + ".near", errors="replace") if l.startswith("RATETRACE")]
    first_st = None
    if tr:
        t0 = float(tr[0]["t_ms"])
        for x in tr:
            if x.get("st", "0") != "0": first_st = (float(x["t_ms"]) - t0) / 1000; break
    a, z = tc(b + ".tc_before.cli"), tc(b + ".tc_after.cli")
    size = SZ[b.split("/")[-5]] if b.split("/")[-5] in SZ else SZ.get(b.split("/")[-4], 1048576)
    v = [lat[i][1] for i in sorted(lat)]
    bpb = None
    if a and z and v:
        sb, sp, dr = z[0] - a[0], z[1] - a[1], z[2] - a[2]
        bpb = (sb + dr * (sb / sp if sp else 0)) / (len(v) * size)
    g = lambda k: allk.get(k)
    return {"p50": st.median(v) if v else None, "first": lat.get(0, (0, None))[1], "lats": v, "lat_by_idx": lat, "n": len(v),
            "retx": g("retransmitted"), "deferred": g("pacing_repairs_deferred"), "holds": g("repair_holds"), "trains_sent": g("trains_sent"),
            "train_applied": g("train_applied"), "retrains": g("retrains_sent"), "retrain_answers": g("retrain_answers"), "first_st": first_st,
            "bpb": bpb, "tr": tr, "rc": g("rate_control"), **{k: g(k) for k in MEASURE_KEYS}}


def med(xs):
    xs = [float(x) for x in xs if x is not None]
    return st.median(xs) if xs else None


def f(x, d=0):
    return "-" if x is None else (f"{x:,.{d}f}")


def cellruns(root, w, size, prof, arm):
    return [d[:-5] for d in sorted(glob.glob(f"{root}/{w}/{size}/rel_large/{prof}/r*_{arm}_A.done"))]


def prof(w): return "M1" if w.startswith(("P", "RS")) else w


ARMS = (("AUTO", "tickle-ad"), ("fmtu", "tickle-ad-fmtu"))
# WTC_AB_ARMS="label=arm,label=arm": other arms for every reader that iterates ARMS (wtc_tails.py, wtc_collapse.py, wtc_undelivered.py), e.g. the
# receiver-side measurement arms "AUTO=tickle-adm,fmtu=tickle-adm-fmtu". Two arms, as wtc_tails.py's verdict expects.
if os.environ.get("WTC_AB_ARMS"):
    ARMS = tuple(tuple(x.split("=", 1)) for x in os.environ["WTC_AB_ARMS"].split(","))
# The writer's RESULT counters of the receiver-side measurement (ab/wire-ext's large bench): ACKNACK blocks applied, stamped originals sent,
# receiver-signal queue trips, rule A floor holds, rule B probes. A build without the measurement prints none of them.
MEASURE_KEYS = ("measure_blocks", "measure_stamped", "measure_trips", "measure_floor_holds", "measure_probes", "measure_karn",
                "karn_echo_samples", "karn_rtprop_skips", "karn_skips", "karn_fallbacks")


def cell_table(builds, cells, dds_root, ref_roots=()):
    """builds: [(label, root)]; cells: [(W, size)]; prints a markdown table per cell"""
    for w, size in cells:
        p = prof(w)
        print(f"\n**{w} {'1 MiB' if size == 'rl1m' else '128 KiB'}**\n")
        hdr = "| build | arm | per-run p50 (ms) | median p50 | first sample (ms, per run) | left START at (s, per run; RATETRACE st != 0) | trains sent / applied | retx / run (median) | deferred repairs (median) | repair_holds | fwd bytes / payload byte |"
        print(hdr); print("|---|---|---|---|---|---|---|---|---|---|---|")
        for lab, root in builds:
            for an, arm in ARMS:
                rs = [run(b) for b in cellruns(root, w, size, p, arm)]
                if not rs: continue
                print(f"| {lab} | {an} | {', '.join(f(r['p50']) for r in rs)} | **{f(med(r['p50'] for r in rs))}** | {', '.join(f(r['first']) for r in rs)} | "
                      f"{', '.join(f(r['first_st'], 1) for r in rs)} | "
                      f"{'/'.join(str(r['trains_sent'] or '-') for r in rs)} ; {'/'.join(str(r['train_applied'] or '-') for r in rs)} | {f(med(r['retx'] for r in rs))} | {f(med(r['deferred'] for r in rs))} | "
                      f"{f(med(r['holds'] for r in rs)) if any(r['holds'] is not None for r in rs) else '-'} | {f(med(r['bpb'] for r in rs), 3)} |")
        for lab, root in ref_roots:
            for an, arm in ARMS:
                rs = [run(b) for b in cellruns(root, w, size, p, arm)]
                if rs: print(f"| {lab} (ref) | {an} | {', '.join(f(r['p50']) for r in rs)} | {f(med(r['p50'] for r in rs))} | | | | {f(med(r['retx'] for r in rs))} | | | {f(med(r['bpb'] for r in rs), 3)} |")
        for dn in ("cyclonedds", "fastdds"):
            rs = [run(b) for b in cellruns(dds_root, w, size, p, dn)]
            if rs: print(f"| {dn} (fresh, wtc_train10) | - | {', '.join(f(r['p50']) for r in rs)} | {f(med(r['p50'] for r in rs))} | | | | | | | {f(med(r['bpb'] for r in rs), 3)} |")


def straddle(builds, H):
    """P5a 1 MiB: samples sent within 0.5 s before a step down (from the .steps markers); their latencies per run"""
    print("\n**P5a 1 MiB: samples sent up to 0.5 s before a rate step down (latency ms, per run)**\n")
    print("| build | arm | run | straddling samples (latency ms) | slow (> 900 ms) | rate 0.1-1.0 s after the step: max / capacity |")
    print("|---|---|---|---|---|---|")
    for lab, root in builds:
        for an, arm in ARMS:
            for b in cellruns(root, "P5a", "rl1m", "M1", arm):
                r = run(b); mk = []; mono = None
                for l in open(b + ".steps"):
                    m = re.match(r"WTC_CLI_STEP_MONO_NS (\d+)", l)
                    if m: mono = int(m.group(1)); continue
                    m = re.search(r"step at=(\d+)s rate=(\d+)mbit", l)
                    if m and mono: mk.append((mono, int(m.group(2)))); mono = None
                downs = [(mk[i][0], mk[i - 1][1], mk[i][1]) for i in range(1, len(mk)) if mk[i][1] < mk[i - 1][1]]
                hits = []; peaks = []
                for t_step, hi, lo in downs:
                    for i, (s, l) in r["lat_by_idx"].items():
                        if 0 <= t_step - s <= 0.5e9: hits.append(l)
                    rr = [float(x["rate_kbit"]) / 1000 for x in r["tr"] if 0.1e9 <= float(x["t_ms"]) * 1e6 - t_step <= 1.0e9]
                    if rr: peaks.append(max(rr) / lo)
                print(f"| {lab} | {an} | {b.split('/')[-1][:2]} | {', '.join(f(x) for x in hits)} | {sum(1 for x in hits if x > 900)} of {len(hits)} | "
                      f"{', '.join(f'{p:.1f}x' for p in peaks)} |")


def measure_table(roots, cells, arms):
    """Per run: the writer's measurement counters (MEASURE_KEYS) and the treatment check - an arm whose name has "adm" must show
    rate_control=3, measure_blocks > 0 and measure_stamped > 0; every other arm measure_blocks = measure_stamped = 0 (or no such keys: a build
    without the measurement). A run that fails it is VOID. Returns the number of VOID runs."""
    print("| cell | build | arm | run | p50 ms | rate_control | " + " | ".join(MEASURE_KEYS) + " | treatment |")
    print("|---|---|---|---|---|---|" + "---|" * len(MEASURE_KEYS) + "---|")
    void = 0
    for w, size in cells:
        for lab, root in roots:
            for arm in arms:
                for b in cellruns(root, w, size, prof(w), arm):
                    r = run(b)
                    if "admnk" in arm:  # Karn off (DESIGN.md 30.1): rate_control 4, measure_karn=0
                        ok = r["rc"] == "4" and r["measure_karn"] == "0" and int(r["measure_blocks"] or 0) > 0 and int(r["measure_stamped"] or 0) > 0
                    elif "adm" in arm:  # Karn on where the build has it (measure_karn printed): 1
                        ok = r["rc"] == "3" and r["measure_karn"] in (None, "1") and int(r["measure_blocks"] or 0) > 0 and int(r["measure_stamped"] or 0) > 0
                    else:
                        ok = int(r["measure_blocks"] or 0) == 0 and int(r["measure_stamped"] or 0) == 0
                    void += not ok
                    print(f"| {w} {size} | {lab} | {arm} | {b.split('/')[-1][:3].rstrip('_')} | {f(r['p50'])} | {r['rc'] or '-'} | "
                          + " | ".join(str(r[k]) if r[k] is not None else "-" for k in MEASURE_KEYS) + f" | {'ok' if ok else 'VOID'} |")
    print(f"\nMEASURE_TREATMENT {'OK' if void == 0 else 'VOID'} void_runs={void}")
    return void


if __name__ == "__main__":
    H = os.path.expanduser("~/rig_results_safe"); D10 = H + "/wtc_train10_20261202/full"
    mode = sys.argv[1]
    if mode == "measure":  # measure <label=root>[,...] <W:size>[,...] [arm,...]: the measurement counters per run and the treatment check
        roots = [tuple(x.split("=", 1)) for x in sys.argv[2].split(",")]
        cells = [tuple(x.split(":")) for x in sys.argv[3].split(",")]
        arms = sys.argv[4].split(",") if len(sys.argv) > 4 else ["tickle-adm", "tickle-adm-fmtu", "tickle-admnk", "tickle-admnk-fmtu", "tickle-ad", "tickle-ad-fmtu"]
        sys.exit(1 if measure_table(roots, cells, arms) else 0)
    if mode == "p5a":
        L = H + "/wtc_ab_p5a_20261202"
        cell_table([("8d4a5d71", L + "/base"), ("dee6b8d1 (P5a cap)", L + "/p5a")], [("P5a", "rl1m"), ("S2", "rl1m"), ("N4", "rl1m")], D10)
        straddle([("8d4a5d71", L + "/base"), ("dee6b8d1", L + "/p5a")], H)
    elif mode == "noise":
        L = H + "/wtc_noise_8d4a_20261202/runs"
        cell_table([("8d4a5d71 (noise)", L), ("8d4a5d71 (P5a A/B base)", H + "/wtc_ab_p5a_20261202/base"), ("8d4a5d71 (smoke)", H + "/wtc_train11_20261202/smoke")],
                   [("S2", "rl1m"), ("N4", "rl1m"), ("P5a", "rl128k"), ("P4", "rl128k")], D10,
                   ref_roots=[("bdec801c full", D10), ("519fd93f", H + "/wtc_train5_20261130/full")])
        print("\n**S2 1 MiB, 8d4a5d71 noise runs: per-sample latency (ms) and the start-up train**\n")
        print("| arm | run | samples 0-14 (ms) | left START at (s) | trains sent / applied |")
        print("|---|---|---|---|---|")
        for an, arm in ARMS:
            for b in cellruns(L, "S2", "rl1m", "S2", arm):
                r = run(b)
                print(f"| {an} | {b.split('/')[-1][:2]} | {', '.join(f(x) for x in r['lats'])} | {f(r['first_st'], 1)} | {r['trains_sent']} / {r['train_applied']} |")
    elif mode == "s2":
        L = H + "/wtc_ab_s2_20261202"
        cell_table([("8d4a5d71 base", L + "/base"), ("(b) 2e200dcf", L + "/s2b"), ("(b)+(c) 969ce65b", L + "/s2c")],
                   [("S2", "rl1m"), ("S1", "rl1m"), ("N2", "rl1m"), ("P3", "rl1m"), ("N4", "rl1m"), ("M2", "rl1m")], D10)
