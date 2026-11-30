#!/usr/bin/env bash
# Deterministic acceptance A/B for the HENPRI macOS host.
#
# Runs eight fixed-clock frames (title, story, load UI, save UI, backlog,
# config UI, load-confirm result, CG gallery) and compares SHA-256 with the
# frozen values below. Any mismatch points at a behavioural/rendering
# regression; nothing here writes to the save directory.
#
# Usage:
#   tools/ab_check.sh [game-chain] [binary]
# Defaults: $HENPRI_GAME or ~/Games/HENPRI-chain, build-mac/artemis-mac.
set -euo pipefail

GAME="${1:-${HENPRI_GAME:-$HOME/Games/HENPRI-chain}}"
BIN="${2:-build-mac/artemis-mac}"
[ -d "$GAME" ] || { echo "game chain not found: $GAME" >&2; exit 2; }
[ -x "$BIN" ] || { echo "host binary not found: $BIN" >&2; exit 2; }

export ARTC_FIXED_CLOCK=1
TMP="$(mktemp -d "${TMPDIR:-/tmp}/artc-ab.XXXXXX")"
fail=0

run_case() {
    local name="$1" expect="$2" frame="$3"
    shift 3
    local out="$TMP/$name.png"
    "$BIN" "$GAME" --os windows --window 800x450 "$@" --snapshot "$out@$frame" \
        >"$TMP/$name.log" 2>&1
    local got
    got="$(shasum -a 256 "$out" | cut -d' ' -f1)"
    if [ "$got" = "$expect" ]; then
        printf 'OK   %-12s %s\n' "$name" "$got"
    else
        printf 'FAIL %-12s got %s expected %s\n' "$name" "$got" "$expect"
        fail=1
    fi
}

# Existing acceptance frames (unchanged since the B2 pacing fix).
run_case title  8749fb33796d8c01b1790dc93527b652dbfa07f463f39f818a80288e160feed9 600 \
    --frames 700
run_case story  04747fd9b871324fda0745f2faec5b487ef62a5518155f8fe14f4bfb264846ce 3150 \
    --frames 3200 --load-slot save0003.dat@2500

# UI acceptance frames. Frames/taps are the same recipes used by
# tools/ui_click_sweep.py; keep them in sync.
run_case loadui 57f61fc7942d66f65e4c83caf7fb12567739733afd1c31fa4fcc2898a92e50f0 1900 \
    --frames 2000 --tap 440,845@1700
run_case configui fc334fb4a14ec5824802450e8252f60a0cb6e6bae761aad3d67be2f75e5d395e 1900 \
    --frames 2000 --tap 1250,845@1700
run_case backlog b21889d438da60d0a8948ae20da76205d28d5f18ce8e28bf9385bd00969ba659 3500 \
    --frames 3700 --load-slot save0003.dat@2500 --key 151@3300
run_case saveui  ed45d8d2ded38813d04e47a378191791dcbf12d58058feec24bcc606cdb8b375 3500 \
    --frames 3700 --load-slot save0003.dat@2500 --calllua adv_save@3300
run_case loadyes a784a387e91912096d3dbc71da2a985fa4fff3b4df6e03bd2dd4dd27bdea3d9c 2500 \
    --frames 2700 --tap 440,845@1700 --tap 192,370@2000 --tap 699,523@2250
run_case gallery c415593fe1e03ac5e572c04f4cc4514103979c5b0df5afb91ae6a01663ecd697 2400 \
    --frames 2600 --tap 1110,845@1700 --tap 1448,216@2000

if [ "$fail" -ne 0 ]; then
    echo "acceptance failed; logs kept in $TMP" >&2
    exit 1
fi
rm -rf "$TMP"
echo "all 8 acceptance frames match"
