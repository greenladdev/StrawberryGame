## ADDED Requirements

### Requirement: Authored level chunks
Level content SHALL be written as ASCII tile-map chunks, each 8–24 columns wide and 7 rows tall. Each chunk SHALL have a header giving its difficulty tier (1–5; 0 for the single start chunk). Entry and exit ground heights SHALL be worked out from the first and last columns. Each chunk SHALL start and end with 2 flat, hazard-free ground columns. A build step SHALL convert chunks into flash-resident C data. Any unknown tile character SHALL fail the build.

#### Scenario: Chunk conversion
- **WHEN** a valid chunk file is added to the chunk source folder and the firmware is built
- **THEN** the chunk is available to the generator without hand-written code

#### Scenario: Invalid chunk
- **WHEN** a chunk contains an unrecognised tile character or is the wrong height
- **THEN** the build fails with a message naming the file, row and column

### Requirement: Fairness validation
A build-time checker SHALL simulate Mia's jump physics, using the same integer maths as the game, and SHALL reject any chunk, or any allowed pair of neighbouring chunks, that can't be cleared without losing a life. Each chunk SHALL be checked at the slowest speed at which its tier can appear, at the maximum speed and at the midpoint, and at two sub-tile starting offsets (0 and 8 px). The checker SHALL only let inputs change every 2 ticks, so no route may need frame-perfect timing. The check SHALL confirm that:
- every gap fits within one single-jump distance;
- every step up fits within one single-jump height;
- every hazard can be jumped or slid under, with enough ground to land and jump again before the next one.

Hanging vines SHALL appear from tier 1, so sliding is needed early in every run, and in combinations with other hazards in higher tiers.

#### Scenario: Impossible gap rejected
- **WHEN** a chunk has a gap that Mia can't clear at the slowest speed its tier can appear at
- **THEN** the build fails and names the chunk and the gap

#### Scenario: Impossible join rejected
- **WHEN** chunk A's exit height and chunk B's entry height differ by more than one single-jump height
- **THEN** the checker marks that A→B pair as not allowed, and the generator never places them next to each other

#### Scenario: Valid chunks pass
- **WHEN** all chunks and allowed pairs can be cleared
- **THEN** the checker passes and writes the table of allowed neighbours used by the generator

### Requirement: Endless streamed generation
The generator SHALL keep a ring buffer of at least 24 tile columns filled ahead of the camera. It SHALL pick each next chunk with a seeded pseudo-random number generator, choosing only from chunks that are allowed after the previous chunk and whose tier is no higher than the current difficulty tier. The level SHALL never run out while the game is running.

#### Scenario: Buffer never runs dry
- **WHEN** the game runs at maximum scroll speed for 10 minutes
- **THEN** the tiles at the right edge of the screen are always already generated

#### Scenario: Reproducible seed
- **WHEN** the generator is started twice with the same seed in the desktop test build
- **THEN** it produces the same sequence of chunks both times

#### Scenario: Varied runs
- **WHEN** two runs start on the device
- **THEN** they use different seeds and the opening chunk sequences differ

#### Scenario: Safe start
- **WHEN** a new run begins
- **THEN** the first 2 screens are flat ground with only pickups and no hazards

### Requirement: Difficulty tiers by distance
The highest chunk tier allowed SHALL go up by one every 500 metres, starting at tier 1 and capped at tier 5. Lower-tier chunks SHALL stay in the pool so there is variety.

#### Scenario: Tier increase
- **WHEN** distance passes 500 metres
- **THEN** tier-2 chunks start to appear, and tier-1 chunks can still be chosen

#### Scenario: Tier cap
- **WHEN** distance passes 2000 metres
- **THEN** the maximum tier is 5 and stays at 5

### Requirement: Entity spawning from chunks
Hazards and pickups defined in a chunk SHALL be spawned from a fixed pool of 16 entities when their column comes within 12 columns (about one screen) of the camera. (Spawning when a column enters the ring buffer, which runs about 2.5 screens ahead, could need more than 16 entities at once.) They SHALL be removed when they scroll off the left edge of the screen. If the pool is full, a pickup SHALL be dropped before any hazard is dropped.

#### Scenario: Entity lifecycle
- **WHEN** a slug's column comes within one screen of the camera and later scrolls off the left edge
- **THEN** the slug takes a pool slot while it is in play and frees the slot after leaving the screen

#### Scenario: Pool full
- **WHEN** spawning would need more than 16 active entities
- **THEN** pickups are dropped before hazards, and no hazard in a chunk that passed the fairness check is lost
