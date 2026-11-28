#include "persist.h"

namespace mia {

PersistentStore::PersistentStore(KeyValue& kv) : _kv(kv) {
    if (!_kv.ok()) return;
    migrate("hi", "hi_v", kHighScoreFormat);
    migrate("mute", "mute_v", kMuteFormat);
    migrate("cal", "cal_v", kCalibrationFormat);
}

void PersistentStore::migrate(const char* key, const char* verKey, uint32_t format) {
    uint32_t v = 0;
    const bool hasVer = _kv.getU32(verKey, v);
    if (hasVer && v == format) return;
    // Missing or different version: drop the item (if any), record the new format.
    uint32_t dummy;
    uint8_t probe[sizeof(TouchCalibration)];
    if (hasVer || _kv.getU32(key, dummy) || _kv.getBytes(key, probe, sizeof probe)) {
        _kv.remove(key);
        ++_reset;
    }
    _kv.putU32(verKey, format);
}

uint32_t PersistentStore::loadHighScore() {
    if (!_kv.ok()) return _fallback.loadHighScore();
    uint32_t v = 0;
    return _kv.getU32("hi", v) ? v : 0;
}

void PersistentStore::saveHighScore(uint32_t v) {
    if (!_kv.ok()) return _fallback.saveHighScore(v);
    _kv.putU32("hi", v);
}

bool PersistentStore::loadMuted() {
    if (!_kv.ok()) return _fallback.loadMuted();
    uint32_t v = 0;
    return _kv.getU32("mute", v) && v != 0;
}

void PersistentStore::saveMuted(bool m) {
    if (!_kv.ok()) return _fallback.saveMuted(m);
    _kv.putU32("mute", m ? 1 : 0);
}

bool PersistentStore::loadCalibration(TouchCalibration& out) {
    if (!_kv.ok()) return _fallback.loadCalibration(out);
    TouchCalibration c;
    if (!_kv.getBytes("cal", &c, sizeof c)) return false;
    out = c;
    return true;
}

void PersistentStore::saveCalibration(const TouchCalibration& c) {
    if (!_kv.ok()) return _fallback.saveCalibration(c);
    _kv.putBytes("cal", &c, sizeof c);
}

}  // namespace mia
