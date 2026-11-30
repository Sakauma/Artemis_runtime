#!/usr/bin/env bash
# End-to-end save -> reload round trip for the HENPRI macOS host.
#
# Copies the game's savedata into a temporary directory, loads save0003, opens
# the in-game save page through the framework (adv_save), writes an empty slot
# (09), then starts a fresh process and reloads that slot. "Consistent" here
# means: the checkpoint file and thumbnail are written, the reload reports a
# checkpoint restore and no Lua/event errors. Pixel-identical reload of an
# E-mote scene is not expected yet (see docs/remaining-work.md); the script
# reports the snapshot hashes for inspection instead of gating on them.
#
# Usage: tools/save_roundtrip.sh [game-chain] [binary]
set -euo pipefail

GAME="${1:-${HENPRI_GAME:-$HOME/Games/HENPRI-chain}}"
BIN="${2:-build-mac/artemis-mac}"
SAVE_SRC="$GAME/savedata"
[ -d "$SAVE_SRC" ] || SAVE_SRC="$GAME"
[ -d "$SAVE_SRC" ] || { echo "save source not found under $GAME" >&2; exit 2; }
[ -x "$BIN" ] || { echo "host binary not found: $BIN" >&2; exit 2; }

export ARTC_FIXED_CLOCK=1
TMP="$(mktemp -d "${TMPDIR:-/tmp}/artc-roundtrip.XXXXXX")"
SAVE="$TMP/savedata"
mkdir -p "$SAVE"
cp -R "$SAVE_SRC"/. "$SAVE"/

fail=0
check() { if ! grep -q "$1" "$2"; then echo "FAIL: $3" >&2; fail=1; else echo "OK:   $3"; fi; }

echo "[1/3] load save0003, save into empty slot 09"
"$BIN" "$GAME" --os windows --save-dir "$SAVE" --window 800x450 \
    --frames 4000 --load-slot save0003.dat@2500 \
    --calllua adv_save@3300 --tap 936,678@3550 >"$TMP/save.log" 2>&1
check "load: native snapshot restored via onLoad: save0003.dat" "$TMP/save.log" "source checkpoint loaded"
check "save: checkpoint save0009.dat committed" "$TMP/save.log" "slot 09 written"
[ -s "$SAVE/save0009.dat" ] || { echo "FAIL: save0009.dat missing" >&2; fail=1; }
[ -s "$SAVE/save0009.png" ] || { echo "FAIL: save0009.png thumbnail missing" >&2; fail=1; }
if grep -qE "\[ERROR\] event |\[ERROR\] lua exec:" "$TMP/save.log"; then
    echo "FAIL: errors while saving" >&2; grep -E "\[ERROR\]" "$TMP/save.log" >&2; fail=1
fi

echo "[2/3] reload save0009 in a fresh process"
"$BIN" "$GAME" --os windows --save-dir "$SAVE" --window 800x450 \
    --frames 3800 --load-slot save0009.dat@2500 \
    --snapshot "$TMP/reloaded.png@3550" >"$TMP/load.log" 2>&1
check "load: v2 checkpoint restored via onLoad: save0009.dat" "$TMP/load.log" "slot 09 restored"
[ -s "$TMP/reloaded.png" ] || { echo "FAIL: reload snapshot missing" >&2; fail=1; }
if grep -qE "\[ERROR\] event |\[ERROR\] lua exec:" "$TMP/load.log"; then
    echo "FAIL: errors while reloading" >&2; grep -E "\[ERROR\]" "$TMP/load.log" >&2; fail=1
fi

echo "[3/3] reference: reload save0003 and snapshot the same frame"
"$BIN" "$GAME" --os windows --save-dir "$SAVE" --window 800x450 \
    --frames 3800 --load-slot save0003.dat@2500 \
    --snapshot "$TMP/reference.png@3550" >"$TMP/ref.log" 2>&1
if [ -s "$TMP/reloaded.png" ] && [ -s "$TMP/reference.png" ]; then
    echo "reloaded: $(shasum -a 256 "$TMP/reloaded.png" | cut -d' ' -f1)"
    echo "reference $(shasum -a 256 "$TMP/reference.png" | cut -d' ' -f1)"
    echo "note: differs if the saved scene contains E-mote layers (known limitation)"
fi

if [ "$fail" -ne 0 ]; then
    echo "round trip FAILED; logs/artifacts kept in $TMP" >&2
    exit 1
fi
rm -rf "$TMP"
echo "save round trip OK (functional; visual reference printed above)"
