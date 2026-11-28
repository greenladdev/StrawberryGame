#include "lgfx_presenter.h"
#include <esp_heap_caps.h>

namespace hal {

bool LgfxPresenter::begin() {
    for (auto& b : _buf) {
        b = static_cast<uint16_t*>(
            heap_caps_malloc(gfx::Renderer::kPanelBufferBytes, MALLOC_CAP_DMA | MALLOC_CAP_8BIT));
        if (!b) return false;
    }
    return true;
}

void LgfxPresenter::beginFrame() { _d.startWrite(); }

void LgfxPresenter::push(int panelY, int panelRows, int bufferIndex) {
    // pushImageDMA waits for the previous transfer before starting this one,
    // so the *other* buffer is always free to compose into once this returns.
    _d.pushImageDMA(0, panelY, gfx::kPanelW, panelRows,
                    reinterpret_cast<const lgfx::swap565_t*>(_buf[bufferIndex & 1]));
}

void LgfxPresenter::endFrame() {
    _d.waitDMA();
    _d.endWrite();
}

}  // namespace hal
