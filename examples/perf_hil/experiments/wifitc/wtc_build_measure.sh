#!/usr/bin/env bash
# shellcheck disable=SC2086,SC2029
# Builds the receiver-side measurement arm's binaries (TT_RATE_CONTROL=adaptive-measure, research, ab/wire-ext) into ~/<BIN_DIR> on both Pis:
# large_trace (as wtc_build_trace.sh builds it) and node_d100lg (as t1/t1_build_node.sh does), from the library of COMMIT (src/, include/) with
# THIS tree's large_sample_bench.c and wifi_link_node.c laid over it. Not a merge: ab/wire-ext rewrote the RESULT lines this tree's bench extends
# (2.3 train and burst counters), so merging it into ab/wifi-adaptive-s1 conflicts; this tree's bench prints both sets, the measurement ones under
# #ifdef tt_RATE_CONTROL_ADAPTIVE_MEASURE. Then checks that large_trace knows "adaptive-measure" and prints the measure counters.
#   wtc_build_measure.sh <commit> <bin_dir>      e.g. wtc_build_measure.sh 4cc77ab6 t1pi_bin_wire
# Take the rig lock around it (it loads rpi-1's CPUs). Every other binary of <bin_dir> is copied from ~/t1pi_bin first (BASE_BIN to change it).
# Prints MEASURE_BUILD_OK <commit> on success.
set -eu
C=${1:?commit}; D=${2:?bin dir}
S=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd); X=$(cd "$S/.." && pwd); REPO=$(cd "$S/../../../.." && pwd)
KEY=${PI_KEY:-$HOME/.ssh/tickle_ci_ed25519}; SSHO="-i $KEY -o StrictHostKeyChecking=no -o BatchMode=yes"
CLI=${CLI_SSH:-ci@10.1.1.214}; SRV=${SRV_SSH:-ci@10.1.1.213}; BASE=${BASE_BIN:-t1pi_bin}
git -C "$REPO" cat-file -e "$C^{commit}" 2>/dev/null || git -C "$REPO" fetch -q origin "${FETCH_REF:-ab/wire-ext}"
git -C "$REPO" show "$C:include/tickle/tickle.h" | grep -q tt_RATE_CONTROL_ADAPTIVE_MEASURE || { echo "$C has no tt_RATE_CONTROL_ADAPTIVE_MEASURE" >&2; exit 1; }
SRC=t1pi_src_measure
for h in "$CLI" "$SRV"; do ssh $SSHO "$h" "rm -rf ~/$D && cp -a ~/$BASE ~/$D" </dev/null; done
ssh $SSHO "$CLI" "rm -rf ~/$SRC && mkdir -p ~/$SRC" </dev/null
git -C "$REPO" archive "$C" | ssh $SSHO "$CLI" "tar -x -C ~/$SRC"
tar -C "$X" -c large_sample_bench.c wifi_link_node.c | ssh $SSHO "$CLI" "tar -x -C ~/$SRC/examples/perf_hil/experiments"
LIB="src/tickle.c src/encoding.c src/log.c src/hal_linux.c -lpthread -lm"
ssh $SSHO "$CLI" "cd ~/$SRC && cc -O2 -DNDEBUG -Wall -Dtt_RATE_TRACE -DR4_TRACE -Dtt_MAX_BUFFER_LENGTH=65507 -Dtt_LARGE_SAMPLES=1 -Dtt_SEGMENT_ENABLED=0 -Dtt_RELIABLE_STATS -Iinclude -Isrc -o ~/$D/large_trace examples/perf_hil/experiments/large_sample_bench.c $LIB" </dev/null
# node_d100lg: wifi_link_node.c with writer history depth 100, the large-samples flags (t1/t1_build_node.sh)
ssh $SSHO "$CLI" "cd ~/$SRC && sed 's/^    return qos;/    qos.history.depth = 100;\n    return qos;/' examples/perf_hil/experiments/wifi_link_node.c > /tmp/wln_d100_measure.c && ! cmp -s examples/perf_hil/experiments/wifi_link_node.c /tmp/wln_d100_measure.c && cc -O2 -DNDEBUG -Dtt_MAX_BUFFER_LENGTH=65507 -Dtt_LARGE_SAMPLES=1 -Dtt_SEGMENT_ENABLED=0 -Dtt_RELIABLE_STATS -Iinclude -Isrc -Iexamples/perf_hil/tickle/common -o ~/$D/node_d100lg /tmp/wln_d100_measure.c $LIB && rm -f /tmp/wln_d100_measure.c" </dev/null
ssh $SSHO "$CLI" "grep -q adaptive-measure ~/$D/large_trace && grep -q measure_floor_holds ~/$D/large_trace && grep -q adaptive-measure ~/$D/node_d100lg" </dev/null
ssh $SSHO "$CLI" "tar -C ~/$D -c large_trace node_d100lg" </dev/null | ssh $SSHO "$SRV" "tar -x -C ~/$D"
for h in "$CLI" "$SRV"; do ssh $SSHO "$h" "md5sum ~/$D/large_trace ~/$D/node_d100lg" </dev/null; done
echo "MEASURE_BUILD_OK $C"
