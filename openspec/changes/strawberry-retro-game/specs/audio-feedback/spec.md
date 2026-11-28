## ADDED Requirements

### Requirement: Chiptune synthesiser
The firmware SHALL play sound through the board's speaker output (GPIO 26) using a software synthesiser with at least two square-wave voices (adjustable duty cycle) and one noise voice, mixed together. Audio SHALL run in its own task and SHALL NOT lower the game's frame rate below 30 FPS.

#### Scenario: Overlapping sounds
- **WHEN** a pickup sound is triggered while the jump sound is playing
- **THEN** both are heard at the same time, without either being cut off

#### Scenario: No frame-rate cost
- **WHEN** sound effects play continuously during play at maximum speed
- **THEN** the frame-rate requirement in display-rendering still holds

### Requirement: Sound effect set
The game SHALL provide distinct sound effects for: jump, double jump, landing (soft), seed pickup, strawberry pickup, golden strawberry pickup, being hit, falling into a pit, game over, new high score, and menu tap. It SHALL also play a short title jingle (no longer than 5 seconds). The game SHALL trigger sounds with a non-blocking call.

#### Scenario: Pickup sound
- **WHEN** Mia collects a strawberry
- **THEN** the strawberry pickup sound starts within one frame

#### Scenario: Non-blocking trigger
- **WHEN** the game triggers a sound effect
- **THEN** the call returns straight away, without waiting for the sound to finish

#### Scenario: Title jingle
- **WHEN** the title screen appears
- **THEN** the title jingle plays once

### Requirement: Mute setting
The title screen SHALL have a mute toggle. While muted, no sound SHALL be output. The mute state SHALL be saved and restored across power cycles.

#### Scenario: Mute
- **WHEN** the player turns mute on and then collects a strawberry
- **THEN** no sound is heard

#### Scenario: Mute persists
- **WHEN** the player turns mute on and power-cycles the device
- **THEN** the game starts muted

### Requirement: Audio fallback
If the multi-voice output path can't be started, the firmware SHALL fall back to single-voice square-wave output on GPIO 26, behind the same sound-effect interface, so the game keeps working.

#### Scenario: Fallback output
- **WHEN** the multi-voice audio backend fails to start
- **THEN** a warning is logged, sound effects play as single-voice tones, and gameplay is unaffected

### Requirement: RGB LED event feedback
The on-board RGB LED SHALL flash briefly for key events: green for a strawberry pickup, gold for a golden strawberry, red for being hit, and pulsing pink for a new high score. It SHALL be off otherwise. LED feedback SHALL be optional and SHALL NOT affect gameplay timing.

#### Scenario: Hit flash
- **WHEN** Mia is hit by a hazard
- **THEN** the LED flashes red for about 200ms, then turns off

#### Scenario: Idle
- **WHEN** no feedback event has happened in the last second
- **THEN** the LED is off
