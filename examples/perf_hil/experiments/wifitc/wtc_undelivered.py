#!/usr/bin/env python3
"""Undelivered samples per run (pre-match rule applied), for given cells. Usage: wtc_undelivered.py <root> <W:size> ... -> prints runs with
undelivered samples and a TOTAL line"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import wtc_ab_summary as S
from wtc_prematch import prematch
root = sys.argv[1]; tot = 0
for spec in sys.argv[2:]:
    w, size = spec.split(":")
    for an, arm in S.ARMS:
        for b in S.cellruns(root, w, size, S.prof(w), arm):
            pub = 0
            for d in S.kvs(b + ".near"): pub = int(float(d.get("published", pub) or pub))
            n = S.run(b)["n"]; pm = prematch(b, arm, pub)[0]; u = max(0, pub - n - pm)
            if u: print(f"{w} {size} {an} {b.split('/')[-1][:2]}: {u} undelivered (published {pub}, delivered {n}, pre-match {pm})")
            tot += u
print(f"TOTAL undelivered: {tot}")
