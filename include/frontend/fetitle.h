// Sprite records and layout globals of the title widget CB3HeadingComponent (widgets/heading.cpp,
// 0xC7C60-0xC9870).
#ifndef FRONTEND_FETITLE_H
#define FRONTEND_FETITLE_H

#include "frontend/feicons.h"           // CFeSpriteDef
#include "core/vec2.h"

#include "frontend/fetextures.h"        // g_medalTextures: gold, silver, bronze

// The two sprite draw callbacks.
void FeArrowDraw(CFeSpriteDef *spr, void *ctx);         // 0xC7CF0 the medal
void FeTitleBackDraw(CFeSpriteDef *spr, void *ctx);     // 0xC7FF0 the band behind the title

// A sprite record of this widget: the medal, which can turn (0xC7C60), or the band behind the title (0xC7F10).
struct CFeTitleSprite : CFeSpriteDef
{
    // 0xC7C60: this and colour on the stack (ret 8), size=ECX, pivot=EDX, anchor=ESI, texture=EDI,
    // angle=XMM0. A textured rect that keeps the texture at +0x20 and the angle at +0x24.
    void SetupArrow(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour,
                    struct CTexture *texture, float angle);
    // 0xC7F10: this=EAX, pivot=ECX, anchor=EDX; the band, 640 x 128 (1 / size in +0x20).
    void SetupFull(const CVec2 *anchor, const CVec2 *pivot);
};

#endif
