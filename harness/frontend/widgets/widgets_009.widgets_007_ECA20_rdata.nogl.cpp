// .rdata const objects this TU reads from memory, compiled without /GL so LTCG cannot fold them into the
// expression (esc203; a /GL definition is folded like a literal, esc150). esc208: every positive degree-to-radian
// multiply in the game reads pi/180 from 0x3A1248 (180.0f/720.0f * pi/180 stays two multiplies).
#include "frontend/feicons.h"
extern const float g_k3A1248 = 0.017453292f;  // 0x003A1248 pi/180
