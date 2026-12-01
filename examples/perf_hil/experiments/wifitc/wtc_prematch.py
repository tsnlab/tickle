"""Samples published before the reader matched (coordinator, 2026-12-01): excluded from the "0 undelivered" rule only with evidence,
and reported in their own column. A sample sent and then lost, or abandoned from the send ring, still counts as undelivered.
- TickLE: the reader's RESULT first_index = k > 0 (it never claimed samples 0..k-1) and the writer abandoned nothing
  (large_tail_abandoned = large_abandoned = 0). Where the writer tap's pcap exists, it must also show that exactly k samples never had a
  first fragment on the wire (distinct FRAG_FIRST / FRAG_FIRST_L / FRAG_RUN(_L) with frag_index 0 seq numbers from the writer =
  published - k); a pcap that contradicts this voids the exclusion.
- DDS (CycloneDDS, Fast DDS): the reader's per-sample trace (DDS_TRACE) has a leading gap 0..f-1 and every later sample up to the last
  published arrived (no gap after the first); volatile reliable readers are never sent what was published before the match. The
  96-byte capture ends before the RTPS writerSN, so no pcap check for DDS.
prematch(base, arm, published) -> (excluded count, evidence string)"""
import struct

NEAR_IP = bytes([10, 90, 0, 2])


def _kv_all(p):
    out = []
    try:
        for l in open(p, errors="replace"):
            if l.startswith("RESULT"): out.append(dict(t.split("=", 1) for t in l.replace("RESULT:", "RESULT").split() if "=" in t))
    except OSError: pass
    return out


def _first_frag_seqs(path):
    try: f = open(path, "rb")
    except OSError: return None
    gh = f.read(24)
    if len(gh) < 24: return None
    end = "<" if gh[:4] in (b"\xd4\xc3\xb2\xa1", b"\x4d\x3c\xb2\xa1") else ">"
    seqs = set()
    def body(typ, b, le):
        u32 = "<I" if le else ">I"
        if typ in (8, 11) and len(b) >= 8: seqs.add(struct.unpack(u32, b[4:8])[0])
        elif typ in (14, 15) and len(b) >= 17 and b[16] == 0: seqs.add(struct.unpack(u32, b[4:8])[0])
    while True:
        rh = f.read(16)
        if len(rh) < 16: break
        incl = struct.unpack(end + "IIII", rh)[2]; pkt = f.read(incl)
        if len(pkt) < 34 or pkt[12:14] != b"\x08\x00" or pkt[26:30] != NEAR_IP or pkt[23] != 17: continue
        if struct.unpack(">H", pkt[20:22])[0] & 0x1FFF: continue
        ihl = (pkt[14] & 15) * 4; p = pkt[14 + ihl + 8:]
        if len(p) < 4: continue
        if p[0] in (ord("k"), ord("t")): body(p[3], p[4:], p[0] == ord("k"))
        elif p[:2] in (b"KT", b"TK"):
            le = p[:2] == b"KT"; o = 4
            while o + 4 <= len(p):
                typ, ln = p[o], struct.unpack("<H" if le else ">H", p[o + 2:o + 4])[0]
                body(typ, p[o + 4:o + ln] if ln >= 4 else p[o + 4:], le)
                if ln < 4: break
                o += ln
    return seqs


def prematch(b, arm, published):
    if arm.startswith("tickle") or arm in ("AUTO", "fmtu") or "@" in arm:
        far = next((r for r in _kv_all(b + ".far") if "first_index" in r), None)
        near = next((r for r in _kv_all(b + ".near") if "large_tail_abandoned" in r), {})
        if not far: return 0, ""
        k = int(far.get("first_index", 0))
        if k <= 0: return 0, ""
        if int(near.get("large_tail_abandoned", 0)) or int(near.get("large_abandoned", 0)): return 0, "abandoned on the writer: counted"
        seqs = _first_frag_seqs(b + ".cli.pcap")
        if seqs is not None:
            if len(seqs) <= published - k: return k, f"first_index={k}, pcap: {len(seqs)} of {published} samples started on the wire"
            return 0, f"first_index={k} but the pcap shows {len(seqs)} samples started: counted"
        return k, f"first_index={k}, writer abandoned 0 (no pcap)"
    if arm in ("cyclonedds", "fastdds"):
        try: got = sorted({int(l.split()[0]) for l in open(b + ".trace.sub") if l.strip()})
        except (OSError, ValueError): return 0, ""
        if not got or got[0] <= 0: return 0, ""
        f = got[0]
        if got != list(range(f, got[-1] + 1)) or got[-1] < published - 1: return 0, f"leading gap {f} but later gaps: counted"
        return f, f"DDS trace: first received seq {f}, none missing after it"
    return 0, ""
