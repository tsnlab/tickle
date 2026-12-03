#!/usr/bin/env python3
"""2.3.0 smoke gate (coordinator, 2026-12-01). Inputs: the scorer's markdown (FRESH_DDS=1, compared against 519fd93f) and
wtc_tap_read.py's JSON. Gate: 0 samples undelivered (TickLE arms); S1 1 MiB p50 <= 2,304 ms on both arms; no cell's p50 more than max(2 %, 1 ms)
above 519fd93f's (median of its per-run p50) on the same arm; TickLE forward bytes per delivered byte <= both DDS arms in every cell;
TRAIN heartbeats present in every TickLE run. "Undelivered" leaves out samples published before the reader matched (the scorer's
"pre-match (excluded)" column, wtc_prematch.py: excluded only with evidence; a sample sent then lost or abandoned still counts). Exit 0 = pass. With several runs per arm, the arm's p50 is the median of its per-run p50s. Usage: wtc_train23_gate.py <score.md> <tap.json> [--refs a,b] [--retx W:size:arm:limit]"""
import json, re, statistics as st, sys
md, tj = open(sys.argv[1]).read(), json.load(open(sys.argv[2]))
# optional: --refs 519fd93f,bdec801c (default 519fd93f) and --retx W:size:arm:limit (e.g. P3:rl1m:AUTO:600)
REFS = sys.argv[sys.argv.index("--refs") + 1].split(",") if "--refs" in sys.argv else ["519fd93f"]
# --except W:size:arm[,...]: accepted exceptions (coordinator decisions), reported but not failed (e.g. P5a:rl128k:fmtu, 2026-12-03)
EXC = set(tuple(x.split(":")) for x in sys.argv[sys.argv.index("--except") + 1].split(",")) if "--except" in sys.argv else set()
RETX = None
if "--retx" in sys.argv:
    q = sys.argv[sys.argv.index("--retx") + 1].split(":"); RETX = ((q[0], q[1], q[2]), float(q[3]))
SZ = {"128 KiB": "rl128k", "1 MiB": "rl1m"}
cells = {}
for blk in re.split(r"\n### ", md)[1:]:
    w, sd = blk.split("\n", 1)[0].split(", "); sd = sd.strip()
    for l in blk.splitlines():
        if not l.startswith("| ") or l.startswith("| arm"): continue
        c = [x.strip() for x in l.strip("|").split("|")]
        if len(c) < 5 or c[1] == "0": continue
        cells.setdefault((w, SZ[sd]), {})[c[0]] = c
fails, lines = [], []
def num(x): return float(x.replace(",", "")) if x not in ("-", "inf", "") else float("inf")
for (w, sz), arms in sorted(cells.items()):
    if "AUTO" not in arms: continue  # a cell of the reused baselines only
    for a in ("AUTO", "fmtu"):
        if a not in arms: fails.append(f"{w}/{sz}/{a}: no run"); continue
        r = arms[a]; und, pub = map(int, r[2].split("/")); p50 = num(r[3].split(" / ")[0]); pm = r[-1] if len(r) >= 12 else "0"
        if und: fails.append(f"{w}/{sz}/{a}: {und} undelivered")
        # p50 of this arm: its own per-run median when it has several runs (coordinator, 2026-12-02), else the pooled p50
        runs = [num(x) for x in r[4].split(", ")]
        if len(runs) > 1: p50 = st.median(runs)
        ok = True; ref = None
        for lab in REFS:  # every reference build: no worse than its per-run p50 median by more than max(2 %, 1 ms)
            prev = arms.get(f"{a}@{lab}")
            if not prev: continue
            rr = st.median(num(x) for x in prev[4].split(", ")); lim = max(rr * 1.02, rr + 1.0)
            if lab == "519fd93f": ref = rr
            if p50 > lim:
                ok = False
                if (w, sz, a) in EXC: lines.append(f"{w} {sz} {a}: ACCEPTED EXCEPTION, p50 {p50:,.0f} > max(1.02 x, +1 ms) {lab} {rr:,.0f}")
                else: fails.append(f"{w}/{sz}/{a}: p50 {p50:,.0f} > max(1.02 x, +1 ms) {lab} {rr:,.0f}")
        if RETX and (w, sz, a) == RETX[0]:
            rx = num(r[5])
            if rx > RETX[1]: fails.append(f"{w}/{sz}/{a}: retransmissions {rx:,.0f} per run (median) > {RETX[1]:,.0f}")
            lines.append(f"{w} {sz} {a} retransmissions per run (median of {len(runs)} runs) {rx:,.0f} (limit {RETX[1]:,.0f})")
        if (w, sz) == ("S1", "rl1m") and p50 > 2304: fails.append(f"S1/rl1m/{a}: p50 {p50:,.0f} > 2,304")
        lines.append(f"{w:4s} {sz:6s} {a:5s} p50 {p50:8,.0f} ms; 519fd93f {('%.0f' % ref) if ref else '-':>6s}; undelivered {und}/{pub}, pre-match excluded {pm} {'ok' if ok else 'WORSE'}")
tap = {}  # per cell and arm: the median of the runs' forward bytes per delivered byte (2026-12-04; was the last run's value); pcap of any run
for r in tj:
    if r["fwd"] and r["delivered"]:
        k = (r["w"], r["size"], r["arm"]); v = r["fwd"]["bytes"] / (r["delivered"] * (1048576 if r["size"] == "rl1m" else 131072))
        tap.setdefault(k, ([], None)); tap[k][0].append(v)
        if r["pcap"] and (tap[k][1] is None or r["pcap"]["train_hb"] > tap[k][1]["train_hb"]): tap[k] = (tap[k][0], r["pcap"])
tap = {k: (st.median(v[0]), v[1]) for k, v in tap.items()}
for (w, sz, arm), (bpb, pc) in sorted(tap.items()):
    if not arm.startswith("tickle"): continue
    dds = [tap.get((w, sz, d), (None,))[0] for d in ("cyclonedds", "fastdds")]
    if None in dds: fails.append(f"{w}/{sz}/{arm}: DDS tap counts missing"); continue
    if bpb > min(dds): fails.append(f"{w}/{sz}/{arm}: fwd bytes/byte {bpb:.3f} > DDS min {min(dds):.3f}")
    if not pc or pc["train_hb"] == 0: fails.append(f"{w}/{sz}/{arm}: no TRAIN heartbeat in the pcap")
    lines.append(f"{w:4s} {sz:6s} {arm:15s} fwd bytes/payload byte {bpb:.3f} (Cyclone {dds[0]:.3f}, Fast DDS {dds[1]:.3f}); TRAIN heartbeats {pc['train_hb'] if pc else '-'}")
print("\n".join(lines)); print("fails", len(fails)); [print("FAIL", f) for f in fails]
print("GATE", "PASS" if not fails else "FAIL"); sys.exit(0 if not fails else 1)
