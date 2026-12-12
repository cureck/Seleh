#!/bin/bash
# Runs one Selah self-test: opens a copy of a show in the given build and plays
# a script of taps and checks against it (see selah-tests/README.md).
#   usage: run-test.sh <path to qlcplus5> <show.qxw> <script.json> [Selah options, for example -k]
#   KEEP=1 keeps the work folder (log, pictures) and prints where it is.
#   NO_RIGCHECK=1 opens the show without its "<show>.rigcheck.json".
#   RIG_AS=<name> gives the rig check questions another name than the show's.
#   UPDATES="a.json b.json" puts show updates next to the show.
#   AUTOSAVE=1 leaves an autosave copy next to the show; REUSE=<folder> opens what an earlier run left.
#   NO_STAGEMAP=1 opens the show without its "<show>.stagemap.json"; MAP_OPEN=1 marks that map as open to everyone.
set -u
BIN="$1"; SHOW="$2"; SCRIPT="$(cd "$(dirname "$3")" && pwd)/$(basename "$3")"; shift 3
# REUSE=<folder> runs in that folder and leaves it behind. A second run with the same
# folder opens the show as the first run left it
if [ -n "${REUSE:-}" ]; then
    WORK="$REUSE"; KEEP=1; mkdir -p "$WORK"
else
    WORK="$(mktemp -d)"
fi
if [ ! -f "$WORK/show.qxw" ]; then
    cp "$(dirname "$SHOW")"/*.qxf "$WORK"/ 2>/dev/null
    cp "$SHOW" "$WORK/show.qxw"
fi
# the show's own rig check questions travel with it (NO_RIGCHECK=1 leaves them behind)
RIG="${SHOW%.qxw}.rigcheck.json"
[ -z "${NO_RIGCHECK:-}" ] && [ -f "$RIG" ] && cp "$RIG" "$WORK/${RIG_AS:-show}.rigcheck.json"
# so does its stage map (NO_STAGEMAP=1 leaves it behind; MAP_OPEN=1 opens it to everyone in the service screen)
MAP="${SHOW%.qxw}.stagemap.json"
[ -z "${NO_STAGEMAP:-}" ] && [ -f "$MAP" ] && cp "$MAP" "$WORK/show.stagemap.json"
GUIDES="${SHOW%.qxw}.guides.json"
[ -f "$GUIDES" ] && cp "$GUIDES" "$WORK/show.guides.json"
[ -n "${MAP_OPEN:-}" ] && [ -f "$WORK/show.stagemap.json" ] && sed -i 's/"open": false/"open": true/' "$WORK/show.stagemap.json"
# show updates to put next to the show: UPDATES="a.json b.json" become show.update-1.json, show.update-2.json
N=0
for U in ${UPDATES:-}; do N=$((N+1)); cp "$U" "$WORK/show.update-$N.json"; done
# AUTOSAVE=1 leaves an autosave copy next to the show, newer than the show, as a session
# that did not end properly would. In the copy the key "Altar wash" is called "Recovered key"
if [ -n "${AUTOSAVE:-}" ]; then
    sed 's/Caption="Altar wash"/Caption="Recovered key"/' "$WORK/show.qxw" > "$WORK/show.autosave.qxw"
    touch -d '1 hour ago' "$WORK/show.qxw"
fi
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
