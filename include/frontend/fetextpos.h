// The lines of a laid-out table (CFeGrid) of the 2D library (render2d/sprites): where each is. Despite their names the two
// know nothing of characters. Both take the sprite on the stack and must stay __stdcall.
#ifndef FRONTEND_FETEXTPOS_H
#define FRONTEND_FETEXTPOS_H

#include "frontend/feicons.h"

// 0x1C3380: the top-left of line `index` (sprite and out on the stack, index in EDI,
// ret 8; returns `out`).
CVec2 * __stdcall FeTextCharPos(CFeSpriteDef *text, CVec2 *out, int index);
// 0x1C34A0: the size of line `index` (out=EAX, index=EDX, sprite on the
// stack, ret 4; returns `out`).
CVec2 * __stdcall FeTextCharSize(CFeSpriteDef *text, CVec2 *out, int index);

#endif
