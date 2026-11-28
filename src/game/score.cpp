#include "score.h"

namespace mia {

int Score::collect(EntityType t) {
    int pts = 0;
    switch (t) {
    case EntityType::Seed: pts = kPointsSeed; break;
    case EntityType::Strawberry: pts = kPointsStrawberry; break;
    case EntityType::Golden: pts = kPointsGolden; break;
    default: return 0;
    }
    if (_doubleNext) {
        pts *= 2;
        _doubleNext = false;
    }
    if (t == EntityType::Strawberry || t == EntityType::Golden) {
        ++_strawberries;
        if (++_streak >= kStreakLength) {
            _streak = 0;
            _doubleNext = true;
        }
    }
    _pickupPoints += (uint32_t)pts;
    return pts;
}

}  // namespace mia
