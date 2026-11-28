// Pushes renderer strips to the CYD panel with DMA, double buffered.
#pragma once
#include "display.h"
#include "gfx/renderer.h"

namespace hal {

class LgfxPresenter : public gfx::Presenter {
public:
    explicit LgfxPresenter(CydDisplay& d) : _d(d) {}
    bool begin();   // allocates the two DMA-capable panel buffers

    uint16_t* buffer(int i) override { return _buf[i & 1]; }
    void beginFrame() override;
    void push(int panelY, int panelRows, int bufferIndex) override;
    void endFrame() override;

private:
    CydDisplay& _d;
    uint16_t* _buf[2] = {nullptr, nullptr};
};

}  // namespace hal
