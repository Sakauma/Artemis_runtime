#!/usr/bin/env bash
# Text-size calibration helper.
#
# The original engine maps [font size=..] onto a Windows GDI lfHeight (a
# character height in pixels). This engine derives its glyph scale from the
# face's ascender-to-descender span instead, so the same tag renders a smaller
# em. ARTC_TEXT_SCALE bridges the two; this script renders the same frame at
# several factors so one can be picked against the original build's pixels.
#
# usage: tools/text-calibration.sh <data-dir> <save.dat> [frame] [scale...]
#   e.g. tools/text-calibration.sh ~/Games/HENPRI-chain save0003.dat 2900
#
# Output: one snapshot per factor under $OUT (default /tmp/artc-calib) plus the
# measured em size from the layout trace, and a contact sheet when python3 with
# Pillow is available.

set -euo pipefail

DATA_DIR=${1:?usage: text-calibration.sh <data-dir> <save.dat> [frame] [scale...]}
SAVE=${2:?missing save name (relative to the save directory)}
FRAME=${3:-2900}
shift 3 || true
SCALES=("$@")
if [ ${#SCALES[@]} -eq 0 ]; then SCALES=(1.0 1.09 1.45); fi

ROOT=$(cd "$(dirname "$0")/.." && pwd)
BIN=${ARTC_BIN:-$ROOT/build-mac/artemis-mac}
OUT=${OUT:-/tmp/artc-calib}
mkdir -p "$OUT"

if [ ! -x "$BIN" ]; then
    echo "text-calibration: $BIN not found; build the macOS host first or set ARTC_BIN" >&2
    exit 1
fi

# Load the save a bit before the sample frame so the scene has settled.
LOAD_AT=$((FRAME > 600 ? FRAME - 600 : 1))

for s in "${SCALES[@]}"; do
    shot="$OUT/scale-$s.png"
    log="$OUT/scale-$s.log"
    ARTC_TEXT_SCALE="$s" ARTC_FIXED_CLOCK=1 ARTC_LAYER_TRACE=1 \
        "$BIN" "$DATA_DIR" --os windows --frames $((FRAME + 50)) \
        --load-slot "${SAVE}@${LOAD_AT}" --snapshot "${shot}@${FRAME}" >"$log" 2>&1 || true
    em=$(grep -o 'em_px=[0-9.]*' "$log" | head -1 | cut -d= -f2)
    printf 'scale=%-5s em_px=%s  -> %s\n' "$s" "${em:-?}" "$shot"
done

# Contact sheet (optional).
PYTHON=${ARTC_PYTHON:-python3}
if command -v "$PYTHON" >/dev/null 2>&1 && "$PYTHON" -c 'import PIL' >/dev/null 2>&1; then
    "$PYTHON" - "$OUT" "$FRAME" "${SCALES[@]}" <<'PYX'
import sys, os
from PIL import Image, ImageDraw
out, frame, scales = sys.argv[1], sys.argv[2], sys.argv[3:]
imgs = [(s, os.path.join(out, f"scale-{s}.png")) for s in scales]
imgs = [(s, p) for s, p in imgs if os.path.exists(p)]
if not imgs:
    raise SystemExit(0)
w, h = Image.open(imgs[0][1]).size
crop_h = int(h * 0.34)
sheet = Image.new("RGB", (w, crop_h * len(imgs) + 8), (16, 16, 16))
d = ImageDraw.Draw(sheet)
for i, (s, p) in enumerate(imgs):
    crop = Image.open(p).convert("RGB").crop((0, h - crop_h, w, h))
    sheet.paste(crop, (0, i * crop_h))
    d.text((8, i * crop_h + 6), f"ARTC_TEXT_SCALE={s}", fill=(255, 255, 0))
path = os.path.join(out, "contact-sheet.png")
sheet.save(path)
print(f"contact sheet -> {path}  (frame {frame})")
PYX
else
    echo "no python3 with Pillow (set ARTC_PYTHON); snapshots are in $OUT"
fi
