#include <unity.h>
#include <stdio.h>
#include <algorithm>
#include <vector>

#include "assets/chunks.h"
#include "game/difficulty.h"
#include "game/level.h"
#include "game/player.h"

using namespace mia;

void setUp() {}
void tearDown() {}

static Level makeLevel() {
    return Level(assets::kChunks, assets::kChunkCount, assets::kChunkNext, assets::kStartChunk);
}

void test_same_seed_same_sequence() {
    Level a = makeLevel(), b = makeLevel();
    EntityPool pa, pb;
    a.reset(42);
    b.reset(42);
    for (int cam = 0; cam < 16 * 2000; cam += 16) {
        a.update(cam, cam / 16, pa);
        b.update(cam, cam / 16, pb);
        pa.despawnBefore(cam - 16);
        pb.despawnBefore(cam - 16);
    }
    TEST_ASSERT_EQUAL(a.historyCount(), b.historyCount());
    for (int i = 0; i < a.historyCount(); ++i) TEST_ASSERT_EQUAL(a.history(i), b.history(i));
    Level c = makeLevel();
    EntityPool pc;
    c.reset(43);
    for (int cam = 0; cam < 16 * 2000; cam += 16) {
        c.update(cam, cam / 16, pc);
        pc.despawnBefore(cam - 16);
    }
    bool differs = false;
    for (int i = 1; i < 20 && i < c.historyCount(); ++i) differs |= c.history(i) != a.history(i);
    TEST_ASSERT_TRUE(differs);
}

void test_buffer_never_runs_dry() {
    Level l = makeLevel();
    EntityPool pool;
    l.reset(7);
    int64_t cam = 0;
    for (int tick = 0; tick < 30 * 600; ++tick) {   // 10 minutes at max speed
        cam += PHYS_SPEED_MAX;
        const int px = (int)(cam >> 16);
        l.update(px, px / PX_PER_METRE, pool);
        pool.despawnBefore(px - 16);
        TEST_ASSERT_TRUE(l.generatedCols() * TILE >= px + 160 + TILE);
        // Every visible column must come from the ring, not fall off its back.
        TEST_ASSERT_TRUE(l.generatedCols() - Level::kRingCols <= floorDiv(px, TILE) - 1);
    }
}

void test_safe_start() {
    Level l = makeLevel();
    EntityPool pool;
    l.reset(99);
    l.update(0, 0, pool);
    TEST_ASSERT_EQUAL(assets::kStartChunk, l.history(0));
    TEST_ASSERT_EQUAL(0, assets::kChunks[assets::kStartChunk].tier);
    for (int col = 0; col < 20; ++col) {   // first two screens: flat ground
        TEST_ASSERT_TRUE(tileSolid(l.tile(col, WORLD_ROWS - 1)));
        TEST_ASSERT_FALSE(tileLandable(l.tile(col, WORLD_ROWS - 3)));
    }
    for (int cam = 0; cam <= 160; cam += 4) {
        l.update(cam, 0, pool);
        for (int i = 0; i < EntityPool::kSize; ++i)
            if (isHazard(pool[i].type)) TEST_ASSERT_GREATER_OR_EQUAL(320, pool[i].x);
    }
}

void test_tiers_unlock_by_distance() {
    TEST_ASSERT_EQUAL(1, Level::tierForMetres(0));
    TEST_ASSERT_EQUAL(1, Level::tierForMetres(499));
    TEST_ASSERT_EQUAL(2, Level::tierForMetres(500));
    TEST_ASSERT_EQUAL(5, Level::tierForMetres(2000));
    TEST_ASSERT_EQUAL(5, Level::tierForMetres(90000));

    Level l = makeLevel();
    EntityPool pool;
    l.reset(5);
    int maxTierBefore500 = 0, sawTier2After = 0, sawTier1After = 0;
    for (int m = 0; m < 1500; ++m) {
        const int before = l.historyCount();
        l.update(m * 16, m, pool);
        pool.despawnBefore(m * 16 - 16);
        for (int i = before; i < l.historyCount(); ++i) {
            const int t = assets::kChunks[l.history(i)].tier;
            if (m < 500) maxTierBefore500 = std::max(maxTierBefore500, t);
            else if (m > 520) { sawTier2After |= t == 2; sawTier1After |= t == 1; }
        }
    }
    TEST_ASSERT_EQUAL(1, maxTierBefore500);
    TEST_ASSERT_TRUE(sawTier2After);
    TEST_ASSERT_TRUE(sawTier1After);   // lower tiers stay in the pool
}

void test_pool_drops_pickups_before_hazards() {
    EntityPool p;
    for (int i = 0; i < EntityPool::kSize; ++i) TEST_ASSERT_TRUE(p.spawn(makeEntity(EntityType::Seed, i, 3)));
    TEST_ASSERT_FALSE(p.spawn(makeEntity(EntityType::Strawberry, 30, 3)));   // pickup dropped
    TEST_ASSERT_TRUE(p.spawn(makeEntity(EntityType::Slug, 31, 4)));          // hazard evicts a pickup
    TEST_ASSERT_EQUAL(1, p.hazardCount());
    TEST_ASSERT_EQUAL(EntityPool::kSize, p.count());
}

void test_hazards_never_lost_in_real_runs() {
    for (uint32_t seed = 1; seed <= 10; ++seed) {
        Level l = makeLevel();
        EntityPool pool;
        l.reset(seed);
        int expected = 0, seen = 0;
        int spawned = 0;
        int64_t cam = 0;
        for (int tick = 0; tick < 30 * 300; ++tick) {
            cam += speedAt((int)(cam >> 16));
            const int px = (int)(cam >> 16);
            const int before = pool.hazardCount();
            l.update(px, px / PX_PER_METRE, pool);
            spawned += pool.hazardCount() - before;
            pool.despawnBefore(px - 16);
        }
        (void)expected; (void)seen;
        // Recount hazards defined in all spawned columns.
        int defined = 0;
        int col = 0;
        const int lastSpawnCol = (int)(cam >> 16) / TILE + Level::kSpawnAheadCols;
        for (int i = 0; i < l.historyCount(); ++i) {
            const Chunk& c = assets::kChunks[l.history(i)];
            for (int e = 0; e < c.entCount; ++e)
                if (isHazard(c.ents[e].type) && col + c.ents[e].col < lastSpawnCol) ++defined;
            col += c.width;
        }
        TEST_ASSERT_EQUAL(defined, spawned);
    }
}

// ---------------------------------------------------------------------------
// Fairness bot: breadth-first search over inputs using the real Player::step,
// never allowed to take a hit. Must survive 5000 m on 20 different seeds.
// ---------------------------------------------------------------------------
struct BotState {
    Player p;
    uint8_t held, slide;
    bool operator<(const BotState& o) const {
        if (p.y != o.p.y) return p.y < o.p.y;
        if (p.vy != o.p.vy) return p.vy < o.p.vy;
        const int a = p.grounded | p.holding << 1 | p.doubleUsed << 2 | p.sliding << 3 | p.coyote << 4;
        const int b = o.p.grounded | o.p.holding << 1 | o.p.doubleUsed << 2 | o.p.sliding << 3 | o.p.coyote << 4;
        if (a != b) return a < b;
        return (held << 1 | slide) < (o.held << 1 | o.slide);
    }
    bool operator==(const BotState& o) const { return !(*this < o) && !(o < *this); }
};

static bool hazardHit(const Player& p, int x, const EntityPool& pool) {
    const Box hurt{x + MIA_BOX_X, p.boxTop(), MIA_BOX_W, p.boxBottom() - p.boxTop()};
    for (int i = 0; i < EntityPool::kSize; ++i) {
        const Entity& e = pool[i];
        if (!isHazard(e.type)) continue;
        Box b = e.box(0);
        if (e.type == EntityType::Bird) {   // worst case over the bob
            b.y = e.y + ENT_BIRD_BOX_Y - ENT_BIRD_BOB;
            b.h = ENT_BIRD_BOX_H + 2 * ENT_BIRD_BOB;
        }
        if (hurt.overlaps(b)) return true;
    }
    return false;
}

static bool botSurvives(uint32_t seed, int metres, int& reachedMetres) {
    Level l = makeLevel();
    EntityPool pool;
    l.reset(seed);
    std::vector<BotState> frontier(1), next;
    frontier[0].p.placeOnSurface((WORLD_ROWS - assets::kChunks[assets::kStartChunk].entry) * TILE);
    frontier[0].held = frontier[0].slide = 0;
    int64_t cam = 0;
    static const uint8_t kActs[5][3] = {{0, 0, 0}, {0, 1, 0}, {1, 1, 0}, {1, 0, 0}, {0, 0, 1}};
    for (int tick = 0; !frontier.empty(); ++tick) {
        cam += speedAt((int)(cam >> 16));
        const int px = (int)(cam >> 16);
        reachedMetres = px / PX_PER_METRE;
        if (reachedMetres >= metres) return true;
        l.update(px, reachedMetres, pool);
        pool.despawnBefore(px - 16);
        const int x = px + MIA_SCREEN_X;
        pool.moveInsects(x);
        const bool window = (tick & 1) == 0;
        next.clear();
        for (const BotState& s : frontier) {
            for (int a = 0; a < (window ? 5 : 1); ++a) {
                PlayerInput in;
                uint8_t held = window ? kActs[a][1] : s.held;
                uint8_t slide = window ? kActs[a][2] : s.slide;
                in.jumpPresses = window ? kActs[a][0] : 0;
                in.jumpHeld = held;
                in.slideHeld = slide;
                if (window && !in.jumpPresses && held && !s.p.holding) continue;
                if (window && slide && !s.p.grounded) continue;
                BotState n = s;
                n.held = held;
                n.slide = slide;
                if (n.p.step(l, x, in) != StepResult::Ok) continue;
                n.p.justJumped = n.p.justDoubleJumped = n.p.justLanded = false;
                n.p.jumpBuffer = 0;
                if (hazardHit(n.p, x, pool)) continue;
                next.push_back(n);
            }
        }
        std::sort(next.begin(), next.end());
        next.erase(std::unique(next.begin(), next.end()), next.end());
        const size_t cap = 800;   // same budget as tools/fairness.py
        if (next.size() > cap) {   // keep an evenly spread subset
            std::vector<BotState> keep;
            for (size_t i = 0; i < cap; ++i) keep.push_back(next[i * next.size() / cap]);
            // Also keep every grounded state (a handful): sliding under a vine needs them.
            for (const BotState& s : next)
                if (s.p.grounded && !std::binary_search(keep.begin(), keep.end(), s)) keep.push_back(s);
            std::sort(keep.begin(), keep.end());
            next.swap(keep);
        }
        frontier.swap(next);
    }
    // Report the chunks around where the bot got stuck.
    int col = 0;
    const int stuckCol = (int)(cam >> 16) / TILE + MIA_SCREEN_X / TILE;
    for (int i = 0; i < l.historyCount(); ++i) {
        const Chunk& c = assets::kChunks[l.history(i)];
        if (col + c.width > stuckCol - 30 && col < stuckCol + 5)
            printf("  chunk %-16s cols %d..%d%s\n", c.name, col, col + c.width - 1,
                   (stuckCol >= col && stuckCol < col + c.width) ? "   <-- stuck here" : "");
        col += c.width;
    }
    printf("  stuck at col %d, speed %.2f px/tick\n", stuckCol, speedAt((int)(cam >> 16)) / 65536.0);
    return false;
}

void test_bot_survives_20_runs_of_5000m() {
    for (uint32_t seed = 1; seed <= 20; ++seed) {
        int reached = 0;
        char msg[64];
        snprintf(msg, sizeof msg, "seed %u stuck at %d m", (unsigned)seed, reached);
        const bool ok = botSurvives(seed * 7919u, 5000, reached);
        snprintf(msg, sizeof msg, "seed %u stuck at %d m", (unsigned)seed, reached);
        TEST_ASSERT_TRUE_MESSAGE(ok, msg);
    }
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_same_seed_same_sequence);
    RUN_TEST(test_buffer_never_runs_dry);
    RUN_TEST(test_safe_start);
    RUN_TEST(test_tiers_unlock_by_distance);
    RUN_TEST(test_pool_drops_pickups_before_hazards);
    RUN_TEST(test_hazards_never_lost_in_real_runs);
    RUN_TEST(test_bot_survives_20_runs_of_5000m);
    return UNITY_END();
}
