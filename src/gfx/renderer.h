// Strip renderer: composes the 320x240 screen frame strip by strip into a
// small index buffer, expands each strip through the palette into one of two
// panel buffers, and hands it to a Presenter (DMA on the device).
#pragma once
#include <stdint.h>
#include "expand.h"
#include "font.h"
#include "image.h"
#include "palette.h"
#include "screen.h"

namespace gfx {

// Where finished panel strips go. The device implementation pushes them with
// DMA; tests use a fake. push() may start an asynchronous transfer, but must
// finish any earlier transfer from the same buffer before returning.
class Presenter {
public:
    virtual ~Presenter() = default;
    // i = 0 or 1; kPanelW x kMaxStripRows pixels, 4-byte aligned (expandStrip stores words).
    virtual uint16_t* buffer(int i) = 0;
    virtual void beginFrame() {}
    virtual void push(int panelY, int panelRows, int bufferIndex) = 0;
    virtual void endFrame() {}             // waits for all transfers
};

// What to draw. drawStrip() is called once per strip and must draw every
// layer (back to front) that touches rows [s.y0, s.y0 + s.h).
class Scene {
public:
    virtual ~Scene() = default;
    virtual void drawStrip(IndexStrip& s) = 0;
    // True if the HUD band (rows 0..kHudH-1) must be redrawn this frame.
    virtual bool hudDirty() const = 0;
    virtual const Palette& palette() const = 0;
};

class Renderer {
public:
    explicit Renderer(Presenter& p) : _presenter(p) {}

    void renderFrame(Scene& scene);
    void forceFullRedraw() { _forceHud = true; }

    // Debug text drawn over the bottom-left of the last strip (null = none).
    void setOverlay(const char* text, const Font* font) { _overlay = text; _overlayFont = font; }

    // Strips pushed in the last frame (HUD skipped => 8, else 9).
    int lastStripCount() const { return _lastStrips; }
    // Bytes of renderer-owned buffers (the index strip; panel buffers are the presenter's).
    static constexpr int kIndexBytes = sizeof(IndexStrip);
    static constexpr int kPanelBufferBytes = kPanelW * kMaxStripRows * 2;   // each

private:
    void renderStrip(Scene& scene, const PanelPalette& pal, int y0, int rows, bool last);

    Presenter& _presenter;
    IndexStrip _strip;
    int _next = 0;
    bool _forceHud = true;
    int _lastStrips = 0;
    const char* _overlay = nullptr;
    const Font* _overlayFont = nullptr;
};

}  // namespace gfx
