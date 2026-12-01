#!/usr/bin/env python3
"""Tables of DESIGN.md 29 from run23.py's results. usage: agg23.py <res dir> [markdown out]
Per cell (workload x size) and arm: the per-run p50 of the sample latency (median over seeds, min..max), its change
against the library (lib, 97 %) paired by seed, seeds faster / slower, data bytes on the wire per delivered byte, the
retransmitted share, and delivery (a sample still open when the run ends is not counted undelivered)."""
import collections, glob, os, re, statistics, sys

res = sys.argv[1]
WL = ["RS", "N1", "N2", "N3", "N4", "P3", "P4", "P5a", "P5b", "P6", "P7", "M1", "M2", "S1", "S2"]
SIZE = {89: "128K", 723: "1M"}
runs = collections.defaultdict(dict)
arms = []
for p in glob.glob(f"{res}/*.txt"):
    m = re.match(r"(.+?)_(\d+)_(.+)_a_(\d+)\.txt$", os.path.basename(p))
    if not m or os.path.getsize(p) == 0:
        continue
    wl, units, arm, seed = m.groups()
    line = open(p).read().strip()
    head, _, lat = line.partition(" lat=")
    d = {k: float(v) for k, v in (kv.split("=") for kv in head.split())}
    v = sorted(float(x) for x in lat.split(",") if x)
    d["p50"] = v[len(v) // 2] if v else float("inf")
    d["lost"] = max(0, int(d["started"] - d["done"]) - 1)  # the last may be open at the end
    runs[(wl, int(units), arm)][int(seed)] = d
    if arm not in arms:
        arms.append(arm)
order = ["lib", "lib100", "lib+b", "lib+t", "lib+f", "lib+tf", "lib+s", "lib+r", "lib+bf", "lib+bfs", "lib+bsr", "lib+fsr", "lib+bfsr", "lib+bt", "lib+bs", "lib+ts", "lib+br",
         "lib+rs", "lib+bts", "lib+btfs", "lib+btsr", "lib+btfsr", "unp"]
arms = [a for a in order if a in arms] + [a for a in arms if a not in order]

out = []
def w(s=""):
    out.append(s)

summary = collections.defaultdict(list)  # arm -> [(cell, delta)]
for wl in WL:
    for u in (89, 723):
        base = runs.get((wl, u, "lib"), {})
        if not base:
            continue
        w(f"#### {wl} {SIZE[u]}")
        w()
        w("| arm | p50 ms (median, min..max over seeds) | vs lib: median paired change ms | seeds faster/slower | wire/delivered | retx % | undelivered |")
        w("|---|---|---|---|---|---|---|")
        for a in arms:
            r = runs.get((wl, u, a), {})
            if not r:
                continue
            p = [x["p50"] for x in r.values()]
            pairs = [r[s]["p50"] - base[s]["p50"] for s in r if s in base]
            dm = statistics.median(pairs) if pairs else float("nan")
            fa = sum(1 for x in pairs if x < -0.05)
            sl = sum(1 for x in pairs if x > 0.05)
            wire = statistics.median(x["wire"] for x in r.values())
            retx = statistics.median(x["retx"] for x in r.values())
            lost = sum(x["lost"] for x in r.values())
            w(f"| {a} | {statistics.median(p):.1f} ({min(p):.1f}..{max(p):.1f}) | {dm:+.1f} | {fa}/{sl} | {wire:.3f} | {retx:.2f} | {lost} |")
            summary[a].append((f"{wl} {SIZE[u]}", dm, fa, sl, len(pairs), wire, lost))
        w()

hdr = []
hdr.append("### Summary over the 30 cells: median paired change of the per-run p50 against lib (ms; - is faster)")
hdr.append("")
hdr.append("| arm | cells faster in every seed | cells slower in any seed | worst cell | best cell | wire/delivered (worst cell) | undelivered |")
hdr.append("|---|---|---|---|---|---|---|")
for a in arms:
    s = summary[a]
    if a == "lib" or not s:
        continue
    allf = sum(1 for c in s if c[2] == c[4])
    anys = sum(1 for c in s if c[3] > 0)
    worst = max(s, key=lambda c: c[1])
    best = min(s, key=lambda c: c[1])
    ww = max(s, key=lambda c: c[5])
    hdr.append(f"| {a} | {allf} | {anys} | {worst[0]} {worst[1]:+.1f} | {best[0]} {best[1]:+.1f} | {ww[0]} {ww[5]:.3f} | {sum(c[6] for c in s)} |")
hdr.append("")
text = "\n".join(hdr + out)
if len(sys.argv) > 2:
    open(sys.argv[2], "w").write(text + "\n")
print(text)
