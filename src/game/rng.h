#pragma once
#include <stdint.h>

namespace mia {

// xorshift32: tiny, fast, deterministic across platforms.
class Rng {
public:
    explicit Rng(uint32_t seed = 1) { reseed(seed); }
    void reseed(uint32_t seed) { _s = seed ? seed : 0x9E3779B9u; }
    uint32_t next() {
        uint32_t x = _s;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        return _s = x;
    }
    uint32_t below(uint32_t n) { return n ? next() % n : 0; }

private:
    uint32_t _s;
};

}  // namespace mia
