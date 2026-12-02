#!/usr/bin/env python3
"""Tail report (coordinator 2026-12-03): per cell and TickLE arm, pooled per-sample latency p50 / p99 / max for a candidate against reference
builds. Flag (report only, not a gate): the candidate's p99 above 1.2x the worst reference p99 and +50 ms, or its max above 1.25x the worst
reference max and +100 ms. Usage: wtc_tails.py cand=<root> --ref <label>=<root>[,<root>...] ... --cells W:size,W:size"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import wtc_ab_summary as S

args = sys.argv[1:]
cand = args[0].split("=", 1); refs = []; cells = []
i = 1
while i < len(args):
    if args[i] == "--ref": lab, roots = args[i + 1].split("=", 1); refs.append((lab, roots.split(","))); i += 2
    elif args[i] == "--cells": cells = [tuple(c.split(":")) for c in args[i + 1].split(",")]; i += 2
    else: i += 1


def pooled(roots, w, size, arm):
    v = []; n = 0
    for root in roots:
        for b in S.cellruns(root, w, size, S.prof(w), arm):
            v += S.run(b)["lats"]; n += 1
    if not v: return None
    v = sorted(v)
    return n, v[len(v) // 2], v[min(len(v) - 1, int(0.99 * len(v)))], v[-1]


flags = []
print(f"| cell | arm | {cand[0]} runs: p50 / p99 / max ms | " + " | ".join(f"{lab} runs: p50 / p99 / max" for lab, _ in refs) + " | tail flag |")
print("|---|---|---|" + "---|" * len(refs) + "---|")
for w, size in cells:
    for an, arm in S.ARMS:
        c = pooled([cand[1]], w, size, arm)
        rr = [pooled(roots, w, size, arm) for _, roots in refs]
        if not c: continue
        fmt = lambda t: "-" if not t else f"{t[0]}: {t[1]:,.0f} / {t[2]:,.0f} / {t[3]:,.0f}"
        have = [r for r in rr if r]
        flag = ""
        if have:
            p99r = max(r[2] for r in have); maxr = max(r[3] for r in have)
            if c[2] > 1.2 * p99r and c[2] > p99r + 50: flag += f"p99 {c[2]:,.0f} vs {p99r:,.0f}; "
            if c[3] > 1.25 * maxr and c[3] > maxr + 100: flag += f"max {c[3]:,.0f} vs {maxr:,.0f}"
        if flag: flags.append(f"{w} {size} {an}: {flag}")
        print(f"| {w} {'1 MiB' if size == 'rl1m' else '128 KiB'} | {an} | {fmt(c)} | " + " | ".join(fmt(r) for r in rr) + f" | {'**' + flag + '**' if flag else '-'} |")
print("\nTAIL FLAGS:", "; ".join(flags) if flags else "none")
