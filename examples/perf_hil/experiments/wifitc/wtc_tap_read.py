#!/usr/bin/env python3
"""Tap datagram counts per run (TAPSTATS=1 runs of wtc_run.sh) and, where captured (PCAP=1), the pcap cross-check and the TickLE
re-train count. Layout <dir>/<W>/<rl1m|rl128k>/rel_large/<profile>/r<n>_<arm>_A.*
- Offered frames per direction = (sent + dropped) between the tc_before and tc_after snapshots of the tap's netem; forward = the
  client's tap wtcgc (publisher -> subscriber), reverse = the server's tap wtcgs. Offered bytes = sent bytes + dropped frames x the
  mean sent frame size (tc does not count dropped bytes). Bytes are the tap's Ethernet frames (14-byte header included).
- Per delivered sample: forward frames / delivered; forward bytes / (delivered x payload size).
- pcap (cli.pcap on wtcgc; AF_PACKET sees egress after the qdisc, so it matches tc's sent frames, not offered; a TRAIN heartbeat the shaper dropped is not counted): forward frames and bytes from 10.90.0.2, and the
  HEARTBEATs with tt_HEARTBEAT_FLAG_TRAIN (bit 2), single-header datagrams ('k'/'t' marker, type 6 at byte 3, flags at body + 16)
  and multi-submessage datagrams ("KT"/"TK" magic, then submessage headers) as far as the snap length reaches.
Usage: wtc_tap_read.py <dir> [--json out.json]  -> markdown table on stdout"""
import glob, json, os, re, struct, sys

D = sys.argv[1]
JS = sys.argv[sys.argv.index("--json") + 1] if "--json" in sys.argv else None
SIZE = {"rl1m": 1048576, "rl128k": 131072}
NEAR_IP = bytes([10, 90, 0, 2])


def tc_counts(path):
    try: t = open(path).read()
    except OSError: return None
    m = re.search(r"qdisc netem.*?Sent (\d+) bytes (\d+) pkt \(dropped (\d+)", t, re.S)
    return tuple(int(x) for x in m.groups()) if m else None


def offered(base, side):
    a, b = tc_counts(f"{base}.tc_before.{side}"), tc_counts(f"{base}.tc_after.{side}")
    if not a or not b: return None
    sb, sp, dr = b[0] - a[0], b[1] - a[1], b[2] - a[2]
    mean = sb / sp if sp else 0
    return {"frames": sp + dr, "bytes": sb + dr * mean, "sent_frames": sp, "dropped": dr}


def kv(p):
    try:
        for l in open(p, errors="replace"):
            if l.startswith("RESULT"): return dict(t.split("=", 1) for t in l.replace("RESULT:", "RESULT").split() if "=" in t)
    except OSError: pass
    return {}


def pcap_scan(path):
    """forward frames, forward bytes (original length), TRAIN heartbeats; None if no pcap"""
    try: f = open(path, "rb")
    except OSError: return None
    gh = f.read(24)
    if len(gh) < 24: return None
    end = "<" if gh[:4] in (b"\xd4\xc3\xb2\xa1", b"\x4d\x3c\xb2\xa1") else ">"
    frames = byts = trains = hbs = 0
    while True:
        rh = f.read(16)
        if len(rh) < 16: break
        _, _, incl, orig = struct.unpack(end + "IIII", rh)
        pkt = f.read(incl)
        if len(pkt) < 34 or pkt[12:14] != b"\x08\x00": continue
        ihl = (pkt[14] & 15) * 4
        if pkt[26:30] != NEAR_IP: continue
        frames += 1; byts += orig
        if pkt[23] != 17: continue
        frag_off = struct.unpack(">H", pkt[20:22])[0] & 0x1FFF
        if frag_off: continue  # an IP fragment after the first: no UDP header
        p = pkt[14 + ihl + 8:]
        if len(p) < 4: continue
        if p[0] in (ord("k"), ord("t")):  # tt_SingleHeader: type at byte 3, the submessage body at byte 4
            if p[3] == 6:
                hbs += 1
                if len(p) > 4 + 16 and p[4 + 16] & 4: trains += 1
        elif p[:2] in (b"KT", b"TK"):  # tt_Header then submessages
            le = p[:2] == b"KT"; o = 4
            while o + 4 <= len(p):
                typ, _, ln = p[o], p[o + 1], struct.unpack("<H" if le else ">H", p[o + 2:o + 4])[0]
                if typ == 6:
                    hbs += 1
                    if o + 4 + 16 < len(p) and p[o + 4 + 16] & 4: trains += 1
                if ln < 4: break
                o += ln
    return {"frames": frames, "bytes": byts, "train_hb": trains, "hb": hbs}


rows = []
for done in sorted(glob.glob(f"{D}/*/*/rel_large/*/r*_A.done")):
    b = done[:-5]; parts = b.split("/"); w, size = parts[-5], parts[-4]
    arm = re.match(r"r\d+_(.+)_A$", parts[-1]).group(1)
    fwd, rev = offered(b, "cli"), offered(b, "srv")
    far = kv(b + ".far"); near = kv(b + ".near")
    dl = int(float(far.get("delivered", far.get("scored", 0)) or 0)); pub = int(float(near.get("published", 0) or 0))
    pc = pcap_scan(b + ".cli.pcap")
    rows.append({"w": w, "size": size, "arm": arm, "run": parts[-1], "delivered": dl, "published": pub, "fwd": fwd, "rev": rev, "pcap": pc})
if JS: json.dump(rows, open(JS, "w"), indent=1)

print("| workload | size | arm | delivered | fwd frames / sample | fwd bytes / payload byte | rev frames / sample | fwd dropped by the shaper | pcap fwd frames / tc sent | TRAIN heartbeats / sample |")
print("|---|---|---|---|---|---|---|---|---|---|")
for r in rows:
    dl = r["delivered"]; f = r["fwd"]; v = r["rev"]; pc = r["pcap"]
    if not f or not dl:
        print(f"| {r['w']} | {r['size']} | {r['arm']} | {dl}/{r['published']} | no counts |||||| "); continue
    pay = dl * SIZE[r["size"]]
    print(f"| {r['w']} | {r['size']} | {r['arm']} | {dl}/{r['published']} | {f['frames']/dl:,.0f} | {f['bytes']/pay:.3f} | "
          f"{(v['frames']/dl if v else 0):,.0f} | {f['dropped']:,} | {(pc['frames']/f['sent_frames'] if pc and f['sent_frames'] else float('nan')):.3f} | "
          f"{(pc['train_hb']/dl if pc else float('nan')):.2f} |")
