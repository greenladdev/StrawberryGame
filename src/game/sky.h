// The dithered sky gradient (bank 6, colours 1 at the top to 8 at the
// horizon), shared by the game and the calibration screen.
#pragma once
#include <stdint.h>

namespace mia {

// Fills one screen row (320 px) at screen y. The gradient spans `rows` rows
// starting at `top`; rows above `top` get the top colour.
void skyRow(uint8_t* row, int y, int top, int rows);

}  // namespace mia
