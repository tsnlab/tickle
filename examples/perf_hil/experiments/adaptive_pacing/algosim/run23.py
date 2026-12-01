#!/usr/bin/env python3
"""2.3.0 candidates (DESIGN.md 29): every (workload, size, arm, seed), feedback model a (the library's).
usage: run23.py <algosim binary> <sched dir> <out dir> [jobs] [seeds]   (ARMS="lib,lib+b,..." to override)"""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

binary, sched, out = sys.argv[1:4]
jobs = int(sys.argv[4]) if len(sys.argv) > 4 else 4
nseeds = int(sys.argv[5]) if len(sys.argv) > 5 else 10
WL = ["RS", "N1", "N2", "N3", "N4", "P3", "P4", "P5a", "P5b", "P6", "P7", "M1", "M2", "S1", "S2"]
SIZES = [89, 723]  # 128 KiB, 1 MiB
ARMS = ["lib", "lib100", "lib+b", "lib+t", "lib+tf", "lib+s", "lib+r", "lib+bt", "lib+bs", "lib+ts", "lib+br",
        "lib+rs", "lib+bts", "lib+btfs", "lib+btsr", "lib+btfsr", "unp"]
if os.environ.get("ARMS"):
    ARMS = os.environ["ARMS"].split(",")
SEEDS = [12345 + sd * 7919 for sd in range(1, nseeds + 1)]
os.makedirs(out, exist_ok=True)

def one(t):
    wl, units, arm, seed = t
    path = f"{out}/{wl}_{units}_{arm}_a_{seed}.txt"
    if os.path.exists(path) and os.path.getsize(path) > 0:
        return
    r = subprocess.run(["nice", "-n", "10", binary, f"{sched}/{wl}.txt", str(units), arm, "a", str(seed)],
                       capture_output=True, text=True, timeout=600)
    if r.returncode != 0:
        print("FAILED", t, r.stderr[:200], file=sys.stderr)
        return
    with open(path, "w") as f:
        f.write(r.stdout)

tasks = [(wl, u, a, sd) for wl in WL for u in SIZES for a in ARMS for sd in SEEDS]
print(len(tasks), "runs", flush=True)
with ThreadPoolExecutor(jobs) as ex:
    list(ex.map(one, tasks))
print("done", flush=True)
