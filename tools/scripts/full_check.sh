#!/usr/bin/env bash
# The whole local check before a pull request, with independent stages run side by side.
#
# Usage: tools/scripts/full_check.sh <godot-binary> [jobs]
#   jobs    sizes the builds' and test suites' parallelism (default: all threads). It is a hint, not a
#           cap: the stages of each step still run side by side, so the machine stays busy beyond it.
#   PYTHON  interpreter for the content and generator checks (default python3); it needs numpy and
#           Pillow for gen_textures (apt python3-numpy python3-pil, or a venv from tools/requirements.txt)
#
# Stages, in three steps:
#   1. Configure, then build the release, asan and fuzz presets at the same time.
#   2. At the same time, each server on its own ports:
#        unit tests (release and ASan, both in parallel, at low priority), the balance and progression simulators, the robot player's first levels,
#        the live bot test (release and ASan), the smoke test (ASan), the content, protocol and generator
#        checks, clang-tidy, and one Godot lane: import, zone export check, client tests, Windows export, client e2e.
#   3. The load test alone, so nothing else skews its tick times.
# The fuzz targets are built but not run (CI runs them for two minutes each).
#
# Prints one line per stage with its time and result, and exits 1 if any stage failed.
# Logs stay in the printed directory.
set -u
GODOT=${1:?usage: tools/scripts/full_check.sh <godot-binary> [jobs]}
JOBS=${2:-$(nproc)}
PY=${PYTHON:-python3}
# A relative Godot path is the caller's, so resolve it before moving to the repository root.
case $GODOT in /*) ;; *) GODOT="$PWD/$GODOT" ;; esac
cd "$(dirname "$0")/../.." || exit 1
[ -x "$GODOT" ] || { echo "not an executable: $GODOT"; exit 1; }
"$PY" -c 'import numpy, PIL' 2>/dev/null \
  || { echo "$PY lacks numpy or Pillow (gen_textures needs them); set PYTHON to one that has them"; exit 1; }

LOGS=$(mktemp -d -t full_check.XXXXXX)
START=$(date +%s)
third=$(( JOBS / 3 > 1 ? JOBS / 3 : 1 ))
failed=0

# Runs one stage in the background: its output goes to <name>.log, its exit code and seconds to <name>.rc.
stage() {
  local name=$1; shift
  (
    s=$(date +%s)
    "$@" > "$LOGS/$name.log" 2>&1
    echo "$? $(( $(date +%s) - s ))" > "$LOGS/$name.rc"
  ) &
}

# Prints a stage's result line (with its summary lines from the log) and records a failure.
report() {
  local name=$1 pattern=$2 rc sec
  if [ -f "$LOGS/$name.rc" ]; then read -r rc sec < "$LOGS/$name.rc"; else rc=1; sec=0; fi
  local mark=ok; [ "$rc" = 0 ] || { mark=FAILED; failed=1; }
  printf '%-15s %-6s %4ss  %s\n' "$name" "$mark" "$sec" \
    "$(grep -hE "$pattern" "$LOGS/$name.log" 2>/dev/null | tr '\n' ' ' | cut -c1-200)"
}

content_checks() {
  "$PY" tools/gen_protocol.py --check || return 1
  "$PY" tools/validate_content.py || return 1
  "$PY" tools/validate_content.py --self-test || return 1
  "$PY" tools/sync_client_content.py --check || return 1
  local g rc=0
  # The generators CI checks (gen_spells has no --check: it only writes).
  for g in gen_models gen_beast_clips gen_folk armor_fit gen_looks gen_classes gen_items gen_crafts gen_mobs world_props gen_world gen_quests gen_events gen_delves gen_halls gen_homes \
           gen_sounds gen_icons gen_textures gen_fx gen_font gen_ui; do
    "$PY" "tools/$g.py" --check > /dev/null || { echo "STALE: $g"; rc=1; }
  done
  return $rc
}

# As in CI, with whichever clang-tidy there is (a newer one may ask for more than CI's).
tidy() {
  command -v run-clang-tidy > /dev/null || { echo "no clang-tidy here: left to CI"; return 0; }
  nice -n 10 run-clang-tidy -p build/fuzz -quiet -j "$third" 'server/src|tools/bot|tools/balance_sim|tools/playthrough' && echo "clang-tidy ok"
}

simulators() {
  local sim=build/release/tools/balance_sim/emberfall-balance-sim
  "$sim" --fights 8 > /dev/null || { echo "FAIL: balance simulator"; return 1; }
  "$sim" --progression --step 3 --fights 4 --factor 1.4 --strict > /dev/null || { echo "FAIL: progression simulator"; return 1; }
  "$sim" --bosses --fights 8 --strict > /dev/null || { echo "FAIL: boss simulator"; return 1; }
  # A few at a time, and after the others: the live tests beside it need their share of the machine.
  nice -n 10 build/release/tools/playthrough/emberfall-playthrough --road --to 10 --hours 4 --jobs "$(( third / 2 > 1 ? third / 2 : 1 ))" --strict || { echo "FAIL: robot player"; return 1; }
  echo "simulators passed"
}

godot_lane() {
  "$GODOT" --headless --path client --import > "$LOGS/godot_import.log" 2>&1 \
    || { echo "FAIL: Godot import (see $LOGS/godot_import.log)"; return 1; }
  "$GODOT" --headless --path client --script res://tools/export_zones.gd -- --check || return 1
  "$GODOT" --headless --path client --script res://tests/test_runner.gd || return 1
  mkdir -p client/build
  "$GODOT" --headless --path client --export-release "Windows Desktop" build/EmberfallClient.exe > /dev/null 2>&1 \
    && [ -s client/build/EmberfallClient.exe ] || { echo "FAIL: Windows export"; return 1; }
  echo "Windows export ok"
  bash tools/scripts/client_e2e.sh "$GODOT" build/release 17877
}

echo "logs: $LOGS"

# 1. Builds.
for p in release asan fuzz; do
  cmake --preset "$p" > "$LOGS/configure_$p.log" 2>&1 || { echo "configure $p FAILED (see $LOGS/configure_$p.log)"; exit 1; }
done
for p in release asan fuzz; do stage "build_$p" cmake --build --preset "$p" -j "$third"; done
wait
for p in release asan fuzz; do report "build_$p" 'warning|error'; done
[ $failed = 0 ] || { echo "a build failed; stopping"; exit 1; }

# 2. Everything that does not need a quiet machine.
# The unit tests are batch work: low priority and a third of the threads, so the servers, bots and Godot
# clients beside them (whose checks run in real time) are not starved, on a machine that may be busy anyway.
stage unit_release nice -n 10 ctest --preset release -j "$third"
stage unit_asan    nice -n 10 ctest --preset asan -j "$third"
stage simulators   simulators
stage live_release bash tools/scripts/live_test.sh build/release 17777
stage live_asan    bash tools/scripts/live_test.sh build/asan 17787
stage smoke_asan   env SMOKE_SKIP_BUILD=1 bash tools/scripts/smoke_test.sh asan 27797  # (below 32768: above it the system may have lent the port to anybody)
stage tidy         tidy
stage content      content_checks
stage godot        godot_lane
wait
report unit_release 'tests passed|Failed'
report unit_asan    'tests passed|Failed'
report simulators   'passed|FAIL'
report live_release 'LIVE TEST|^FAIL'
report live_asan    'LIVE TEST|^FAIL'
report smoke_asan   'SMOKE TEST|^FAIL'
report tidy         'warning: |error: |clang-tidy'
report content      'content OK|every one caught|STALE|FAIL'
report godot        'client tests|Windows export|CLIENT E2E|^FAIL'

# 3. The load test, alone.
stage load bash tools/scripts/load_test.sh build/release 100 60 27777
wait
report load 'LOAD TEST|p99|^FAIL'

echo "total $(( $(date +%s) - START ))s; $([ $failed = 0 ] && echo 'ALL PASSED' || echo 'SOMETHING FAILED')"
exit $failed
