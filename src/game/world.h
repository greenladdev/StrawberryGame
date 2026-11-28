// Tile ids, tile behaviour and the read-only world interface used by physics.
#pragma once
#include <stdint.h>
#include "physics_constants.h"

namespace mia {

// Tile ids (match frames in assets_src/tiles/tiles.png).
enum Tile : uint8_t {
    kTileEmpty = 0,
    kTileGrass = 1,
    kTileSoil = 2,
    kTilePlatform = 3,
    kTileGrassL = 4,
    kTileGrassR = 5,
    kTilePlatformL = 6,
    kTilePlatformR = 7,
    kTileSoilL = 8,
    kTileSoilR = 9,
};

inline bool tileSolid(uint8_t t) {
    return t == kTileGrass || t == kTileSoil || t == kTileGrassL || t == kTileGrassR ||
           t == kTileSoilL || t == kTileSoilR;
}
// One-way platforms: land on top, jump up through them.
inline bool tileOneWay(uint8_t t) {
    return t == kTilePlatform || t == kTilePlatformL || t == kTilePlatformR;
}
inline bool tileLandable(uint8_t t) { return tileSolid(t) || tileOneWay(t); }

class TileQuery {
public:
    virtual ~TileQuery() = default;
    // Rows outside 0..WORLD_ROWS-1 are empty.
    virtual uint8_t tile(int col, int row) const = 0;
};

inline int floorDiv(int a, int b) { return (a >= 0) ? a / b : -((-a + b - 1) / b); }

}  // namespace mia
