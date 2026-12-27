// Text-sprite metrics of the 2D library (render2d/sprites): positions inside a laid-out text sprite.
// Both take the sprite on the stack and must stay __stdcall.
#ifndef FRONTEND_FETEXTPOS_H
#define FRONTEND_FETEXTPOS_H

#include "frontend/feicons.h"

// 0x1C3380: the top-left of character `index` (sprite and out on the stack, index in EDI,
// ret 8; returns `out`).
CVec2 * __stdcall FeTextCharPos(CFeSpriteDef *text, CVec2 *out, int index);
// 0x1C34A0: the size of the text up to character `index` (out=EAX, index=EDX, sprite on the
// stack, ret 4; returns `out`).
CVec2 * __stdcall FeTextCharSize(CFeSpriteDef *text, CVec2 *out, int index);

#endif
