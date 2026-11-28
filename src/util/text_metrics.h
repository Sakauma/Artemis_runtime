// Text size conversion.
//
// The original engine maps [font size=..] onto a Windows GDI lfHeight, i.e. a
// character (em) height in pixels. This rasteriser instead feeds stb_truetype a
// scale derived from the face's ascender-to-descender span, which for CJK faces
// is bigger than one em (1448/1000 upem for the font this title uses), so the
// same tag renders a smaller em. Keeping the conversion in one place makes the
// relationship testable and lets a single factor be calibrated against the
// original build (ARTC_TEXT_SCALE).
#ifndef ARTC_TEXT_METRICS_H
#define ARTC_TEXT_METRICS_H

namespace artc {

// Em size in pixels that `size` actually renders at, given the face's span in
// font units and its units-per-em. Returns 0 for unusable metrics.
inline double EmPixelsForSize(double size, double text_scale, int span_units, int units_per_em) {
    if (span_units <= 0 || units_per_em <= 0 || size <= 0.0) return 0.0;
    return size * text_scale * static_cast<double>(units_per_em) /
           static_cast<double>(span_units);
}

// The multiplier that would make `size` equal the em size, i.e. what the factor
// has to be for the original's GDI semantics.
inline double EmToSpanRatio(int span_units, int units_per_em) {
    if (span_units <= 0 || units_per_em <= 0) return 1.0;
    return static_cast<double>(span_units) / static_cast<double>(units_per_em);
}

} // namespace artc

#endif // ARTC_TEXT_METRICS_H
