// Tiny chiptune synthesiser: 2 square-wave voices (duty 12.5/25/50 %) and 1
// noise voice, mixed to unsigned 8-bit samples. Hardware independent; the
// device feeds its output to the DAC, tests inspect it directly.
#pragma once
#include <stdint.h>

namespace audio {

constexpr int kSampleRate = 16000;
constexpr int kVoices = 3;          // 0, 1: square; 2: noise

enum class Wave : uint8_t { Square12, Square25, Square50, Noise };

// One step of a sound effect. freq 0 = rest. `ms` of 0 ends the sequence.
struct Note {
    uint16_t freq;     // Hz (for noise: pitch of the noise clock)
    uint16_t ms;
    uint8_t vol;       // 0..15
    Wave wave;
    int8_t slide;      // Hz change per millisecond (pitch sweeps)
};

struct Sfx {
    const Note* notes;
    uint8_t voice;     // which voice it plays on
    uint8_t priority;  // higher replaces lower on the same voice
};

class Synth {
public:
    void play(const Sfx& s);
    void stopAll();
    bool busy() const;
    // Renders `n` samples (unsigned 8-bit, 128 = silence).
    void render(uint8_t* out, int n);

    // For the single-voice fallback: the loudest active voice's frequency.
    uint16_t dominantFreq() const;

private:
    struct Voice {
        const Note* note = nullptr;
        uint8_t priority = 0;
        uint32_t noteSamplesLeft = 0;
        uint32_t phase = 0;        // 16.16 cycles
        uint32_t phaseInc = 0;
        int32_t freqQ8 = 0;        // current freq, 8 fractional bits
        int32_t slideQ8 = 0;       // per sample
        uint16_t lfsr = 0xACE1;
        int8_t noiseOut = 1;
        uint32_t samplesToMs = 0;
    };
    void startNote(Voice& v);
    Voice _v[kVoices];
};

}  // namespace audio
