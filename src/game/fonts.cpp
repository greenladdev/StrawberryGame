// fonts.cpp
#include "fonts.h"
#include "assets/assets.h"

namespace mia {
namespace {

// Digits advance by the width of '0' so numbers don't jitter as they change.
template <int N>
struct TabularWidths {
    uint8_t w[N];
    TabularWidths(const uint8_t* src, const char* chars) {
        int zero = 0;
        for (int i = 0; i < N; ++i) if (chars[i] == '0') zero = src[i];
        for (int i = 0; i < N; ++i) w[i] = (chars[i] >= '0' && chars[i] <= '9') ? (uint8_t)zero : src[i];
    }
};

const TabularWidths<assets::font_regular_frames> kRegularW(assets::font_regular_widths,
                                                           assets::font_regular_chars);
const TabularWidths<assets::font_heading_frames> kHeadingW(assets::font_heading_widths,
                                                           assets::font_heading_chars);

}  // namespace

// Regular glyphs sit with their outlines touching (spacing 0): tighter and
// chunkier at 1x than a gap. Headings keep a 1 px gap.
const gfx::Font kFontRegular{&assets::font_regular, assets::font_regular_chars, kRegularW.w, 0, 4};
const gfx::Font kFontHeading{&assets::font_heading, assets::font_heading_chars, kHeadingW.w, 1, 7};

}  // namespace mia
