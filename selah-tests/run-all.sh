#!/bin/bash
# Runs every Selah self-test against one build and prints one line per test.
#   usage: run-all.sh <path to qlcplus5>
# Exit code 0 only when every test passes. Used by the "Selah self-tests" job
# of .github/workflows/selah.yml, which the macOS build waits for.
set -u
BIN="$1"
HERE="$(cd "$(dirname "$0")" && pwd)"
SHOW="$HERE/shows/selah-test.qxw"
FAILED=0

run() {   # run <script> [environment assignments] [-- Selah options]
    local script="$1"; shift
    local envs=() opts=()
    while [ $# -gt 0 ] && [ "$1" != "--" ]; do envs+=("$1"); shift; done
    [ $# -gt 0 ] && shift
    opts=("$@")
    local out
    out="$(env ${envs[@]+"${envs[@]}"} "$HERE/run-test.sh" "$BIN" "$SHOW" "$HERE/scripts/$script" ${opts[@]+"${opts[@]}"} 2>&1)"
    local code=$?
    echo "$out" | grep "RESULT" || echo "[selftest] RESULT FAIL $script (no result line)"
    if [ $code -ne 0 ]; then
        FAILED=1
        echo "$out" | grep -v "^\[selftest\] ok" | sed 's/^/    /'
    fi
}

run 00-smoke.json
run 01-page-pin.json
run 02-console-only.json -- -k
run 03-status-and-rig-check.json
run 04-rig-check-groups.json NO_RIGCHECK=1
run 05-show-update.json "UPDATES=$HERE/updates/add-look.json"
run 06-show-update-refused.json "UPDATES=$HERE/updates/refused.json $HERE/updates/rollback.json"
run 07-show-update-rollback.json "UPDATES=$HERE/updates/rollback.json"
run 08-show-update-console-only.json "UPDATES=$HERE/updates/add-look.json" "SELAH_BUILD_FEED=$HERE/feeds/published.json" SELAH_BUILD_TIME=1000 -- -k
run 09-show-update-sidecar.json "UPDATES=$HERE/updates/sidecar-only.json"
run 10-notice-of-a-new-build.json "SELAH_BUILD_FEED=$HERE/feeds/published.json" SELAH_BUILD_TIME=1000
run 11-no-notice-when-newest.json "SELAH_BUILD_FEED=$HERE/feeds/published.json" SELAH_BUILD_TIME=2000
run 12-rig-check-renamed-show.json RIG_AS=an-older-name
run 13-tray-and-undo.json
STORE_DIR="$(mktemp -d)"
run 14-saved-at-once.json "REUSE=$STORE_DIR" SELAH_TEST_TIMEOUT=300
run 15-saved-look-survives.json "REUSE=$STORE_DIR"
rm -rf "$STORE_DIR"
run 16-recovery-use.json AUTOSAVE=1
run 17-recovery-keep.json AUTOSAVE=1
run 18-recovery-console-only.json AUTOSAVE=1 -- -k
run 19-service-screen.json -- -k
LOCK_DIR="$(mktemp -d)"
run 20-service-setup.json "REUSE=$LOCK_DIR"
run 21-service-screen-from-the-file.json "REUSE=$LOCK_DIR" -- -k
run 22-ten-thousand-taps.json "REUSE=$LOCK_DIR" SELAH_TEST_TIMEOUT=600 -- -k
rm -rf "$LOCK_DIR"
run 23-stage-map.json
run 24-stage-map-behind-the-lock.json -- -k
run 25-stage-map-open-to-all.json MAP_OPEN=1 -- -k
run 26-stage-map-without-a-map.json NO_STAGEMAP=1
run 27-ask-what-does-this-do.json -- -k
run 28-ask-why-is-that-light-on.json
run 29-ask-show-me-how.json -- -k
run 30-practice.json SELAH_TEST_TIMEOUT=300
run 31-practice-ends-by-itself.json SELAH_PRACTICE_IDLE_MS=4000 -- -k

if [ $FAILED -ne 0 ]; then echo "SELF-TESTS FAILED"; exit 1; fi
echo "ALL SELF-TESTS PASSED"
