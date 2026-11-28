// The game's sound effects (data in sfx_data.cpp).
#pragma once
#include "synth.h"

namespace audio {

enum class SfxId : uint8_t {
    Jump, DoubleJump, Land, Seed, Strawberry, Golden, Hit, PitFall,
    GameOver, NewHighScore, MenuTap, TitleJingle,
    Count
};

const Sfx& sfx(SfxId id);
// Total length of an effect in milliseconds (longest voice).
uint32_t sfxDurationMs(SfxId id);

}  // namespace audio
