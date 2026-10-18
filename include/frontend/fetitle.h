// Sprite records and layout globals of the title widget CB3HeadingComponent (widgets/C_vt_003AB490.cpp,
// 0xC7C60-0xC9870). p125_fe.
#ifndef FRONTEND_FETITLE_H
#define FRONTEND_FETITLE_H

#include "frontend/feicons.h"           // CFeSpriteDef
#include "core/vec2.h"

// Runtime-initialised front-end layout floats (.data, written at start-up).
extern float g_fe_570704;               // 0x00570704 screen height
extern float g_fe_57072C;               // 0x0057072C
extern float g_fe_570730;               // 0x00570730 screen width
extern float g_fe_570744;               // 0x00570744
extern float g_fe_570750;               // 0x00570750
extern float g_fe_570754;               // 0x00570754
extern float g_fe_570758;               // 0x00570758
extern float g_fe_570760;               // 0x00570760
extern float g_fe_5707C0;               // 0x005707C0
extern struct CTexture *g_feTexture46468C[];   // 0x0046468C: one texture per arrow direction

// The two sprite draw callbacks of this TU (not decompiled).
void FeArrowDraw(CFeSpriteDef *spr, void *ctx);         // 0xC7CF0
void FeTitleBackDraw(CFeSpriteDef *spr, void *ctx);     // 0xC7FF0

// A sprite record of this widget: the arrow quad (0xC7C60) and the full-screen backdrop (0xC7F10).
struct CFeTitleSprite : CFeSpriteDef
{
    // 0xC7C60: this and colour on the stack (ret 8), size=ECX, pivot=EDX, anchor=ESI, texture=EDI,
    // angle=XMM0. A textured rect that keeps the texture at +0x20 and the angle at +0x24.
    void SetupArrow(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour,
                    struct CTexture *texture, float angle);
    // 0xC7F10: this=EAX, pivot=ECX, anchor=EDX; a screen-sized rect (1 / size in +0x20).
    void SetupFull(const CVec2 *anchor, const CVec2 *pivot);
};

#endif
