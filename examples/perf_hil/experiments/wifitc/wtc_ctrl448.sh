#!/usr/bin/env bash
L=$HOME/rig_results_safe/wtc_train2_20261129; C=$L/ctrl448; mkdir -p $C
st() { echo "$1 $(date +%H:%M) ${2:-}" > $C/launch.status; }
trap 'grep -q "CTRL_DONE\|CTRL_FAIL" $C/launch.status 2>/dev/null || st CTRL_FAIL "exited early"' EXIT
st CTRL_RUNNING
cd ~/tmp_build/wad/examples/perf_hil/experiments/wifitc
export CELLS=rel_large COPIES=A ROUNDS=1 FIRST_ROUND=1 LARGE_BIN=large_trace DUR_LARGE=60 WTC_PI_BIN=t1pi_bin448 FWS="tickle-ad-fmtu" LARGE_SZ=1048576
ARMS=S1 OUT=$C/S1/rl1m ./wtc_run.sh
RATE_STEP="20:4 40:30" ARMS=M1 OUT=$C/RS/rl1m ./wtc_run.sh
RATE_STEP="0:20 5:19 10:6 15:24 20:26 25:7 30:14 35:15 40:25 45:12 50:25 55:25 60:14 65:8 70:18 75:16 80:12 85:22 90:30 95:9 100:22 105:25 110:23 115:17 120:17 125:27 130:16 135:16 140:11 145:20 150:7 155:23 160:28 165:12 170:27 175:29" ARMS=M1 OUT=$C/P7/rl1m ./wtc_run.sh
n=$(find $C -name "*.done" | wc -l); [ $n -ge 3 ] && st CTRL_DONE "runs $n" || st CTRL_FAIL "runs $n"
