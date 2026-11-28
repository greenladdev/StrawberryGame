#include "nvs_kv.h"
#include <Arduino.h>
#include <Preferences.h>

namespace hal {
namespace {
Preferences g_prefs;
}

bool NvsKeyValue::begin() {
    _ok = g_prefs.begin("mia", false);
    if (!_ok) Serial.println("WARNING: NVS unavailable - using defaults, nothing will be saved");
    return _ok;
}

bool NvsKeyValue::getU32(const char* key, uint32_t& out) {
    if (!_ok || !g_prefs.isKey(key)) return false;
    out = g_prefs.getUInt(key, 0);
    return true;
}

void NvsKeyValue::putU32(const char* key, uint32_t v) {
    if (_ok) g_prefs.putUInt(key, v);
}

bool NvsKeyValue::getBytes(const char* key, void* out, size_t len) {
    if (!_ok || !g_prefs.isKey(key) || g_prefs.getBytesLength(key) != len) return false;
    return g_prefs.getBytes(key, out, len) == len;
}

void NvsKeyValue::putBytes(const char* key, const void* data, size_t len) {
    if (_ok) g_prefs.putBytes(key, data, len);
}

void NvsKeyValue::remove(const char* key) {
    if (_ok && g_prefs.isKey(key)) g_prefs.remove(key);
}

}  // namespace hal
