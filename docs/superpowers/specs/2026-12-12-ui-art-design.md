# UI art: font, logo, top bar, cards and buttons

Date: 2026-12-12
Branch: `detailed-art` (follows the detailed-art work)

## Goal

Bring every piece of on-screen text and interface up to the standard of the
new detailed game art: the title screen, the top bar (score, lives, metres,
pause), the pause and game-over cards, the slide hint and the touch
calibration screen.

## Decisions

| Question | Decision |
|---|---|
| Scope | Title screen, top bar, pause and game-over cards, slide hint, calibration screen |
| Title | A drawn logo image with a little life: a sparkle that glints across the letters and strawberries that bob |
| Font | Rounded and bubbly, with a dark outline and a top-to-bottom shade; regular (about 9 px tall) and heading (about 16 px tall) |
| Top bar | Garden themed: a wooden plank strip with a leafy vine along its bottom edge |
| Cards and buttons | Cream paper cards with rounded corners and a leafy vine at two corners; glossy strawberry-red buttons that press down |
| Approach | A UI kit of images in the art pipeline (approach A), repaintable like the rest of the art |

## Non-goals

- No change to gameplay, physics, scoring or the touch areas. Every rect in
  `src/game/ui.h` and the pause and slide zones keep their logical position
  and size; the art is drawn to fit them.
- Taps still fire on release, exactly as today.
- No change to the top bar's height (`kHudH` = 32 screen px) or the playfield.
- No sound changes.

## 1. Look

### Shared pieces

- **Font.** Upper case letters, digits and the punctuation the game uses
  (`' ! - = . , : / ? %` and space). Lower case is drawn as upper case, as
  today. Two sizes: regular, about 9 px tall, and heading, about 16 px tall.
  Each letter has a 1 px dark outline and a light-to-dark shade from top to
  bottom. Three colours: white, gold and red.
- **Buttons.** Glossy strawberry-red with a white highlight along the top and
  a darker lower lip. While a finger is held on a button it draws pressed:
  shifted down 2 px with the lip hidden. Labels use the regular font in white.
- **Icon buttons.** The pause and sound buttons are rounded pills that fill
  their existing touch rects, with an icon instead of a label.
- **Cards.** Cream paper with rounded corners, a soft shadow on the bottom and
  right edges, and a small leafy vine curling around the top-left and
  bottom-right corners. Any size, built from corner and edge pieces.

### Top bar

A 320×32 wooden plank strip with grain and nail heads and a thin leafy vine
along its bottom edge. Left to right: a strawberry icon and the score; three
detailed hearts with a shine (a lost heart is an empty dark outline); a flag
icon and the metres; the pause icon button at the far right (only while
playing, as today). Numbers use the regular font: score in white, metres in
gold.

### Title screen

- The logo across the top: "MIA'S" large, "STRAWBERRY ADVENTURE" underneath,
  with strawberries and leaves built into the design. About 280×72 px.
- Every 3 seconds (90 ticks) a sparkle travels across the letters along a
  fixed path, taking about half a second. Two strawberries in the logo are
  separate sprites that bob 1–2 px on a slow cycle.
- "BEST 4200" under the logo with a trophy icon, in gold.
- The START button in the new button style, in its current rect.
- The sound button: an icon button with a speaker icon, crossed out when
  muted, replacing the "SND"/"MUTE" text.
- "TAP = JUMP" and "HOLD BOTTOM-LEFT = SLIDE" on a small paper strip at the
  bottom, in the regular font.

### Pause and game over

- **Pause:** a card with a "PAUSED" heading and the RESUME button.
- **Game over:** a card with a "GAME OVER" heading, or a blinking gold "NEW
  HIGH SCORE!"; the score in the heading font; rows for distance, berries and
  best, each with an icon (flag, strawberry, trophy); the RETRY and TITLE
  buttons.

### Slide hint

Shown during the first run, as today. The dotted zone outline stays; "SLIDE"
is in the new font with a small down-arrow icon.

### Calibration screen

The garden sky as the background, the instructions on a card in the new font
("TOUCH SETUP", "TAP THE CENTRE OF EACH TARGET", "USE A FINGERNAIL OR
STYLUS", and the "THANKS!" and "THAT DIDN'T LINE UP - LET'S TRY AGAIN"
messages), and the targets drawn
as ring-and-cross markers (a pending colour and a done colour). The flow,
timing and maths of calibration don't change.

## 2. Architecture

### Palette banks

| Bank | Name | Contents | Kind |
|---|---|---|---|
| 12 | ui | cards, buttons, top bar, icons | `all` |
| 13 | font | both font sizes | `all` |
| 14 | logo | logo, logo strawberries, title sparkle | `all` |
| 15 | | spare | |

Bank 0 stays for the remaining plain fills (slide-hint dots, background
fills). The bank-0 `heart`, `pause_icon` and `logo_berry` images are replaced
by the UI kit and removed.

### Font (`src/gfx/font.h/.cpp`, rewritten)

- Each size is one image sheet with one character per cell, in a character
  order listed in `assets.json` (`"chars"`). png2c measures each character's
  width (rightmost non-empty column + 1) and emits it with the sheet; a space
  gets a fixed width. png2c refuses a sheet whose cell count doesn't match the
  character list.
- Glyphs are painted with the white fill colours (bank 13, colours 1–3),
  outline 15. Gold and red are colours 4–6 and 7–9: drawing in gold or red
  adds 3 or 6 to fill colours 1–3 and leaves every other colour alone.
- Interface:

  ```cpp
  struct Font { const Image4* sheet; const char* chars; const uint8_t* widths;
                int spacing; int spaceWidth; };
  enum class TextColour : uint8_t { White, Gold, Red };
  extern const Font kFontRegular, kFontHeading;
  int textWidth(const char* text, const Font& f);
  int drawText(IndexStrip& s, int x, int y, const char* text, const Font& f,
               TextColour c);   // returns the x after the text
  ```

  Coordinates are screen pixels. Characters not in the font are skipped.
- The old 3×5 font and `drawTextShadow` are removed. The FPS overlay uses the
  regular font.

### Widgets (`src/game/widgets.h/.cpp`, new)

UI drawing moves out of `scene.cpp` into widgets that take logical rects
(from `ui.h`) and draw in screen pixels:

```cpp
void drawCard(IndexStrip& s, int x, int y, int w, int h);               // logical
void drawButton(IndexStrip& s, const Rect& r, const char* label, bool pressed);
void drawIconButton(IndexStrip& s, const Rect& r, int icon, bool pressed);
void drawHudBar(IndexStrip& s);
void drawIcon(IndexStrip& s, int icon, int x, int y);                   // screen
```

Icons are frames of one `icons` sheet (heart full, heart empty, strawberry,
flag, trophy, pause, speaker, speaker muted, down arrow). Cards and buttons
are built from small pieces (corners, edges, fills) so any size works; the
pieces are frames of a `ui` sheet.

### Pressed buttons

`InputFrame` gains `bool touching` and `Point touch` (the current touch
position in logical pixels while a finger is down). A button draws pressed
when `touching` and `touch` is inside its rect. The scene marks the top bar
dirty when the pause button's pressed state changes.

### Title logo

`logo` is one image. `logo_sparkle` (a few frames) is drawn along a fixed
path over the letters during the first 15 ticks of every 90-tick cycle.
`logo_berry` (bank 14) is drawn at two fixed points with a 1–2 px bob. All
timing comes from `Game::tick()`, so screenshots are repeatable.

### Calibration

A `CalibrationScene` (in `src/game/`, hardware independent) draws the sky,
the card, the text for the current step and the targets. `hal::runCalibration`
keeps its logic and replaces its direct display calls with "update the scene
and render a frame" through the strip renderer.

### Art generators

`tools/art/font.py`, `tools/art/ui.py` and `tools/art/logo.py`, run by
`tools/make_placeholder_art.py` like the other generators. The build checks
(frame counts, sizes) cover the new sheets.

## 3. Testing

- Font: widths measured from a sample sheet; `textWidth` matches the pixels
  drawn; gold and red change only fill colours 1–3; unknown characters are
  skipped; png2c rejects a sheet whose cell count doesn't match `chars`.
- Widgets: cards at small and odd sizes draw without gaps or writes outside
  the card; buttons draw pressed only while a touch is inside them.
- Input: a held touch reports its position; taps still fire only on release
  (existing tests unchanged).
- Screenshots: the existing ones are refreshed, plus calibration, a pressed
  button, and a new-high-score game over. Title frames at fixed ticks show the
  sparkle and the bob.

## 4. Order of work

Each step ends with screenshots shown to the user before its art is
committed.

1. Font: generator, png2c support, renderer; all text switches to it.
2. UI kit: cards, buttons, icons and the top bar, in pause, game over and the
   top bar.
3. Title: logo, sparkle, bobbing strawberries, layout, the sound icon button.
4. Calibration screen through the renderer; slide hint.
5. Docs, full test run, speed and colour check on the board.

## 5. Budgets

- Flash: about 25–30 KB more (today 36% of 1.25 MB used).
- Frame time: the worst frame stays under 28 ms (today 22.5 ms). The top bar
  is still redrawn only when it changes.
