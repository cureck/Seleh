#!/bin/bash
# Runs the unit tests of the console widgets (qmlui/test) from a build folder
# and prints one line per test program.
#   usage: run-unit.sh <build folder>
# Exit code 0 only when every program passes. These are the upstream QLC+ unit
# tests; they are built by "cmake --build <folder> --target qmlui/test/all"
# (Ninja) and are part of a plain "make" as well, which is what the macOS job runs.
set -u
BUILD="$(cd "$1" && pwd)"
export LD_LIBRARY_PATH="$BUILD/engine/src:$BUILD/engine/audio/src:$BUILD/webaccess/src:${LD_LIBRARY_PATH:-}"
export QT_QPA_PLATFORM=offscreen LANG=C.UTF-8
FAILED=0; COUNT=0
for TEST in "$BUILD"/qmlui/test/*/*_test; do
    [ -x "$TEST" ] || continue
    COUNT=$((COUNT+1))
    NAME="$(basename "$TEST")"
    OUT="$(cd "$(dirname "$TEST")" && timeout 180 "./$NAME" 2>&1)"
    CODE=$?
    TOTALS="$(echo "$OUT" | grep "^Totals" || echo "no result")"
    if [ $CODE -ne 0 ]; then
        FAILED=1
        echo "FAIL $NAME: $TOTALS"
        echo "$OUT" | grep -A3 "^FAIL" | sed 's/^/    /'
    else
        echo "ok   $NAME: $TOTALS"
    fi
done
if [ $COUNT -eq 0 ]; then echo "NO UNIT TESTS FOUND in $BUILD/qmlui/test"; exit 1; fi
if [ $FAILED -ne 0 ]; then echo "UNIT TESTS FAILED"; exit 1; fi
echo "ALL $COUNT UNIT TEST PROGRAMS PASSED"
