// Endless level built from authored chunks streamed into a ring of columns.
#pragma once
#include <stdint.h>
#include "chunk.h"
#include "entities.h"
#include "rng.h"
#include "world.h"

namespace mia {

class Level : public TileQuery {
public:
    static constexpr int kRingCols = 64;
    static constexpr int kAheadCols = 26;   // keep at least this many columns generated ahead
    static constexpr int kSpawnAheadCols = 12;   // spawn entities ~1 screen ahead
    // Insects must already be in the pool when Mia comes within trigger range,
    // or they would start moving late. Worst case: spawned with the camera up
    // to a tile past the column boundary.
    static_assert((kSpawnAheadCols - 2) * TILE - MIA_SCREEN_X >= ENT_MOVE_TRIGGER,
                  "insects would spawn after their move trigger");

    Level(const Chunk* chunks, int count, const uint64_t* next, int startChunk)
        : _chunks(chunks), _count(count), _next(next), _start(startChunk) {}

    void reset(uint32_t seed);
    // Generates columns ahead of the camera and spawns entities coming into view.
    void update(int cameraX, int metres, EntityPool& pool);

    uint8_t tile(int col, int row) const override;

    int maxTier() const { return _maxTier; }
    int generatedCols() const { return _genCol; }
    // Indices of every chunk placed so far (for tests); capped.
    static constexpr int kHistory = 512;
    int historyCount() const { return _histCount; }
    uint8_t history(int i) const { return _hist[i]; }

    static int tierForMetres(int metres);

private:
    void append(int chunkIndex);
    int pick();

    const Chunk* _chunks;
    int _count;
    const uint64_t* _next;
    int _start;

    Rng _rng;
    int _genCol = 0;      // first column not yet generated
    int _spawnCol = 0;    // first column whose entities are not yet spawned
    int _last = -1;
    int _maxTier = 1;
    int _leftHeight = 2;
    uint8_t _tiles[kRingCols][WORLD_ROWS];
    struct ColEnts { uint8_t n; ChunkEntity e[3]; } _ents[kRingCols];
    uint8_t _hist[kHistory];
    int _histCount = 0;
};

}  // namespace mia
