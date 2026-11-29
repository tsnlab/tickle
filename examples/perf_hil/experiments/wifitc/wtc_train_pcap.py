#!/usr/bin/env python3
"""Train spacing in one PCAP=1 run: sender side before the shaper (<run>.cli.pcap on wtcgc) and receiver side after it (<run>.srv.pcap on wtcgs).
For each large sample: the burst of data packets that starts it (gaps under 1 ms), its size and first-to-last span at both ends."""
import struct,sys
def read(p):
    d=open(p,"rb").read(); magic=struct.unpack("<I",d[:4])[0]; nano = magic==0xa1b23c4d; off=24; out=[]
    while off+16<=len(d):
        s,u,cl,ln=struct.unpack("<IIII",d[off:off+16]); out.append((s*1e6+(u/1000 if nano else u),ln)); off+=16+cl
    return out
def bursts(pk,gap_us):
    big=[t for t,l in pk if l>=1400]; out=[]; cur=[]
    for t in big:
        if cur and t-cur[-1]>gap_us:
            out.append(cur); cur=[]
        cur.append(t)
    if cur: out.append(cur)
    return out
b=sys.argv[1]
for lab,f,g in (("sender, before the shaper",".cli.pcap",1000),("receiver, after the shaper",".srv.pcap",3000)):
    pk=read(b+f); bs=[x for x in bursts(pk,g) if len(x)>=5]
    print(f"{lab}: {len(pk)} packets, {len(bs)} bursts of 5+ data packets (gap threshold {g} us)")
    for x in bs[:8]:
        gaps=[int(x[i+1]-x[i]) for i in range(min(len(x)-1,12))]
        print(f"  burst of {len(x)}: span {int(x[-1]-x[0])} us, first gaps {gaps}")
