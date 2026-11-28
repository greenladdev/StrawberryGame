// Versioned settings on top of a tiny key-value interface. The device uses
// NVS (Arduino Preferences); tests use an in-memory map.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "store.h"

namespace mia {

class KeyValue {
public:
    virtual ~KeyValue() = default;
    virtual bool ok() const = 0;   // false => storage unavailable
    virtual bool getU32(const char* key, uint32_t& out) = 0;
    virtual void putU32(const char* key, uint32_t v) = 0;
    virtual bool getBytes(const char* key, void* out, size_t len) = 0;   // exact length
    virtual void putBytes(const char* key, const void* data, size_t len) = 0;
    virtual void remove(const char* key) = 0;
};

// Format versions of each stored item. Bump one when its layout changes; only
// that item is reset on the next boot.
constexpr uint32_t kHighScoreFormat = 1;
constexpr uint32_t kMuteFormat = 1;
constexpr uint32_t kCalibrationFormat = 1;

class PersistentStore : public Store {
public:
    // Checks stored format versions and drops any item that is out of date.
    explicit PersistentStore(KeyValue& kv);

    uint32_t loadHighScore() override;
    void saveHighScore(uint32_t v) override;
    bool loadMuted() override;
    void saveMuted(bool m) override;
    bool loadCalibration(TouchCalibration& out) override;
    void saveCalibration(const TouchCalibration& c) override;

    bool available() const { return _kv.ok(); }
    int itemsReset() const { return _reset; }

private:
    void migrate(const char* key, const char* verKey, uint32_t format);
    KeyValue& _kv;
    int _reset = 0;
    MemoryStore _fallback;   // used when NVS is unavailable
};

}  // namespace mia
