#!/usr/bin/env python3
"""Start-up collapse detector (2026-12-03). A run collapsed if, in its first 20 s, the writer's paced rate (RATETRACE rate_kbit) stayed below
1 Mbit/s for 3 s or more, or the writer abandoned a sample from its send ring (large_tail_abandoned > 0). A slow first sample (> 5 s) alone is
reported but not a collapse: on S2's bursty loss it also happens on bdec801c and 8d4a5d71 without any rate collapse (repair delay).
Usage: wtc_collapse.py <label>=<root> ... (S2 1 MiB, both TickLE arms)  -> per run and per build counts; exit 0"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import wtc_ab_summary as S
tot = {}
W = "S2"; SIZE = "rl1m"; args = sys.argv[1:]
while args and args[0].startswith("--"):
    if args[0].startswith("--cell="): W = args[0].split("=", 1)[1]
    elif args[0].startswith("--size="): SIZE = args[0].split("=", 1)[1]  # rl1m (default) or rl128k
    args = args[1:]
for spec in args:
    lab, root = spec.split("=", 1)
    for an, arm in S.ARMS:
        for b in S.cellruns(root, W, SIZE, S.prof(W), arm):
            r = S.run(b); k = {}
            for d in S.kvs(b + ".near"): k.update(d)
            low = 0.0; worst = 0.0; t0 = float(r["tr"][0]["t_ms"]) if r["tr"] else 0
            for x in r["tr"]:
                t = (float(x["t_ms"]) - t0) / 1000
                if t > 20: break
                if float(x["rate_kbit"]) < 1000: low += float(x["el_ms"]) / 1000; worst = max(worst, low)
                else: low = 0.0
            ab = int(k.get("large_tail_abandoned", 0) or 0); first = r["first"]
            col = worst >= 3 or ab > 0
            slow = first is not None and first > 5000
            tot.setdefault(lab, [0, 0]); tot[lab][0] += 1; tot[lab][1] += col
            print(f"{lab:10s} {an:4s} {b.split('/')[-1][:2]}  low-rate run {worst:4.1f} s  tail_abandoned {ab}  first sample {S.f(first)} ms  p50 {S.f(r['p50'])}  -> {'COLLAPSE' if col else ('ok (slow first sample)' if slow else 'ok')}")
for lab, (n, c) in tot.items(): print(f"TOTAL {lab}: {c} collapse(s) in {n} runs")
