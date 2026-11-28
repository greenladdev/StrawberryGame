#pragma once
#include <stdint.h>
#include "entities.h"
#include "physics_constants.h"

namespace mia {

constexpr int kPointsSeed = 10;
constexpr int kPointsStrawberry = 50;
constexpr int kPointsGolden = 250;
constexpr int kStreakLength = 5;

class Score {
public:
    void reset() { *this = Score{}; }
    void setDistancePx(int px) { _metres = px / PX_PER_METRE; }
    // Returns the points awarded for this pickup.
    int collect(EntityType t);
    void onHit() { _streak = 0; _doubleNext = false; }

    uint32_t total() const { return (uint32_t)_metres + _pickupPoints; }
    int metres() const { return _metres; }
    int strawberries() const { return _strawberries; }
    int streak() const { return _streak; }
    bool doubleNext() const { return _doubleNext; }

private:
    int _metres = 0;
    uint32_t _pickupPoints = 0;
    int _strawberries = 0;
    int _streak = 0;
    bool _doubleNext = false;
};

}  // namespace mia
