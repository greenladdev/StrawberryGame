#include "entities.h"

namespace mia {

int birdBob(uint32_t tick) {
    // period 16 ticks: 0,1,2,1,0,-1,-2,-1 ... (each held 2 ticks)
    static const int8_t wave[8] = {0, 1, 2, 1, 0, -1, -2, -1};
    return wave[(tick >> 1) & 7] * ENT_BIRD_BOB / 2;
}

int beeRise(int t) {
    // Triangle wave 0..P/2..0, flattened at both ends so the bee rests there.
    constexpr int half = ENT_BEE_PERIOD / 2;
    const int p = t % ENT_BEE_PERIOD;
    const int tri = p < half ? p : ENT_BEE_PERIOD - p;
    int r = (tri - ENT_BEE_DWELL) * ENT_BEE_RISE / (half - 2 * ENT_BEE_DWELL);
    return r < 0 ? 0 : r > ENT_BEE_RISE ? ENT_BEE_RISE : r;
}

void moveInsect(Entity& e, int miaX) {
    const int homeX = e.col * TILE;
    if (e.moveT < 0) {
        if (homeX - miaX > ENT_MOVE_TRIGGER) return;
        e.moveT = 0;
    } else if (e.moveT < 32767) {
        ++e.moveT;
    }
    const int t = e.moveT;
    switch (e.type) {
    case EntityType::Beetle: {
        const int d = (int)(((int64_t)t * ENT_BEETLE_VX) >> 16);
        e.x = homeX - (d < ENT_BEETLE_RANGE ? d : ENT_BEETLE_RANGE);
        break;
    }
    case EntityType::Dragonfly: {
        const int d = (int)(((int64_t)t * ENT_DRAGONFLY_VX) >> 16);
        e.x = homeX - (d < ENT_DRAGONFLY_RANGE ? d : ENT_DRAGONFLY_RANGE);
        break;
    }
    case EntityType::Bee: e.y = e.row * TILE + ENT_BEE_Y - beeRise(t); break;
    default: break;
    }
}

int Entity::width() const {
    return isPickup(type) || type == EntityType::Sparkle ? ENT_PICKUP_SIZE : 16;
}

int Entity::height() const {
    switch (type) {
    case EntityType::Slug: return 8;
    case EntityType::Bird: return 12;
    case EntityType::Bramble: return 16;
    case EntityType::Puddle: return 6;
    case EntityType::Vine: return 16;   // the tip; the stem is drawn up to the sky
    case EntityType::Beetle: return 8;
    case EntityType::Bee: return 12;
    case EntityType::Dragonfly: return 8;
    default: return ENT_PICKUP_SIZE;
    }
}

Box Entity::box(uint32_t tick) const {
    switch (type) {
    case EntityType::Slug:
        return {x + ENT_SLUG_BOX_X, y + ENT_SLUG_BOX_Y, ENT_SLUG_BOX_W, ENT_SLUG_BOX_H};
    case EntityType::Bramble:
        return {x + ENT_BRAMBLE_BOX_X, y + ENT_BRAMBLE_BOX_Y, ENT_BRAMBLE_BOX_W, ENT_BRAMBLE_BOX_H};
    case EntityType::Puddle:
        return {x + ENT_PUDDLE_BOX_X, y + ENT_PUDDLE_BOX_Y, ENT_PUDDLE_BOX_W, ENT_PUDDLE_BOX_H};
    case EntityType::Bird:
        return {x + ENT_BIRD_BOX_X, y + ENT_BIRD_BOX_Y + birdBob(tick), ENT_BIRD_BOX_W,
                ENT_BIRD_BOX_H};
    case EntityType::Vine:
        // Hangs from above the screen down to just above a sliding Mia's head.
        return {x + ENT_VINE_BOX_X, ENT_VINE_BOX_TOP, ENT_VINE_BOX_W, y + 16 - ENT_VINE_BOX_TOP};
    case EntityType::Beetle:
        return {x + ENT_BEETLE_BOX_X, y + ENT_BEETLE_BOX_Y, ENT_BEETLE_BOX_W, ENT_BEETLE_BOX_H};
    case EntityType::Bee:
        return {x + ENT_BEE_BOX_X, y + ENT_BEE_BOX_Y, ENT_BEE_BOX_W, ENT_BEE_BOX_H};
    case EntityType::Dragonfly:
        return {x + ENT_DRAGONFLY_BOX_X, y + ENT_DRAGONFLY_BOX_Y, ENT_DRAGONFLY_BOX_W,
                ENT_DRAGONFLY_BOX_H};
    default:
        return {x - ENT_PICKUP_GROW, y - ENT_PICKUP_GROW, ENT_PICKUP_SIZE + 2 * ENT_PICKUP_GROW,
                ENT_PICKUP_SIZE + 2 * ENT_PICKUP_GROW};
    }
}

Entity makeEntity(EntityType t, int col, int row) {
    Entity e;
    e.type = t;
    e.col = (int16_t)col;
    e.row = (int8_t)row;
    e.x = col * TILE;
    e.y = row * TILE;
    switch (t) {
    case EntityType::Slug: e.y += ENT_SLUG_Y; break;
    case EntityType::Bramble: e.y += ENT_BRAMBLE_Y; break;
    case EntityType::Puddle: e.y += ENT_PUDDLE_Y; break;
    case EntityType::Bird: e.y += ENT_BIRD_Y; break;
    case EntityType::Vine: e.y += ENT_VINE_BOTTOM - 16; break;   // sprite = the 16 px tip
    case EntityType::Beetle: e.y += ENT_BEETLE_Y; break;
    case EntityType::Bee: e.y += ENT_BEE_Y; break;
    case EntityType::Dragonfly: e.y += ENT_DRAGONFLY_Y; break;
    default: e.x += ENT_PICKUP_X; e.y += ENT_PICKUP_Y; break;
    }
    return e;
}

bool EntityPool::spawn(const Entity& e) {
    for (auto& s : _e) {
        if (!s.active()) { s = e; return true; }
    }
    if (!isHazard(e.type)) return false;   // pickups/effects are dropped first
    // Hazard with a full pool: evict an effect, then the farthest-ahead pickup.
    int victim = -1;
    for (int i = 0; i < kSize; ++i)
        if (_e[i].type == EntityType::Sparkle) { victim = i; break; }
    if (victim < 0) {
        for (int i = 0; i < kSize; ++i)
            if (isPickup(_e[i].type) && (victim < 0 || _e[i].x > _e[victim].x)) victim = i;
    }
    if (victim < 0) return false;
    _e[victim] = e;
    return true;
}

void EntityPool::despawnBefore(int leftX) {
    for (auto& s : _e)
        if (s.active() && s.x + s.width() < leftX) s.type = EntityType::None;
}

void EntityPool::clear() {
    for (auto& s : _e) s.type = EntityType::None;
}

int EntityPool::count() const {
    int n = 0;
    for (auto& s : _e) n += s.active();
    return n;
}

int EntityPool::hazardCount() const {
    int n = 0;
    for (auto& s : _e) n += isHazard(s.type);
    return n;
}

void EntityPool::tickAges() {
    for (auto& s : _e) if (s.active() && s.age < 65535) ++s.age;
}

void EntityPool::moveInsects(int miaX) {
    for (auto& s : _e) if (isInsect(s.type)) moveInsect(s, miaX);
}

}  // namespace mia
