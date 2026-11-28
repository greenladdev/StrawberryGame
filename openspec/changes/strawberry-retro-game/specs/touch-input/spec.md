## ADDED Requirements

### Requirement: Touch sampling and filtering
The firmware SHALL sample the XPT2046 touch controller at a rate of at least 100Hz in a task independent of rendering. It SHALL ignore readings below a pressure threshold, and SHALL smooth positions with a median-of-3 filter. Touch-downs closer together than 60ms SHALL be treated as one touch (debounce).

#### Scenario: Light accidental contact
- **WHEN** the screen is brushed with pressure below the threshold
- **THEN** no touch event is generated

#### Scenario: Contact bounce
- **WHEN** a single press produces a release and a second contact within 60ms
- **THEN** exactly one touch-down event is generated

#### Scenario: Sampling independent of rendering
- **WHEN** a frame takes longer than usual to render
- **THEN** touch samples are still collected at 100Hz or more, and no touch-down or release is lost

### Requirement: Touch calibration
The firmware SHALL convert raw touch readings to logical screen coordinates using calibration values. It SHALL ship with default values that suit the ESP32-2432S028R. It SHALL run a 4-point calibration screen on first boot (when no calibration is stored) or when the BOOT button is held during power-up, and SHALL save the result.

#### Scenario: First boot
- **WHEN** the device boots with no stored calibration
- **THEN** the calibration screen asks the player to tap 4 corner targets in turn, then saves the values and continues to the title screen

#### Scenario: Calibration accuracy
- **WHEN** calibration is complete and the player taps the centre of an on-screen target 8×8 logical pixels in size
- **THEN** the reported position falls inside that target

#### Scenario: Forced recalibration
- **WHEN** the BOOT button is held while the device powers up
- **THEN** the calibration screen runs even if calibration is already stored

### Requirement: In-game action mapping
During play, the screen SHALL be divided into a slide zone (the bottom-left quarter: the left half of the screen width and the bottom half of its height) and a jump zone (everywhere else). Input SHALL be turned into game actions as follows:
- A touch-down in the jump zone SHALL produce a **jump-press** action, and the matching release SHALL produce a **jump-release** action.
- Holding in the slide zone SHALL produce **slide-held** for as long as the touch stays down, and releasing SHALL end it.
- A touch that starts in one zone SHALL keep that zone's meaning until released, even if the finger moves into the other zone.

Swipe gestures SHALL NOT be recognised.

#### Scenario: Jump fires on touch-down
- **WHEN** the player touches the jump zone
- **THEN** a jump-press action is delivered at the next game tick, without waiting for release

#### Scenario: Input latency
- **WHEN** the player touches the jump zone
- **THEN** Mia's jump begins on screen within 50ms of the physical touch

#### Scenario: Slide while held
- **WHEN** the player presses and holds the slide zone for 1 second
- **THEN** slide-held is active for the whole second and ends on release

#### Scenario: Finger drifts across zones
- **WHEN** a touch starts in the slide zone and the finger moves into the jump zone
- **THEN** the action stays slide-held, and no jump-press is generated

### Requirement: Menu tap handling
On non-play screens (title, game over, calibration), a tap SHALL count as a complete press and release within 500ms. Buttons SHALL respond only to taps that both start and end inside the button.

#### Scenario: Start game
- **WHEN** the player taps the "Start" area on the title screen
- **THEN** a new game begins

#### Scenario: Cancelled press
- **WHEN** the player presses a button, slides off it and releases outside it
- **THEN** no button action happens
