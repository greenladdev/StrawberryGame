## ADDED Requirements

### Requirement: Panel auto-detection
The firmware SHALL detect at boot whether the display is an ST7789 or an ILI9341 by reading the panel ID over SPI, and SHALL configure the matching driver, colour inversion and colour order. If detection fails, it SHALL fall back to ST7789. A `CYD_PANEL` build flag SHALL override detection when set.

#### Scenario: ST7789 board detected
- **WHEN** the device boots on a USB-C + micro-USB ("2USB") board whose panel answers `RDDID` with `0x85 0x85 0x52`
- **THEN** the ST7789 driver is used and a red/green/blue test pattern shows correct, non-inverted colours

#### Scenario: ILI9341 board detected
- **WHEN** the device boots on a board whose panel answers `RDID4` with `0x9341`
- **THEN** the ILI9341 driver is used and the test pattern shows correct colours

#### Scenario: Unreadable panel ID
- **WHEN** neither ID read returns a recognised value
- **THEN** the firmware configures the ST7789 driver and logs a warning on the serial console

#### Scenario: Build flag override
- **WHEN** the firmware is built with `-DCYD_PANEL=ILI9341`
- **THEN** the ILI9341 driver is used without probing the panel

### Requirement: Landscape 160×120 logical display at 2× scale
The renderer SHALL present a 160×120 logical pixel grid in landscape orientation, drawing each logical pixel as a 2×2 block filling the full 320×240 panel, with no mixed pixel sizes.

#### Scenario: Single logical pixel
- **WHEN** the game draws one logical pixel at logical coordinate (10, 5)
- **THEN** exactly the four panel pixels (20–21, 10–11) change colour

#### Scenario: Orientation
- **WHEN** the device is held with the USB ports on the side that its landscape orientation puts at the bottom (decided during hardware bring-up)
- **THEN** the title text reads left-to-right and is the right way up

### Requirement: Indexed colour with swappable palettes
All game graphics SHALL be stored as 4-bit indexed images and drawn through a 16-entry RGB565 palette. The renderer SHALL support switching the active palette and smoothly blending between two palettes. Palette indices reserved for Mia (12–15) SHALL NOT change between setting palettes.

#### Scenario: Setting palette swap
- **WHEN** the active palette changes from "garden" to "sunset"
- **THEN** background and tile colours change in the next frame without any asset data being reloaded

#### Scenario: Palette fade
- **WHEN** a palette fade lasting 1 second is started
- **THEN** each frame during that second shows colours interpolated between the two palettes, and the final frame matches the target palette exactly

#### Scenario: Mia's colours stay constant
- **WHEN** the setting palette changes
- **THEN** Mia's hair, skin and clothing colours stay the same

### Requirement: Layered parallax scrolling
The renderer SHALL compose each frame from back to front: sky, far parallax layer, mid parallax layer, foreground tilemap, entities (including Mia), then HUD. The far layer SHALL scroll at ¼ of the camera speed, the mid layer at ½, and the tilemap at full speed. Scrolling SHALL move in whole logical pixels.

#### Scenario: Parallax ratios
- **WHEN** the camera moves 8 logical pixels to the right
- **THEN** the tilemap shifts 8 logical pixels left, the mid layer 4, the far layer 2, and the sky does not shift

#### Scenario: Layer order
- **WHEN** Mia overlaps a foreground tile and the HUD
- **THEN** Mia is drawn over the tile and the HUD is drawn over Mia

### Requirement: Memory-bounded strip rendering
The renderer SHALL NOT allocate a full-screen frame buffer. It SHALL render each frame in horizontal strips through two alternating RGB565 strip buffers, so that DMA transfer of one strip overlaps with composing the next. The total renderer buffer memory SHALL NOT exceed 64KB.

#### Scenario: Memory budget
- **WHEN** the game is running in the play state
- **THEN** the renderer's buffers total no more than 64KB, and at least 80KB of heap remains free

#### Scenario: No partial frames visible as flicker
- **WHEN** the game scrolls continuously for 60 seconds
- **THEN** no layer is ever visibly missing or blank within a frame (no flicker from clear-then-draw)

### Requirement: Frame rate
The game SHALL keep a steady 30 frames per second during play on the ST7789 development board, including at maximum scroll speed with a full set of entities on screen.

#### Scenario: Sustained frame rate
- **WHEN** the game runs at maximum scroll speed with 16 active entities for 60 seconds, with the frame-time overlay enabled
- **THEN** at least 99% of frames finish within 33.3ms

#### Scenario: Frame-time overlay
- **WHEN** the firmware is built with the debug overlay flag
- **THEN** current FPS and worst-case frame time are shown in a corner of the screen

### Requirement: HUD and bitmap text
The renderer SHALL draw a HUD showing the current score, the number of lives remaining, and the distance travelled, using a pixel bitmap font at logical resolution. The HUD band SHALL be redrawn only when its contents change.

#### Scenario: Score update
- **WHEN** Mia collects a strawberry
- **THEN** the HUD score shows the new value in the next frame

#### Scenario: HUD unchanged
- **WHEN** no HUD value changes between two frames
- **THEN** the HUD band is not sent to the display in the second frame
