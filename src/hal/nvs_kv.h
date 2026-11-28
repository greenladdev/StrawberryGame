// KeyValue on NVS via Arduino Preferences, namespace "mia".
#pragma once
#include "game/persist.h"

namespace hal {

class NvsKeyValue : public mia::KeyValue {
public:
    bool begin();   // false if NVS cannot be opened (game then uses defaults)
    bool ok() const override { return _ok; }
    bool getU32(const char* key, uint32_t& out) override;
    void putU32(const char* key, uint32_t v) override;
    bool getBytes(const char* key, void* out, size_t len) override;
    void putBytes(const char* key, const void* data, size_t len) override;
    void remove(const char* key) override;

private:
    bool _ok = false;
};

}  // namespace hal
