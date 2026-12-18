#pragma once
#include "scope.hpp"

namespace hud {
// UE 4.17 FAnchorData. With stretched anchors the last two offsets
// are distances from the far edges, not width and height.
struct Layout {
    scope::Rect offsets;
    float minX{}, minY{}, maxX{}, maxY{}, alignX{}, alignY{};
    bool operator==(const Layout&) const = default;
};
static_assert(sizeof(Layout)==40 && offsetof(Layout,minX)==16 && offsetof(Layout,alignX)==32);
constexpr Layout stockPanel{{0,0,1920,1080}};
constexpr Layout fill{{0,0,0,0},0,0,1,1};
constexpr Layout stockPrompt{{827,644,440,60}};
constexpr Layout centeredPrompt{{-133,104,440,60},.5f,.5f,.5f,.5f};
constexpr Layout upperLeft{{0,0,600,600}};
// Status screen. The visible model sits about 56 units below the
// center of its bottom-aligned 1080-square capture in the stock layout.
constexpr Layout preview{{-540,484,1080,1080},.5f,.5f,.5f,.5f,0,1};
constexpr Layout equipment{{-64,-354,630,708},1,.5f,1,.5f,1,0};
constexpr Layout credits{{0,-422,640,56},1,.5f,1,.5f,1,0};
inline Layout stats(Layout slot) {
    // The left panel is auto-sized, so retain the serialized size fields.
    slot.minY=slot.maxY=.5f;
    slot.offsets.y=-346;
    return slot;
}
// Keep each group's internal spacing and the original UI scale.
constexpr Layout middle(Layout slot, float y) {
    slot.minY=slot.maxY=.5f;
    slot.offsets.y=y;
    return slot;
}
// Save Data nests a 1000-square capture inside an auto-sized list.
// Keep the original clearance between the pair and the list on narrow screens.
struct Translation { float x,y; };
constexpr Translation savePreview(float width) {
    return {std::max(1420.f,width*.5f)-1420.f,-96.f};
}
// Party orders occupy y=770..904 on the original 1080-unit canvas.
// Anchor the visual center so changing DPI only changes the panel size.
constexpr Layout partyOrders(Layout r) {
    r.minY=r.maxY=837.f/1080.f;
    r.offsets.y=-67;
    return r;
}
constexpr Layout optionList(Layout r) {
    // Auto-sized TabList contains a 1214 x 750 frame.
    return middle(r,-375);
}
constexpr Layout craftFrame{{75,-384,75,800},0,.5f,1,.5f};
constexpr Layout gearList{{0,-378,888,776},0,.5f,0,.5f};
constexpr Layout gearStats{{-100,0,592,591.33337f},1,.5f,1,.5f,1,.5f};
constexpr Layout gearModel{{0,-540,1024,1024},.5f,.5f,.5f,.5f,.5f,0};
constexpr Layout skillGroup{{0,-558,1920,1080},0,.5f,0,.5f};
// At native 16:9 the list occupies the middle of the screen. Reserve
// enough room for the visible part of the capture until it clears the list.
inline float modelOffset(float canvasWidth, float clearance) {
    return std::max(0.f,clearance-canvasWidth*.5f);
}
inline bool stockCorner(Layout r) {
    // The top left group is positioned relative to the upper right.
    return std::abs(r.offsets.x+1921.922f)<.1f &&
           r==Layout{{r.offsets.x,0,600,600},1,0,1,0};
}
inline Layout artwork(float width, float height, float dpi) {
    if (!(width>1 && height>1 && dpi>0)) return fill;
    const float w=width/dpi, h=height/dpi;
    if (!(w<65536 && h<65536)) return fill;
    const float zoom=std::max(w/1920.f,h/1080.f);
    const float extraX=std::max(0.f,1920.f*zoom-w);
    const float extraY=std::max(0.f,1080.f*zoom-h);
    // Keep the upper-left emblem visible. Crop only the image, never the tips.
    const float left=std::min(extraX*.5f,64.f*zoom);
    const float top=std::min(extraY*.5f,64.f*zoom);
    return {{-left,-top,left-extraX,top-extraY},0,0,1,1};
}
}
