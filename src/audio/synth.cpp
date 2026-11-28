#include "synth.h"

namespace audio {

void Synth::startNote(Voice& v) {
    if (!v.note || v.note->ms == 0) {
        v.note = nullptr;
        return;
    }
    v.noteSamplesLeft = (uint32_t)v.note->ms * kSampleRate / 1000;
    v.freqQ8 = (int32_t)v.note->freq << 8;
    v.slideQ8 = (int32_t)v.note->slide * 256 * 1000 / kSampleRate;
}

void Synth::play(const Sfx& s) {
    Voice& v = _v[s.voice % kVoices];
    if (v.note && s.priority < v.priority) return;
    v.note = s.notes;
    v.priority = s.priority;
    v.phase = 0;
    startNote(v);
}

void Synth::stopAll() {
    for (auto& v : _v) v.note = nullptr;
}

bool Synth::busy() const {
    for (auto& v : _v) if (v.note) return true;
    return false;
}

uint16_t Synth::dominantFreq() const {
    int best = -1;
    uint16_t f = 0;
    for (auto& v : _v) {
        if (v.note && v.note->freq && v.note->vol > best) {
            best = v.note->vol;
            f = (uint16_t)(v.freqQ8 >> 8);
        }
    }
    return f;
}

void Synth::render(uint8_t* out, int n) {
    for (int i = 0; i < n; ++i) {
        int mix = 0;
        for (int k = 0; k < kVoices; ++k) {
            Voice& v = _v[k];
            if (!v.note) continue;
            const Note& nt = *v.note;
            if (nt.freq && nt.vol) {
                const int32_t f = v.freqQ8 > 0 ? v.freqQ8 : 0;
                v.phaseInc = (uint32_t)(((int64_t)f << 8) / kSampleRate);   // 16.16 cycles/sample
                const uint32_t before = v.phase;
                v.phase += v.phaseInc;
                int s;
                if (nt.wave == Wave::Noise) {
                    if ((v.phase >> 16) != (before >> 16)) {   // clock the LFSR
                        const uint16_t bit = ((v.lfsr >> 0) ^ (v.lfsr >> 1)) & 1;
                        v.lfsr = (uint16_t)((v.lfsr >> 1) | (bit << 14));
                        v.noiseOut = (v.lfsr & 1) ? 1 : -1;
                    }
                    s = v.noiseOut;
                } else {
                    const uint16_t frac = (uint16_t)v.phase;   // position within the cycle
                    const uint16_t duty = nt.wave == Wave::Square12 ? 0x2000
                                        : nt.wave == Wave::Square25 ? 0x4000 : 0x8000;
                    s = frac < duty ? 1 : -1;
                }
                mix += s * nt.vol * 3;   // 3 voices x 15 x 3 = 135 max
                v.freqQ8 += v.slideQ8;
            }
            if (--v.noteSamplesLeft == 0) {
                ++v.note;
                startNote(v);
            }
        }
        if (mix > 127) mix = 127;
        if (mix < -127) mix = -127;
        out[i] = (uint8_t)(128 + mix);
    }
}

}  // namespace audio
