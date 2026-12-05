#!/usr/bin/env python3
"""Repair timing from the tap pcaps of a TickLE run (read-only analysis, 2026-12-05).
cli.pcap (writer tap wtcgc): the writer's egress after the netem qdisc (what left the shaper) and the reader's ACKNACKs as they arrive.
srv.pcap (reader tap wtcgs): what reached the reader. A datagram the shaper dropped never appears in cli.pcap, so a loss shows as a gap
in the originals' sequence numbers (originals: single-header datagrams, 'k' marker; repairs: full-header datagrams addressed to the reader).
Per lost unit: t_loss = the time of the next original after the gap; t_nack = the first ACKNACK at the writer that asks for it (bit j set =
seq_no + j missing); t_rep = the first repair of it after that; rounds = repairs of it seen at the writer tap. The writer tap is after netem, so a
repair the shaper dropped is invisible here too (count those as RSTATS retransmitted minus repairs seen); repair_lost only counts repairs lost
between the two taps, which is 0 on this rig.
Usage: wtc_repair_timing.py <run base without extension> [n_worst]"""
import os, struct, sys, statistics as st
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import wtc_ab_summary as S

W_IP, R_IP = bytes([10, 90, 0, 2]), bytes([10, 90, 0, 3])
FRAG = {8, 9, 11, 12, 14, 15}


def frames(path):
    f = open(path, "rb"); gh = f.read(24)
    end = "<" if gh[:4] in (b"\xd4\xc3\xb2\xa1", b"\x4d\x3c\xb2\xa1") else ">"
    nano = gh[:4] in (b"\x4d\x3c\xb2\xa1", b"\xa1\xb2\x3c\x4d")
    while True:
        rh = f.read(16)
        if len(rh) < 16: return
        s, us, incl, _ = struct.unpack(end + "IIII", rh); pkt = f.read(incl)
        if len(pkt) < 46 or pkt[12:14] != b"\x08\x00" or pkt[23] != 17: continue
        if struct.unpack(">H", pkt[20:22])[0] & 0x1FFF: continue
        ihl = (pkt[14] & 15) * 4
        yield s + us / (1e9 if nano else 1e6), pkt[26:30], pkt[14 + ihl + 8:]


def subs(u):
    """[(full_header, type, body)]"""
    if u[:1] in (b"k", b"t"): return [(False, u[3], u[4:])]
    if u[:2] in (b"KT", b"TK"):
        out = []; o = 4
        while o + 4 <= len(u):
            t, ln = u[o], struct.unpack("<H", u[o + 2:o + 4])[0]
            out.append((True, t, u[o + 4:o + ln] if ln >= 4 else u[o + 4:]))
            if ln < 4: break
            o += ln
        return out
    return []


def frag_seq(t, b):
    """(own seq, sample seq) of a fragment datagram"""
    if len(b) < 12: return None
    if t in (8, 11): s = struct.unpack("<I", b[4:8])[0]; return s, s
    if t in (9, 12): s = struct.unpack("<I", b[4:8])[0]; fi = b[8] if t == 9 else struct.unpack("<H", b[8:10])[0]; return s, s - fi
    if t in (14, 15) and len(b) >= 20:
        s = struct.unpack("<I", b[4:8])[0]; fi = b[16] if t == 14 else struct.unpack("<H", b[16:18])[0]; return s + fi, s
    if t == 2 and len(b) >= 8: s = struct.unpack("<I", b[4:8])[0]; return s, s
    return None


def analyse(base, nworst=3):
    orig = {}; rep = {}; acks = []; hbs = []; samp_of = {}
    for t, src, u in frames(base + ".cli.pcap"):
        for full, typ, b in subs(u):
            if src == W_IP and typ in FRAG:  # fragments only: the writer's DATA (discovery, small) has its own seq space
                fs = frag_seq(typ, b)
                if not fs: continue
                own, smp = fs
                if typ in (14, 15):
                    rc = struct.unpack("<H", b[18:20])[0] if typ == 15 else b[18]
                    owns = range(own, own + max(1, rc))
                else: owns = [own]
                for o in owns:
                    samp_of.setdefault(o, smp)
                    if not full: orig.setdefault(o, t)
                    else: rep.setdefault(o, []).append(t)
            elif src == W_IP and typ == 6: hbs.append(t)
            elif src == R_IP and typ == 3 and len(b) >= 20:
                seq = struct.unpack("<I", b[12:16])[0]; nw = struct.unpack("<H", b[16:18])[0]; miss = []
                for wi in range(nw):
                    if len(b) < 20 + 8 * (wi + 1): break
                    w = struct.unpack("<Q", b[20 + 8 * wi:28 + 8 * wi])[0]
                    miss += [seq + 64 * wi + j for j in range(64) if w >> j & 1]
                acks.append((t, seq, set(miss)))
    got = set()
    try:
        for t, src, u in frames(base + ".srv.pcap"):
            if src != W_IP: continue
            for full, typ, b in subs(u):
                if full and typ in FRAG:
                    fs = frag_seq(typ, b)
                    if fs: got.add((fs[0], round(t, 3)))
    except OSError: pass
    got_seq = {}
    for s, t in got: got_seq.setdefault(s, []).append(t)
    if not orig: return None
    smin, smax = min(orig), max(orig)
    otimes = sorted(orig.items())
    lost = [s for s in range(smin, smax + 1) if s not in orig and s in samp_of]
    import bisect
    oseqs = [q for q, _ in otimes]; otl = [t for _, t in otimes]
    asked = {}
    for t, cum, miss in acks:
        for q in miss: asked.setdefault(q, []).append(t)
    per = []
    for s in lost:
        i = bisect.bisect_right(oseqs, s)
        if i >= len(oseqs): continue
        nxt = otl[i]
        nack = next((t for t in asked.get(s, []) if t >= nxt - 0.001), None)
        reps = sorted(rep.get(s, []))
        r1 = next((t for t in reps if nack is None or t >= nack - 0.0005), reps[0] if reps else None)
        gs = got_seq.get(s, []); rlost = sum(1 for t in reps if not any(abs(a - t) < 0.2 for a in gs))
        asks = sum(1 for t in asked.get(s, []) if t >= nxt - 0.001 and (r1 is None or t <= r1))
        per.append({"asks": asks, "r1": r1, "nackt": nack, "seq": s, "smp": samp_of[s], "t_loss": nxt, "nack": None if nack is None else nack - nxt,
                    "rep": None if (nack is None or r1 is None) else r1 - nack, "rounds": len(reps), "rep_lost": rlost,
                    "done": (reps[-1] - nxt) if reps else None})
    # sample order -> LAT index
    smps = sorted({samp_of[s] for s in orig if samp_of.get(s) == s or True})
    first_of = sorted({v for v in samp_of.values()})
    idx_of = {sm: i for i, sm in enumerate(first_of)}
    r = S.run(base); lat = r["lat_by_idx"]
    worst = sorted(lat.items(), key=lambda kv: -kv[1][1])[:nworst]
    out = {"acks": len(acks), "hbs": len(hbs), "lost": len(per), "lost_units": per, "worst": []}
    ai = [b - a for a, b in zip([a[0] for a in acks], [a[0] for a in acks][1:])]
    hi = [b - a for a, b in zip(hbs, hbs[1:])]
    out["ack_gap_ms"] = st.median(ai) * 1000 if ai else None; out["hb_gap_ms"] = st.median(hi) * 1000 if hi else None
    for i, (sent, l) in worst:
        sm = next((k for k, v in idx_of.items() if v == i), None)
        units = [p for p in per if p["smp"] == sm]
        out["worst"].append({"idx": i, "lat": l, "lost": len(units),
                             "nack_ms": [round(p["nack"] * 1000) for p in units if p["nack"] is not None],
                             "rep_ms": [round(p["rep"] * 1000) for p in units if p["rep"] is not None],
                             "asks": [p["asks"] for p in units][:12],
                             "rounds": max([p["rounds"] for p in units], default=0),
                             "rep_lost": sum(p["rep_lost"] for p in units),
                             "done_ms": max([round(p["done"] * 1000) for p in units if p["done"] is not None], default=None)})
    return out


if __name__ == "__main__":
    o = analyse(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 3)
    if not o: print("no data"); sys.exit()
    print(f"acknacks {o['acks']} (median gap {S.f(o['ack_gap_ms'], 1)} ms), writer heartbeats {o['hbs']} (median gap {S.f(o['hb_gap_ms'], 1)} ms), lost units {o['lost']}")
    for w in o["worst"]:
        print(f"  sample {w['idx']}: {w['lat']:,.0f} ms; lost units {w['lost']}; loss->NACK ms {w['nack_ms'][:12]}; NACK->repair ms {w['rep_ms'][:12]}; NACKs before repair {w['asks']}; max repair rounds {w['rounds']}; repairs lost {w['rep_lost']}; last repair at +{w['done_ms']} ms after loss")
