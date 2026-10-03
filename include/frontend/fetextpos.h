// Text-sprite metrics of the 2D library (render2d_005): positions inside a laid-out text sprite.
// (p6_fe: added; placeholder names.) Both take the sprite on the stack; LTCG-internal (custom
// register) conventions, declared __stdcall (callee-pop) with the hidden register arguments.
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
