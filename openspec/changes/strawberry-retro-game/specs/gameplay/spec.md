## ADDED Requirements

### Requirement: Game state machine
The game SHALL have the states CALIBRATE, TITLE, PLAYING, PAUSED and GAME_OVER, with these transitions:
- boot → CALIBRATE (when calibration is needed) → TITLE
- boot → TITLE (otherwise)
- TITLE → PLAYING (tap Start)
- PLAYING ↔ PAUSED (tap the pause icon / tap Resume)
- PLAYING → GAME_OVER (no lives left)
- GAME_OVER → PLAYING (tap Retry)
- GAME_OVER → TITLE (tap Title)

#### Scenario: Start a run
- **WHEN** the player taps Start on the title screen
- **THEN** a new run begins with score 0, distance 0, 3 lives, and the garden setting

#### Scenario: Pause and resume
- **WHEN** the player taps the pause icon during play, then taps Resume
- **THEN** the game freezes while paused, and resumes from exactly the same state

#### Scenario: Retry after game over
- **WHEN** the player taps Retry on the game-over screen
- **THEN** a new run starts immediately, without returning to the title screen

### Requirement: Title screen
The title screen SHALL show the game title "Mia's Strawberry Adventure", an animated Mia, the saved high score, a Start button, a mute toggle, and a control hint showing "tap = jump" and "hold bottom-left = slide".

#### Scenario: Title contents
- **WHEN** the title screen is shown
- **THEN** the title text, Mia's run animation, high score, Start button, mute toggle and control hint are all visible

### Requirement: Mia the player character
The player character SHALL be Mia: a girl with brown hair in a pigtail and no hat, drawn as a 16×24 logical-pixel sprite. Mia SHALL stay at a fixed horizontal screen position (about one quarter of the way across from the left) while the world scrolls past. She SHALL have animations for running (with a bouncing pigtail), jumping up, falling, double-jumping, sliding and being hurt.

#### Scenario: Running animation
- **WHEN** Mia is on the ground and not sliding
- **THEN** the run animation loops, and its speed matches the scroll speed

#### Scenario: Animation reflects state
- **WHEN** Mia is moving upward, falling, double-jumping, sliding or hurt
- **THEN** the matching animation is shown

### Requirement: Runner physics
Mia's movement SHALL use a fixed 30Hz simulation step with fixed-point maths, so the same inputs always produce the same motion on the device and on the desktop test build. Physics SHALL include:
- gravity;
- a variable-height jump: holding extends it up to a maximum height, and releasing early cuts the upward speed;
- one double jump per time in the air;
- sliding, which lowers Mia's hurtbox to half height while held on the ground.

#### Scenario: Short hop vs full jump
- **WHEN** the jump is released straight away, compared with when it is held until the peak
- **THEN** the short hop's peak height is no more than 50% of the full jump's peak height

#### Scenario: Double jump
- **WHEN** the player presses jump once on the ground and again while in the air
- **THEN** Mia makes a second jump in mid-air; a third press before landing has no effect

#### Scenario: Deterministic simulation
- **WHEN** the same timed sequence of inputs is replayed in the desktop test build twice
- **THEN** Mia's position is identical on every tick in both runs

#### Scenario: Slide under a bird
- **WHEN** Mia slides on the ground as a low-flying bird passes at head height
- **THEN** no collision with the bird is registered

#### Scenario: Slide under a hanging vine
- **WHEN** Mia slides on the ground under a hanging vine
- **THEN** no collision is registered, whereas standing or jumping at any height into the vine costs a life

### Requirement: Tile collision
Mia SHALL land on and run along ground and platform tiles. Platforms SHALL be one-way: Mia jumps up through them and lands on top. Gaps that go to the bottom of the screen SHALL be pits. Falling into a pit, or running into the side of a ground wall, SHALL cost one life. Mia SHALL then reappear floating near the top of the screen until there is ground below her, then drop onto it with temporary invulnerability.

#### Scenario: Landing on a platform
- **WHEN** Mia falls onto the top of a platform tile
- **THEN** she lands on its top surface and keeps running

#### Scenario: Falling into a pit
- **WHEN** Mia falls below the bottom of the screen
- **THEN** one life is lost, and Mia floats until there is ground beneath her, then drops onto it with invulnerability

#### Scenario: Running into a wall
- **WHEN** Mia runs into the side of a ground step taller than her feet
- **THEN** one life is lost and she respawns the same way as after a pit

#### Scenario: Jumping through a platform
- **WHEN** Mia jumps up from below a platform
- **THEN** she passes through it and can land on its top

### Requirement: Hazards and lives
Slugs, birds, brambles, puddles, hanging vines, beetles, bees and dragonflies SHALL be hazards. A hanging vine SHALL reach from above the top of the screen down to just above a sliding Mia's head, so it can only be passed by sliding. Beetles, bees and dragonflies SHALL move: each SHALL start moving when it reaches the right edge of the screen, and from then on its position SHALL depend only on the time since it started, so the fairness check can replay it. A beetle SHALL crawl left along the ground, a dragonfly SHALL fly left at head height, and a bee SHALL bob in place between ground level and above a standing Mia's head. Beetles and dragonflies SHALL travel a limited distance so they stay within their own chunk. Touching a hazard while not invulnerable SHALL cost one life and SHALL give 2 seconds of invulnerability, during which Mia blinks. The run SHALL end when lives reach zero. Mia's hurtbox SHALL be smaller than her sprite and SHALL NOT include her pigtail.

#### Scenario: Hit by a hazard
- **WHEN** Mia touches a slug while not invulnerable
- **THEN** lives go down by one, the hit sound plays, and Mia blinks and is invulnerable for 2 seconds

#### Scenario: Insect starts moving as it appears
- **WHEN** a beetle's cell reaches the right edge of the screen
- **THEN** the beetle starts crawling left towards Mia and stops after 4 tiles

#### Scenario: Run under a high bee
- **WHEN** Mia runs past a bee while it is at the top of its bob
- **THEN** no collision with the bee is registered

#### Scenario: Invulnerability
- **WHEN** Mia touches a hazard while invulnerable
- **THEN** no life is lost

#### Scenario: Pigtail overlap
- **WHEN** only Mia's pigtail pixels overlap a hazard sprite
- **THEN** no hit is registered

#### Scenario: Last life lost
- **WHEN** Mia loses her last life
- **THEN** the game moves to GAME_OVER after a short (≤ 1.5 second) defeat animation

### Requirement: Pickups and scoring
The score SHALL be the sum of distance points (1 point per metre, where 1 metre = 16 logical pixels) and pickup points: seed = 10, strawberry = 50, golden strawberry = 250. Pickup collision boxes SHALL be larger than their sprites. Collecting 5 strawberries in a row without being hit SHALL double the points for the next pickup (streak bonus).

#### Scenario: Collecting a strawberry
- **WHEN** Mia's body overlaps a strawberry's pickup box
- **THEN** the strawberry disappears with a sparkle effect, 50 points are added, and the pickup sound plays

#### Scenario: Golden strawberry
- **WHEN** Mia collects a golden strawberry
- **THEN** 250 points are added and the RGB LED flashes gold

#### Scenario: Streak bonus
- **WHEN** Mia collects 5 strawberries in a row without being hit, then collects another pickup
- **THEN** that pickup scores double

### Requirement: Difficulty progression
Scroll speed SHALL go up from 1.5 to 3.5 logical pixels per tick in a straight line over the first 3000 metres, then stay at 3.5. The setting SHALL change every 1000 metres, in this order: garden → strawberry field → greenhouse → sunset → back to garden. Each change SHALL use a 1-second palette fade.

#### Scenario: Speed ramp
- **WHEN** distance reaches 1500 metres
- **THEN** scroll speed is 2.5 logical pixels per tick, within rounding

#### Scenario: Speed cap
- **WHEN** distance passes 3000 metres
- **THEN** scroll speed stays at 3.5 logical pixels per tick

#### Scenario: Setting change
- **WHEN** distance crosses 1000 metres
- **THEN** the setting fades from garden to strawberry field over 1 second

### Requirement: Game-over screen
The game-over screen SHALL show the final score, the distance, the number of strawberries collected, and the high score. It SHALL clearly show "New high score!" when the record was beaten, and SHALL offer Retry and Title buttons.

#### Scenario: New high score
- **WHEN** a run ends with a score higher than the saved high score
- **THEN** "New high score!" is shown and the new value is saved

#### Scenario: No new high score
- **WHEN** a run ends with a score at or below the saved high score
- **THEN** the final score and the existing high score are both shown, with no "New high score!" message
