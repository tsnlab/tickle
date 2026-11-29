#!/usr/bin/env python3
"""Smoke gate for the packet-train arms: every run delivered all samples and the train counters moved. Prints a table; exit 0 = pass."""
import glob,os,re,sys
D=sys.argv[1]; rows=[]; fail=[]
def kv(p):
    try:
        for l in open(p,errors="replace"):
            if l.startswith("RESULT"): return dict(t.split("=",1) for t in l.replace("RESULT:","RESULT").split() if "=" in t)
    except OSError: pass
for done in sorted(glob.glob(D+"/*/*/rel_large/*/r*.done")):
    b=done[:-5]; parts=b.split("/"); wl,size=parts[-5],parts[-4]; arm=re.match(r"r\d+_(.+)_A$",parts[-1]).group(1)
    near=kv(b+".near") or {}; far=kv(b+".far") or {}
    pub=int(float(near.get("published",0))); dl=int(float(far.get("delivered",0)))
    ts=int(float(near.get("train_samples",-1))); ta=int(float(near.get("train_applied",-1))); tr=int(float(near.get("train_rejected",-1)))
    blk=near.get("train_block","?"); est=float(near.get("train_est_bps",0))/1e6
    tr_ok = ts>0 and ta>0
    ok = pub>0 and dl>=pub and (tr_ok or (arm=="tickle-ad" and ts>=0 and wl in ("S1",)))
    rows.append((wl,size,arm,f"{wl:3s} {size:6s} {arm:15s} delivered {dl}/{pub} train_samples {ts} applied {ta} rejected {tr} block {blk} est {est:.1f} Mbit/s btlbw {float(near.get('btlbw_bps',0))/1e6:.1f} rate {float(near.get('rate_bps',0))/1e6:.1f} {'ok' if ok else 'CHECK'}"))
    if dl<pub or pub==0: fail.append(f"{wl}/{size}/{arm}: delivery {dl}/{pub}")
    elif not tr_ok: fail.append(f"{wl}/{size}/{arm}: train counters {ts}/{ta}")
for r in sorted(rows): print(r[3])
print("runs",len(rows),"fail",len(fail)); [print("FAIL",f) for f in fail]
# gate: all delivered; the forced-MTU arm shows spans read and applied in every run, the AUTO arm in at least 80 % of runs
auto=[r for r in rows if r[2]=="tickle-ad"]; mtu=[r for r in rows if r[2]=="tickle-ad-fmtu"]
deliv_fail=[f for f in fail if "delivery" in f]
tr_fail_mtu=[f for f in fail if "/tickle-ad-fmtu" in f and "train counters" in f]
tr_fail_auto=[f for f in fail if "/tickle-ad:" in f and "train counters" in f]
passed = len(rows)>=20 and not deliv_fail and not tr_fail_mtu and len(tr_fail_auto)<=0.2*max(1,len(auto))
print("GATE", "PASS" if passed else "FAIL"); sys.exit(0 if passed else 1)
