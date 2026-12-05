#!/usr/bin/env python3
"""Per-sample phase scoring for cells with rate steps (RS, P3-P7: any run with a <run>.steps file). The scoring rule from 2026-12-05
(FRAME_OVERHEAD_2026-12-05.md part 2): pooling by phase let the publish clock's alignment with the steps decide verdicts - a sample sent late in a
10 Mbit/s phase finishes at 30 Mbit/s, and one stack's set held 24 such samples where the other's held none.
Per sample: its phase = the step in force at its send time (CLOCK_MONOTONIC of the client, WTC_CLI_STEP_MONO_NS of each step); its ideal = its
stack's loss-free bytes crossing the link at the stepped rate from its send time, + the netem delay; IN-PHASE = its ideal transfer ends before the
next step (decided by the ideal, never by the stack's own latency, so a slow sample is not dropped for being slow).
Reported per cell, size, arm and phase (or rate band where a cell has more than 4 rates): OLD = every sample by send phase (n, p50, max);
NEW = the in-phase samples only (n, p50, p99, max) and the median of latency - ideal over them.
Ideal bytes per sample (models, loss-free): TickLE n MTU datagrams x 58 B (Ethernet+IP+UDP 42 + TickLE 16) + 6 + payload, n = 1 + ceil((size -
1446) / 1452), measured 1,090,510 B for 1 MiB (part 1); CycloneDDS defaults (FragmentSize 1344, MaxMessageSize 14720: 10 DATA_FRAGs a 14.7 kB
datagram, IP-fragmented); Fast DDS maxMessageSize 1472 (one DATA_FRAG of 1,404 B a 1,514 B frame).
Usage: wtc_phase_score.py label=<full dir> [label=<dir> ...] [--cells P5a,P5b,...] [--arms tickle-ad,...]  -> markdown
A dir is laid out <dir>/<W>/<rl1m|rl128k>/rel_large/<profile>/r<n>_<arm>_A.* (wtc_run.sh). Read-only."""
import glob, math, os, re, statistics as st, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import wtc_ab_summary as S

SIZES = {"rl1m": 1048576, "rl128k": 131072}
ARMS = ["tickle-ad", "tickle-ad-fmtu", "cyclonedds", "fastdds"]


def floor_bytes(arm, size):
    if arm.startswith("tickle"):
        n = 1 + math.ceil((size - 1446) / 1452)
        return size + n * 58 + 6
    if arm == "cyclonedds":
        data = size + 4; frags = math.ceil(data / 1344); msgs = math.ceil(frags / 10); b = data
        for m in range(msgs):
            k = min(10, frags - 10 * m); payload = min(k * 1344, data - m * 10 * 1344)
            udp = 48 + k * 36 + payload
            b += 48 + k * 36 + 8 + math.ceil((udp + 8) / 1480) * 34
        return b
    if arm == "fastdds":
        frags = math.ceil((size + 4) / 1404)
        return frags * 1514
    return size


def steps(base):
    out = []; mono = None; delay = 0.0
    for l in open(base + ".steps"):
        if l.startswith("WTC_CLI_NETEM") and not delay:
            m = re.search(r"delay (\d+)ms", l); delay = int(m.group(1)) / 1e3 if m else 0.0
        if l.startswith("WTC_CLI_STEP_MONO_NS"): mono = int(l.split()[1]) / 1e9
        m = re.match(r"\S+ step at=(\d+)s rate=([\d.]+)mbit", l)
        if m and mono is not None: out.append((mono, float(m.group(2)) * 1e6)); mono = None
    return out, delay


def finish(stp, t0, nbytes):
    t = t0; left = nbytes * 8.0
    i = max([k for k, s in enumerate(stp) if s[0] <= t0], default=0)
    while True:
        r = stp[i][1]; end = stp[i + 1][0] if i + 1 < len(stp) else 1e18
        if r > 0 and left <= r * (end - t): return t + left / r
        if r > 0: left -= r * (end - t)
        if end >= 1e18: return 1e18
        t = end; i += 1


def samples(base, arm):
    """[(sent mono s, latency s)] of the delivered samples"""
    if arm.startswith("tickle"):
        return [(v[0] / 1e9, v[1] / 1e3) for v in S.run(base)["lat_by_idx"].values() if v[1] is not None]
    try:
        offs = [float(re.search(r"offset_us=(-?[\d.]+)", open(base + x).read()).group(1)) for x in (".clockoff", ".clockoff2")]
    except (OSError, AttributeError):
        return []
    o = st.mean(offs) / 1e6; out = []
    try:
        for l in open(base + ".trace.sub"):
            q = l.split()
            if len(q) >= 3: out.append((int(q[1]) / 1e9, int(q[2]) / 1e9 - int(q[1]) / 1e9 - o))
    except OSError: pass
    return out


def score(dirn, cell, sz, arm):
    rows = []
    for b in sorted(glob.glob(f"{dirn}/{cell}/{sz}/rel_large/*/r*_{arm}_A.steps")):
        b = b[:-6]; stp, delay = steps(b)
        if not stp: continue
        fb = floor_bytes(arm, SIZES[sz])
        for sent, L in samples(b, arm):
            k = max([i for i, s in enumerate(stp) if s[0] <= sent], default=None)
            if k is None: continue
            end = stp[k + 1][0] if k + 1 < len(stp) else 1e18
            ideal_end = finish(stp, sent, fb)
            rows.append({"rate": stp[k][1], "L": L * 1e3, "ideal": (ideal_end - sent + delay) * 1e3, "inphase": ideal_end + delay <= end})
    return rows


def pct(v, q):
    v = sorted(v); return v[min(len(v) - 1, int(round(q * (len(v) - 1))))] if v else None


def f(x): return "-" if x is None else f"{x:,.0f}"


def groups(rows):
    rates = sorted({r["rate"] for r in rows})
    if len(rates) <= 4:
        return [(f"{r / 1e6:g} Mbit/s", [x for x in rows if x["rate"] == r]) for r in rates]
    bands = [("<= 10 Mbit/s", lambda r: r <= 10e6), ("10-20 Mbit/s", lambda r: 10e6 < r <= 20e6), ("> 20 Mbit/s", lambda r: r > 20e6)]
    return [("all phases", rows)] + [(n, [x for x in rows if fn(x["rate"])]) for n, fn in bands]


if __name__ == "__main__":
    dirs = [a.split("=", 1) for a in sys.argv[1:] if "=" in a and not a.startswith("--")]
    cells = sys.argv[sys.argv.index("--cells") + 1].split(",") if "--cells" in sys.argv else ["RS", "P3", "P4", "P5a", "P5b", "P6", "P7"]
    arms = sys.argv[sys.argv.index("--arms") + 1].split(",") if "--arms" in sys.argv else ARMS
    print("Phase scoring (wtc_phase_score.py): OLD = every sample by send phase; NEW = samples whose ideal transfer stayed inside the phase; "
          "L - ideal = median of latency minus the sample's own loss-free ideal (ms).\n")
    print("| cell | size | phase | build | arm | OLD n | OLD p50 | OLD max | NEW n | NEW p50 | NEW p99 | NEW max | L - ideal (median) |")
    print("|---|---|---|---|---|---|---|---|---|---|---|---|---|")
    for cell in cells:
        for sz in ("rl1m", "rl128k"):
            for lab, d in dirs:
                for arm in arms:
                    rows = score(d, cell, sz, arm)
                    if not rows: continue
                    for name, g in groups(rows):
                        if not g: continue
                        old = [x["L"] for x in g]; new = [x for x in g if x["inphase"]]; nl = [x["L"] for x in new]
                        ex = st.median([x["L"] - x["ideal"] for x in new]) if new else None
                        print(f"| {cell} | {sz[2:]} | {name} | {lab} | {arm} | {len(old)} | {f(st.median(old))} | {f(max(old))} | {len(nl)} | "
                              f"{f(st.median(nl) if nl else None)} | {f(pct(nl, .99))} | {f(max(nl) if nl else None)} | {f(ex)} |")
