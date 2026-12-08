#!/usr/bin/env bash
# Local twonder test on macOS (no systemd, nothing installed).
#
# What it does:
#   1. starts jackd with BlackHole 64ch as output device (32 ch, 48 kHz) and
#      stops it again on exit; an already running JACK server is reused instead
#   2. starts twonder with the configs in this folder, OSC on localhost:44444
#   3. plays "controller": sends maxNoSources=1, a render polygon, activates
#      source 0 and sets its position (twonder waits for this before it
#      registers its JACK ports)
#   4. connects  pure_data:output_1 -> twonder:input1
#                twonder:speaker1..32 -> system:playback_1..32
#      (starts Pd with test_tone.pd if no pure_data client is running)
#
# Record the result in any CoreAudio app from the "BlackHole 64ch" input
# (set it to the same sample rate, 48 kHz by default).
#
# Usage:  ./run_test.sh            Ctrl-C stops everything this script started
# Env overrides: TWONDER_BIN, PD_BIN, PD_PATCH, OUT_PREFIX, SRC_X, SRC_Y,
#                JACK_DEVICE, JACK_RATE, JACK_PERIOD
#
# Move the source afterwards, e.g.:
#   oscsend localhost 44444 /WONDER/source/position iff 0 1.0 3.0

set -u

HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../../.." && pwd)"

TWONDER_BIN="${TWONDER_BIN:-$REPO/build/twonder}"
PD_BIN="${PD_BIN:-/Applications/Pd-0.54-0.app/Contents/Resources/bin/pd}"
PD_PATCH="${PD_PATCH:-$HERE/test_tone.pd}"
OUT_PREFIX="${OUT_PREFIX:-system:playback_}"
PORT=44444
NUM_SPEAKERS=32
SRC_X="${SRC_X:-0.0}"   # default: 1 m behind the front row -> normal point source
SRC_Y="${SRC_Y:-3.0}"
JACK_DEVICE="${JACK_DEVICE:-BlackHole64ch_UID}"   # CoreAudio UID, list with: jackd -d coreaudio -l
JACK_RATE="${JACK_RATE:-48000}"
JACK_PERIOD="${JACK_PERIOD:-512}"

die() { echo "error: $*" >&2; exit 1; }

for tool in jack_lsp jack_connect oscsend; do
    command -v "$tool" >/dev/null || die "'$tool' not found in PATH"
done
[ -x "$TWONDER_BIN" ] || die "twonder binary not found at $TWONDER_BIN (build with: cmake --build $REPO/build)"

JACKD_PID=""
TWONDER_PID=""
PD_PID=""
cleanup() {
    [ -n "$PD_PID" ] && kill "$PD_PID" 2>/dev/null
    [ -n "$TWONDER_PID" ] && kill "$TWONDER_PID" 2>/dev/null
    [ -n "$PD_PID$TWONDER_PID" ] && wait $PD_PID $TWONDER_PID 2>/dev/null
    if [ -n "$JACKD_PID" ]; then
        echo "Stopping jackd."
        kill "$JACKD_PID" 2>/dev/null
        wait "$JACKD_PID" 2>/dev/null
    fi
}
trap cleanup EXIT
trap 'exit 130' INT TERM

# 1. JACK: reuse a running server, otherwise start one on BlackHole (stopped on exit)
if jack_lsp >/dev/null 2>&1; then
    echo "Using already running JACK server (it is left running on exit)."
else
    command -v jackd >/dev/null || die "'jackd' not found in PATH (brew install jack)"
    JACKD_LOG="${TMPDIR:-/tmp}/twonder-mac-test-jackd.log"
    echo "Starting jackd on $JACK_DEVICE ($NUM_SPEAKERS ch, $JACK_RATE Hz, $JACK_PERIOD frames), log: $JACKD_LOG"
    jackd -d coreaudio -P "$JACK_DEVICE" -o "$NUM_SPEAKERS" -r "$JACK_RATE" -p "$JACK_PERIOD" \
        >"$JACKD_LOG" 2>&1 &
    JACKD_PID=$!
    for _ in $(seq 1 20); do
        kill -0 "$JACKD_PID" 2>/dev/null || { JACKD_PID=""; tail -20 "$JACKD_LOG" >&2; die "jackd exited"; }
        jack_lsp >/dev/null 2>&1 && break
        sleep 0.5
    done
    jack_lsp >/dev/null 2>&1 || { tail -20 "$JACKD_LOG" >&2; die "jackd did not come up"; }
fi

jack_lsp | grep -q '^twonder:' && die "a JACK client 'twonder' already exists, stop it first"

# 2. start twonder. -d points the DTD lookup at the repo's dtd/ folder (nothing installed).
CWONDER_IP=127.0.0.1 "$TWONDER_BIN" \
    -c "$HERE/twonder_config.xml" \
    -s "$HERE/twonder_speakerarray.xml" \
    -d "$REPO/dtd" \
    -j twonder \
    -o "$PORT" \
    --verbose &
TWONDER_PID=$!

# 3. act as controller until twonder's JACK ports show up
#    render polygon = the area between the two rows (sources inside are focused)
echo "Waiting for twonder to register with JACK ..."
for _ in $(seq 1 40); do
    kill -0 "$TWONDER_PID" 2>/dev/null || die "twonder exited, see output above"
    oscsend localhost "$PORT" /WONDER/global/renderpolygon siffffffffffff \
        mac-test 4  -1.6 -2.0 0.0   1.6 -2.0 0.0   1.6 2.0 0.0   -1.6 2.0 0.0
    oscsend localhost "$PORT" /WONDER/global/maxNoSources i 1
    jack_lsp | grep -q '^twonder:input1$' && break
    sleep 0.5
done
jack_lsp | grep -q '^twonder:input1$' || die "twonder did not register its JACK ports"

oscsend localhost "$PORT" /WONDER/source/activate i 0
oscsend localhost "$PORT" /WONDER/source/position iff 0 "$SRC_X" "$SRC_Y"
echo "Source 0 active at x=$SRC_X y=$SRC_Y"

# 4a. input: Pure Data
if ! jack_lsp | grep -q '^pure_data:output_1$'; then
    [ -x "$PD_BIN" ] || die "no pure_data JACK client and Pd not found at $PD_BIN"
    echo "Starting Pd with $PD_PATCH"
    "$PD_BIN" -jack -jackname pure_data -nojackconnect -inchannels 0 -outchannels 1 \
        "$PD_PATCH" &
    PD_PID=$!
    for _ in $(seq 1 20); do
        jack_lsp | grep -q '^pure_data:output_1$' && break
        sleep 0.5
    done
fi
jack_connect pure_data:output_1 twonder:input1 \
    && echo "connected pure_data:output_1 -> twonder:input1" \
    || echo "warning: could not connect pure_data:output_1 -> twonder:input1" >&2

# 4b. outputs
for i in $(seq 1 "$NUM_SPEAKERS"); do
    jack_connect "twonder:speaker$i" "${OUT_PREFIX}$i" \
        || echo "warning: could not connect twonder:speaker$i -> ${OUT_PREFIX}$i" >&2
done
echo "connected twonder:speaker1..$NUM_SPEAKERS -> ${OUT_PREFIX}1..$NUM_SPEAKERS"

echo "Running. Ctrl-C to stop."
wait "$TWONDER_PID"
