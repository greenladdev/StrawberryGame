// Sound effect tables. Each effect is a list of notes on one voice:
//   {frequency Hz, duration ms, volume 0-15, wave, pitch slide Hz/ms}
// Voice 0 and 1 are square waves, voice 2 is noise. The title jingle uses
// two linked effects (melody on voice 0, bass on voice 1).
// Note frequencies: C5 523, D5 587, E5 659, F5 698, G5 784, A5 880, B5 988, C6 1047.
#include "sfx.h"

namespace audio {
namespace {

using W = Wave;
constexpr Note END{0, 0, 0, W::Square50, 0};

const Note kJump[] = {{300, 60, 9, W::Square25, 10}, END};
const Note kDouble[] = {{500, 40, 9, W::Square25, 12}, {900, 40, 7, W::Square12, 10}, END};
const Note kLand[] = {{180, 25, 5, W::Noise, -2}, END};
const Note kSeed[] = {{1319, 35, 8, W::Square50, 0}, END};
const Note kBerry[] = {{1047, 45, 10, W::Square25, 0}, {1568, 70, 10, W::Square25, 0}, END};
const Note kGolden[] = {{1047, 50, 11, W::Square25, 0}, {1319, 50, 11, W::Square25, 0},
                        {1568, 50, 11, W::Square25, 0}, {2093, 160, 11, W::Square12, 0}, END};
const Note kHit[] = {{900, 180, 12, W::Noise, -4}, END};
const Note kPit[] = {{700, 250, 10, W::Square50, -2}, END};
const Note kGameOver[] = {{523, 160, 10, W::Square50, 0}, {392, 160, 10, W::Square50, 0},
                          {330, 160, 10, W::Square50, 0}, {262, 360, 10, W::Square50, -0}, END};
const Note kHigh[] = {{784, 90, 11, W::Square25, 0}, {988, 90, 11, W::Square25, 0},
                      {1175, 90, 11, W::Square25, 0}, {1568, 90, 11, W::Square25, 0},
                      {0, 60, 0, W::Square25, 0}, {1568, 300, 11, W::Square12, 0}, END};
const Note kTap[] = {{1200, 25, 7, W::Square50, 0}, END};
// "Mia's theme": about 3.6 s.
const Note kJingle[] = {
    {659, 180, 9, W::Square25, 0}, {784, 180, 9, W::Square25, 0}, {1047, 360, 9, W::Square25, 0},
    {988, 180, 9, W::Square25, 0}, {880, 180, 9, W::Square25, 0}, {784, 360, 9, W::Square25, 0},
    {659, 180, 9, W::Square25, 0}, {698, 180, 9, W::Square25, 0}, {784, 180, 9, W::Square25, 0},
    {880, 180, 9, W::Square25, 0}, {1047, 720, 9, W::Square12, 0}, END};

const Sfx kTable[] = {
    {kJump, 0, 2},      {kDouble, 0, 3},    {kLand, 2, 1},     {kSeed, 1, 2},
    {kBerry, 1, 3},     {kGolden, 1, 5},    {kHit, 2, 6},      {kPit, 0, 6},
    {kGameOver, 0, 9},  {kHigh, 0, 9},      {kTap, 1, 4},      {kJingle, 0, 8},
};
static_assert(sizeof(kTable) / sizeof(kTable[0]) == (int)SfxId::Count, "one entry per SfxId");

}  // namespace

const Sfx& sfx(SfxId id) { return kTable[(int)id]; }

uint32_t sfxDurationMs(SfxId id) {
    uint32_t ms = 0;
    for (const Note* n = kTable[(int)id].notes; n->ms; ++n) ms += n->ms;
    return ms;
}

}  // namespace audio
