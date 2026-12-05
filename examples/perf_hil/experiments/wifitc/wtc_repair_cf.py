#!/usr/bin/env python3
"""Counterfactual for REPAIR_TIMING_128K_2026-12-05.md: each late unit (final repair > one link delay + 25 ms after its first NACK)
repaired at first NACK + RTT + 10 ms + link delay; per-sample latency falls by how much earlier its last unit completes. Read-only."""
import os, sys, statistics as st
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import wtc_repair_timing as T, wtc_ab_summary as S
R = os.path.expanduser("~/rig_results_safe/wtc_stage0_pcap_20261205/runs")
D = os.path.expanduser("~/rig_results_safe/wtc_train10_20261202/full")
def pct(v, q): v = sorted(v); return v[min(len(v)-1, int(round(q*(len(v)-1))))]
for c in ("N4", "M2"):
    for a in ("tickle-ad-fmtu", "tickle-ad"):
        lat0, lat1, cls = [], [], {"reask_ms": [], "hold_ms": [], "unanswered_asks": []}
        for r in range(1, 7):
            b = f"{R}/{c}/rl128k/rel_large/{c}/r{r}_{a}_A"
            o = T.analyse(b, 1)
            # rebuild asks per unit
            asked = {}
            acks = []
            import struct
            for t, src, u in T.frames(b + ".cli.pcap"):
                if src != T.R_IP: continue
                for full, typ, bb in T.subs(u):
                    if typ == 3 and len(bb) >= 20:
                        seq = struct.unpack("<I", bb[12:16])[0]; nw = struct.unpack("<H", bb[16:18])[0]
                        for wi in range(nw):
                            if len(bb) < 28 + 8*wi: break
                            w = struct.unpack("<Q", bb[20+8*wi:28+8*wi])[0]
                            for j in range(64):
                                if w >> j & 1: asked.setdefault(seq+64*wi+j, []).append(t)
            units = [p for p in o["lost_units"] if p["r1"] is not None and p["nackt"] is not None]
            owd_n = st.median([p["nack"] for p in units]); owd_r = st.median([p["rep"] for p in units if p["asks"] <= 1])
            rtt = owd_n + owd_r
            by = {}
            for p in units:
                A = [t for t in asked.get(p["seq"], []) if t >= p["nackt"] - 1e-4]
                # repair seen after reps; final repair = last repair time (the one that got through: the last)
                last = p["t_loss"] + p["done"]
                cf = p["nackt"] + owd_r if last - p["nackt"] <= owd_r + 0.025 else p["nackt"] + rtt + 0.010 + owd_r
                if last - p["nackt"] > owd_r + 0.025:
                    A2 = [t for t in A if t > p["nackt"] + 0.002]
                    if A2:
                        cls["reask_ms"].append((A2[0] - p["nackt"]) * 1000)
                        ans = max([t for t in A if t <= last - owd_r + 0.003] or [A2[0]])
                        cls["hold_ms"].append(max(0, ans - A2[0]) * 1000)
                        cls["unanswered_asks"].append(sum(1 for t in A2 if t < ans - 0.001))
                cf = min(cf, last)
                d = by.setdefault(p["smp"], [0, 0]); d[0] = max(d[0], last); d[1] = max(d[1], cf)
            run = S.run(b); lat = run["lat_by_idx"]
            first = sorted({v for v in [p["smp"] for p in o["lost_units"]]})
            smps = sorted({s for s in by})
            # map sample-seq -> LAT index via order of all samples' first seq
            allsm = sorted(set(T.analyse.__globals__.get("_x", [])) or [])
            # use analyse's mapping
            idx_of = {}
            seqs = set()
            for t, src, u in T.frames(b + ".cli.pcap"):
                if src != T.W_IP: continue
                for full, typ, bb in T.subs(u):
                    if typ in T.FRAG:
                        fs = T.frag_seq(typ, bb)
                        if fs: seqs.add(fs[1])
            idx_of = {s: i for i, s in enumerate(sorted(seqs))}
            for i, (sent, l) in lat.items():
                lat0.append(l)
                sm = next((s for s, j in idx_of.items() if j == i), None)
                gain = 0
                if sm in by: gain = max(0, (by[sm][0] - by[sm][1]) * 1000)
                lat1.append(max(l - gain, 0))
        print("top3 est", sorted(lat1)[-3:])
        print(f"{c} 128K {a}: n={len(lat0)} now p50 {pct(lat0,.5):.0f} p99 {pct(lat0,.99):.0f} max {max(lat0):.0f} -> est. p50 {pct(lat1,.5):.0f} p99 {pct(lat1,.99):.0f} max {max(lat1):.0f} ms;"
              f" late units {len(cls['reask_ms'])}: reader re-ask after median {st.median(cls['reask_ms']):.0f} (max {max(cls['reask_ms']):.0f}) ms, writer hold after re-ask median {st.median(cls['hold_ms']):.0f} (p90 {pct(cls['hold_ms'],.9):.0f}, max {max(cls['hold_ms']):.0f}) ms, re-asks left unanswered median {st.median(cls['unanswered_asks'])} max {max(cls['unanswered_asks'])}")
for c in ("N4", "M2"):
    for fw in ("fastdds", "cyclonedds"):
        v = []
        for b in S.cellruns(D, c, "rl128k", c, fw):
            v += S.run(b)["lats"]
        if v: print(f"{c} 128K {fw}: n={len(v)} p50 {pct(v,.5):.0f} p99 {pct(v,.99):.0f} max {max(v):.0f}")
