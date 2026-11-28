#include "level.h"
#include <string.h>

namespace mia {

int Level::tierForMetres(int metres) {
    const int t = 1 + metres / 500;
    return t > 5 ? 5 : t;
}

void Level::reset(uint32_t seed) {
    _rng.reseed(seed);
    _genCol = _spawnCol = 0;
    _last = -1;
    _maxTier = 1;
    _histCount = 0;
    memset(_tiles, 0, sizeof _tiles);
    memset(_ents, 0, sizeof _ents);
    _leftHeight = _chunks[_start].entry;
    append(_start);
}

uint8_t Level::tile(int col, int row) const {
    if (row < 0 || row >= WORLD_ROWS) return kTileEmpty;
    if (col < 0) {   // solid ground behind the start
        return row >= WORLD_ROWS - _leftHeight ? (row == WORLD_ROWS - _leftHeight ? kTileGrass : kTileSoil)
                                               : kTileEmpty;
    }
    if (col >= _genCol || col < _genCol - kRingCols) return kTileEmpty;
    return _tiles[col & (kRingCols - 1)][row];
}

void Level::append(int idx) {
    const Chunk& c = _chunks[idx];
    for (int x = 0; x < c.width; ++x) {
        const int slot = (_genCol + x) & (kRingCols - 1);
        for (int r = 0; r < WORLD_ROWS; ++r) _tiles[slot][r] = c.tile(x, r);
        _ents[slot].n = 0;
    }
    for (int i = 0; i < c.entCount; ++i) {
        const ChunkEntity& e = c.ents[i];
        ColEnts& ce = _ents[(_genCol + e.col) & (kRingCols - 1)];
        if (ce.n < 3) ce.e[ce.n++] = e;
    }
    _genCol += c.width;
    _last = idx;
    if (_histCount < kHistory) _hist[_histCount++] = (uint8_t)idx;
}

int Level::pick() {
    // Candidates: allowed after the last chunk, tier unlocked, not the start.
    int cand[64];
    int weight[64];
    int n = 0, total = 0;
    const uint64_t mask = _next[_last];
    for (int j = 0; j < _count; ++j) {
        if (!(mask >> j & 1)) continue;
        const int tier = _chunks[j].tier;
        if (tier < 1 || tier > _maxTier || j == _last) continue;
        // Favour the newest tier a little so difficulty is felt.
        const int w = (tier == _maxTier) ? 3 : 2;
        cand[n] = j;
        weight[n] = w;
        total += w;
        ++n;
    }
    if (n == 0) {   // only the last chunk fits: allow a repeat
        for (int j = 0; j < _count; ++j)
            if ((mask >> j & 1) && _chunks[j].tier >= 1 && _chunks[j].tier <= _maxTier) return j;
        return _start;   // cannot happen with a valid table
    }
    int r = (int)_rng.below((uint32_t)total);
    for (int i = 0; i < n; ++i) {
        if (r < weight[i]) return cand[i];
        r -= weight[i];
    }
    return cand[n - 1];
}

void Level::update(int cameraX, int metres, EntityPool& pool) {
    _maxTier = tierForMetres(metres);
    const int camCol = floorDiv(cameraX, TILE);
    while (_genCol < camCol + kAheadCols) append(pick());

    const int spawnTo = camCol + kSpawnAheadCols;
    for (; _spawnCol < spawnTo && _spawnCol < _genCol; ++_spawnCol) {
        const ColEnts& ce = _ents[_spawnCol & (kRingCols - 1)];
        for (int i = 0; i < ce.n; ++i) {
            pool.spawn(makeEntity(ce.e[i].type, _spawnCol, ce.e[i].row));
        }
    }
}

}  // namespace mia
