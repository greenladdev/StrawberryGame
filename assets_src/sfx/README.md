# Sound effects

The effects are short note tables in `src/audio/sfx_data.cpp`, one array per
effect: `{frequency Hz, duration ms, volume 0-15, wave, slide Hz/ms}`.

- Waves: `Square12`, `Square25`, `Square50` (duty cycle) and `Noise`.
- Voices 0 and 1 are square waves, and voice 2 is noise. An effect with a
  higher priority replaces a lower one on the same voice. Effects on different
  voices play at the same time.
- Keep effects short (under ~400 ms). The title jingle is the only long one
  (≤ 5 s).

They're plain C++ rather than a converted file format, because each one is
only a handful of numbers. Edit them and rebuild.
