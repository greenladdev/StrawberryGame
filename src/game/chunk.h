// Level chunk data, generated from assets_src/chunks/*.txt by tools/chunk2c.py.
#pragma once
#include <stdint.h>
#include "entities.h"

namespace mia {

struct ChunkEntity {
    uint8_t col, row;
    EntityType type;
};

struct Chunk {
    const char* name;
    uint8_t width;
    uint8_t tier;     // 0 = the safe start chunk, 1..5 difficulty
    uint8_t entry;    // ground height (rows) at the first column
    uint8_t exit;     // ground height (rows) at the last column
    const uint8_t* tiles;   // WORLD_ROWS x width, row-major tile ids
    const ChunkEntity* ents;
    uint8_t entCount;

    uint8_t tile(int col, int row) const { return tiles[row * width + col]; }
};

}  // namespace mia
