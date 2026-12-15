#pragma once
#include <algorithm>
#include <cmath>

namespace scope {
struct Rect {
    float x, y, w, h;
    bool operator==(const Rect&) const = default;
};
struct Extent { float w, h; };

// The four mirrored nine-slice brushes meet at (960,540) in the HUD canvas.
// Only their black stretch regions grow. Keep the inner edges fixed even
// when the actual viewport is smaller than the original 1920 x 1480 mask.
inline Extent extent(float width, float height, float dpi) {
    if (!(width > 0 && height > 0 && dpi > 0)) return {};
    const float w = std::ceil(width / (2 * dpi)) + 4;
    const float h = std::ceil(height / (2 * dpi)) + 4;
    if (!(w <= 65536 && h <= 65536)) return {};
    return {std::max(960.f,w), std::max(740.f,h)};
}
inline Rect quadrant(Extent size, unsigned index) {
    return {960.f - ((index & 1) ? 0.f : size.w),
            540.f - ((index & 2) ? 0.f : size.h), size.w, size.h};
}
inline bool compatible(Rect r, unsigned i) {
    return r.w >= 960 && r.h >= 740 && r == quadrant({r.w,r.h},i);
}
}
