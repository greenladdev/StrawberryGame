#include "renderer.h"
#include "font.h"

namespace gfx {

void Renderer::renderStrip(Scene& scene, const PanelPalette& pal, int y0, int rows, bool last) {
    _strip.y0 = y0;
    _strip.h = rows;
    scene.drawStrip(_strip);
    if (last && _overlay) {
        const int y = kLogicalH - kFontCellH - 1;
        fillRect(_strip, 0, y - 1, textWidth(_overlay) + 2, kFontCellH + 1, 15);
        drawText(_strip, 1, y, _overlay, 11);
    }
    uint16_t* out = _presenter.buffer(_next);
    expandStrip(_strip.px, rows, pal, out);
    _presenter.push(y0 * kScale, rows * kScale, _next);
    _next ^= 1;
    ++_lastStrips;
}

void Renderer::renderFrame(Scene& scene) {
    const PanelPalette pal = toPanelPalette(scene.palette());
    _lastStrips = 0;
    _presenter.beginFrame();
    if (_forceHud || scene.hudDirty()) {
        renderStrip(scene, pal, 0, kHudH, false);
        _forceHud = false;
    }
    for (int i = 0; i < kPlayfieldStrips; ++i) {
        renderStrip(scene, pal, kPlayfieldY + i * kStripRows, kStripRows,
                    i == kPlayfieldStrips - 1);
    }
    _presenter.endFrame();
}

}  // namespace gfx
