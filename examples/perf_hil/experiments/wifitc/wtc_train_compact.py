import re,sys
s=open(sys.argv[1]).read()
blocks=re.split(r"\n### ",s)[1:]
out={}
for b in blocks:
    head=b.split("\n",1)[0]; w,size=head.split(", ")
    size=size.strip()
    rows={}
    for l in b.splitlines():
        if l.startswith("| ") and not l.startswith("| arm") :
            c=[x.strip() for x in l.strip("|").split("|")]
            if len(c)>=11: rows[c[0]]=c
    v={}
    for l in b.splitlines():
        m=re.match(r"- \*\*(\w+)\*\* vs (.*)",l)
        if m: v[m.group(1)]="".join(x.split("**")[1][0] if "**" in x else "-" for x in m.group(2).split(", "))
    out.setdefault(size,[]).append((w,rows,v,"Note" in b))
for size in ("128 KiB","1 MiB"):
    print(f"\n#### {size}: p50 ms (pooled) and verdicts\n")
    PR=any("AUTO@prev" in r for _,r,_,_ in out[size])
    print("| workload | AUTO | fmtu | 448b685f | fixed 95 % | CycloneDDS | Fast DDS |"+(" AUTO / fmtu at 86e92d39 |" if PR else "")+" AUTO vs C/F/X/448"+("/prev" if PR else "")+" | fmtu vs C/F/X/448"+("/prev" if PR else "")+" |")
    print("|---|---|---|---|---|---|---|---|---|"+("---|" if PR else ""))
    for w,r,v,note in out[size]:
        p=lambda a: r[a][3].split(" / ")[0] if a in r else "-"
        print(f"| {w} | {p('AUTO')} | {p('fmtu')} | {p('448b685f')}{' ‡' if note else ''} | {p('fixed95')} | {p('cyclonedds')} | {p('fastdds')} |"+(f" {p('AUTO@prev')} / {p('fmtu@prev')} |" if PR else "")+f" {'/'.join(v.get('AUTO',''))} | {'/'.join(v.get('fmtu',''))} |")
    print(f"\n#### {size}: undelivered, retransmissions per run, rate tracking (within +-30 % / >1.3x / <0.7x), start-up settle\n")
    print("| workload | undeliv. AUTO / fmtu / 448 | retx AUTO / fmtu / 448 / fixed"+(" / AUTO@86e / fmtu@86e" if PR else "")+" | AUTO tracking | fmtu tracking | 448 tracking | settle AUTO / fmtu / 448 |")
    print("|---|---|---|---|---|---|---|")
    for w,r,v,note in out[size]:
        g=lambda a,i: r[a][i] if a in r else "-"
        trk=lambda a: f"{g(a,7)} / {g(a,8)} / {g(a,9)}"
        st=lambda a: g(a,10).split(" / ")[-1]
        print(f"| {w} | {g('AUTO',2)} / {g('fmtu',2)} / {g('448b685f',2)} | {g('AUTO',5)} / {g('fmtu',5)} / {g('448b685f',5)} / {g('fixed95',5)}{(' / '+g('AUTO@prev',5)+' / '+g('fmtu@prev',5)) if PR else ''} | {trk('AUTO')} | {trk('fmtu')} | {trk('448b685f')} | {st('AUTO')} / {st('fmtu')} / {st('448b685f')} |")
