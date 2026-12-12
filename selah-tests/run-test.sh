#!/bin/bash
# Runs one Selah self-test: opens a copy of a show in the given build and plays
# a script of taps and checks against it (see selah-tests/README.md).
#   usage: run-test.sh <path to qlcplus5> <show.qxw> <script.json> [Selah options, for example -k]
#   KEEP=1 keeps the work folder (log, pictures) and prints where it is.
#   NO_RIGCHECK=1 opens the show without its "<show>.rigcheck.json".
#   RIG_AS=<name> gives the rig check questions another name than the show's.
#   UPDATES="a.json b.json" puts show updates next to the show.
set -u
BIN="$1"; SHOW="$2"; SCRIPT="$(cd "$(dirname "$3")" && pwd)/$(basename "$3")"; shift 3
WORK="$(mktemp -d)"
cp "$(dirname "$SHOW")"/*.qxf "$WORK"/ 2>/dev/null
cp "$SHOW" "$WORK/show.qxw"
# the show's own rig check questions travel with it (NO_RIGCHECK=1 leaves them behind)
RIG="${SHOW%.qxw}.rigcheck.json"
[ -z "${NO_RIGCHECK:-}" ] && [ -f "$RIG" ] && cp "$RIG" "$WORK/${RIG_AS:-show}.rigcheck.json"
# show updates to put next to the show: UPDATES="a.json b.json" become show.update-1.json, show.update-2.json
N=0
for U in ${UPDATES:-}; do N=$((N+1)); cp "$U" "$WORK/show.update-$N.json"; done
export HOME="$WORK/home"; mkdir -p "$HOME"
BDIR="$(cd "$(dirname "$BIN")/.." && pwd)"
export LD_LIBRARY_PATH="$BDIR/engine/src:$BDIR/webaccess/src:$BDIR/engine/audio/src:${LD_LIBRARY_PATH:-}"
export LIBGL_ALWAYS_SOFTWARE=1 QT_QPA_PLATFORM=xcb LANG=C.UTF-8
cd "$WORK"
timeout "${SELAH_TEST_TIMEOUT:-240}" xvfb-run -a -s "-screen 0 ${GEOM:-1920x1080x24} -dpi 92 -nolisten tcp" \
    "$BIN" -m -f "$@" --selftest "$SCRIPT" "$WORK/show.qxw" > "$WORK/app.log" 2>&1
CODE=$?
grep "^\[selftest\]" "$WORK/app.log"
if [ $CODE -ne 0 ]; then
    echo "exit code $CODE ($( [ $CODE -eq 124 ] && echo "timed out" || echo "failed or crashed" ))"
    grep -v "^\[selftest\]" "$WORK/app.log" | tail -15
fi
if [ -n "${KEEP:-}" ]; then echo "kept: $WORK"; else rm -rf "$WORK"; fi
exit $CODE
