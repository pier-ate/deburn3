// .rdata const objects this TU reads from memory, compiled without /GL so LTCG cannot fold them into the
// expression (esc203; a /GL definition is folded like a literal, esc150). esc208: every positive degree-to-radian
// multiply in the game reads pi/180 from 0x3A1248 (180.0f/720.0f * pi/180 stays two multiplies).
#include "frontend/feicons.h"
extern const float g_k3A1248 = 0.017453292f;  // 0x003A1248 pi/180

// w52b: g_2dTextDraw (0x003A7ADC): Setup 0xE9DA0 reads [0x3A7AE0] (entry 1) from memory per label (`mov edx,[0x3a7ae0]`);
// a /GL definition { 0, 0 } folded to `push 0`. Stub entries here, opaque to LTCG.
static void DrawTextStub0(CFeSpriteDef *, void *) {}
static void DrawTextStub1(CFeSpriteDef *, void *) {}
extern PFN_FeSpriteDraw const g_2dTextDraw[2] = { DrawTextStub0, DrawTextStub1 };
