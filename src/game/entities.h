// Pickups, hazards and effects: a fixed pool of 16.
#pragma once
#include <stdint.h>
#include "physics_constants.h"

namespace mia {

enum class EntityType : uint8_t {
    None = 0,
    Seed, Strawberry, Golden,          // pickups
    Slug, Bird, Bramble, Puddle, Vine, // hazards (vine: slide under it)
    Sparkle,                           // effect (no collision)
    Beetle, Bee, Dragonfly,            // moving hazards (see moveInsect)
};

inline bool isPickup(EntityType t) {
    return t == EntityType::Seed || t == EntityType::Strawberry || t == EntityType::Golden;
}
inline bool isInsect(EntityType t) {
    return t == EntityType::Beetle || t == EntityType::Bee || t == EntityType::Dragonfly;
}
inline bool isHazard(EntityType t) {
    return t == EntityType::Slug || t == EntityType::Bird || t == EntityType::Bramble ||
           t == EntityType::Puddle || t == EntityType::Vine || isInsect(t);
}

struct Box {
    int x, y, w, h;
    bool overlaps(const Box& o) const {
        return x < o.x + o.w && o.x < x + w && y < o.y + o.h && o.y < y + h;
    }
};

struct Entity {
    EntityType type = EntityType::None;
    int16_t col = 0;      // chunk cell (world column / row)
    int8_t row = 0;
    int32_t x = 0, y = 0; // sprite top-left, world px
    uint16_t age = 0;     // ticks since spawn (animation)
    int16_t moveT = -1;   // insects: ticks since they started moving, -1 = not yet

    bool active() const { return type != EntityType::None; }
    int width() const;
    int height() const;
    Box box(uint32_t tick) const;   // world-space collision box
};

// Sprite position for an entity placed in cell (col, row).
Entity makeEntity(EntityType t, int col, int row);
// Bird bob offset for the global tick: triangle wave in [-BOB, +BOB].
int birdBob(uint32_t tick);
// Bee height above its lowest point, `t` ticks after it started moving.
// Mirrors fairness.bee_rise().
int beeRise(int t);
// Advances an insect one tick and sets its x/y. Call once per tick after the
// camera moves, with Mia's sprite x. Mirrors fairness.insect_box().
void moveInsect(Entity& e, int miaX);

class EntityPool {
public:
    static constexpr int kSize = 16;

    // Adds an entity. When full: a pickup is dropped first; a hazard may evict
    // an existing pickup. Returns false only if nothing could be placed.
    bool spawn(const Entity& e);
    // Removes entities whose right edge is left of `leftX`.
    void despawnBefore(int leftX);
    void clear();
    int count() const;
    int hazardCount() const;
    void tickAges();
    // moveInsect() for every insect in the pool.
    void moveInsects(int miaX);

    Entity& operator[](int i) { return _e[i]; }
    const Entity& operator[](int i) const { return _e[i]; }

private:
    Entity _e[kSize];
};

}  // namespace mia
