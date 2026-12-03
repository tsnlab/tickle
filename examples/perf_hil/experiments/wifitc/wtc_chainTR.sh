#!/usr/bin/env bash
# shellcheck disable=SC2086
# Packet-train benchmark on the netem rig (DESIGN 28.5): new arms tickle-ad (AUTO fragmentation) and tickle-ad-fmtu (forced MTU, trains from the first sample), built from ab/algo-impl;
# a new fixed arm at 95 % of each varying schedule's time-weighted mean rate (the N patterns' fixed arm exists); 15 workloads x 2 payloads x 3 runs. The baselines (ADAPTIVE 448b685f,
# fixed 95 %, CycloneDDS, Fast DDS) are the earlier runs on the same shaper (netem, TickLE arms with TT_UDP_OFFLOAD=0), schedules and seeds. Order = priority (rate step, N1-N4, P7, S1, M2, then the rest).
# Usage: OUT_BASE=<dir> ./wtc_chainTR.sh [workloads]
set -u
S=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
B=${OUT_BASE:?OUT_BASE}
WL=${*:-"RS N1 N2 N3 N4 P7 S1 M2 P3 P4 P5a P5b P6 M1 S2"}
export CELLS=rel_large COPIES=A ROUNDS=3 FIRST_ROUND=1 LARGE_BIN=large_trace
fixedk() { python3 - "$1" "$2" <<'PY'
import sys
steps=[tuple(map(float,s.split(":"))) for s in sys.argv[1].split()]; dur=float(sys.argv[2]); tot=0
for i,(t,r) in enumerate(steps):
    e=steps[i+1][0] if i+1<len(steps) else dur
    tot+=r*(e-t)
print(int(0.95*tot/dur*1000))
PY
}
for w in $WL; do
    unset RATE_STEP NETEM_SCHEDULE DUR_LARGE; FIX=""
    case $w in
    RS) ARM=M1; export RATE_STEP="45:4 90:30"; export DUR_LARGE=135; FIX=$(fixedk "0:30 45:4 90:30" 135) ;;
    N1 | N2 | N3 | N4) ARM=$w; export NETEM_SCHEDULE=$w; export DUR_LARGE=180 ;;
    P3 | P4 | P5a | P5b | P6 | P7) ARM=M1; read -r dur steps < <(python3 "$S/wtc_schedules.py" "$w"); export RATE_STEP="$steps" DUR_LARGE=$dur; FIX=$(fixedk "$steps" "$dur") ;;
    S1 | S2 | M1 | M2) ARM=$w; export DUR_LARGE=60 ;;
    esac
    FW="tickle-ad tickle-ad-fmtu"; [ -n "$FIX" ] && [ -z "${NO_FIXED:-}" ] && FW="$FW tickle-k$FIX" # NO_FIXED=1: the new arms only (the fixed arm is reused)
    [ -n "${EXTRA_FW:-}" ] && FW="$FW $EXTRA_FW" # e.g. EXTRA_FW="cyclonedds fastdds": re-measure the DDS baselines in the same session
    echo "$w arm profile $ARM dur ${DUR_LARGE}s arms: $FW"
    for sz in 1048576:rl1m 131072:rl128k; do
        # S1 / S2: always capture pcaps, so start-up tails can be diagnosed (coordinator 2026-12-03)
        case $w in S1 | S2) pc=1 ;; *) pc=${PCAP:-0} ;; esac
        PCAP=$pc FWS="$FW" ARMS=$ARM OUT=$B/$w/${sz##*:} LARGE_SZ=${sz%%:*} "$S/wtc_run.sh"
    done
    echo "WORKLOAD_DONE $w $(date +%H:%M)"
done
echo TR_DONE
