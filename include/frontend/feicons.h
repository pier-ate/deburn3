// Front-end icon textures (render_007). Names are placeholders.
#ifndef FRONTEND_FEICONS_H
#define FRONTEND_FEICONS_H

#include "render/twod.h"
#include "core/vec4.h"


enum { FEICON_MISSING = 167 };          // 0x4646B4

extern C2DTexture *g_feIconTextures[];  // 0x00464418
extern int       g_feIconRemap[];       // 0x0039EA68 (kind 2: id -> icon)

// 0xF91D0: the icon for id (-1 = none) in one of four sets (id=EAX, kind=ECX).
C2DTexture *GetFeIcon(int id, int kind);

// A front-end sprite record as the set-up helpers fill it (0xF9240, 0xF9320, 0xF9C00).
struct CFeSpriteDef;
typedef void (*PFN_FeSpriteDraw)(CFeSpriteDef *spr, void *ctx);
struct CFeSpriteDef
{
    CVec2            pos;               // +0x00 top-left (anchor - pivot * size)
    CVec2            size;              // +0x08
    CVec4            colour;            // +0x10
    CVec2            invSize;           // +0x20
    int              m_28;              // +0x28 (text: string; icon: texture)
    union {
        float        m_2C;              // +0x2C (text sprites)
        struct {
            unsigned char mode;         // +0x2C (icons: 0xF for kind 1)
            unsigned char kind;         // +0x2D
            unsigned char id;           // +0x2E
            unsigned char m_2F;         // +0x2F
        };
    };
    unsigned char    m_30;              // +0x30
    unsigned char    m_31;              // +0x31
    char             m_32[0x3C - 0x32];
    PFN_FeSpriteDraw draw;              // +0x3C

    // 0xF9C00 (render_010): this on the stack, size=ECX, pivot=EDX, anchor=ESI, ret 0xC.
    // (With the pointers declared after a/b, LTCG passes this in EAX and anchor on the stack.)
    void SetupText(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int a, float b);
    // 0xF9240 (render_007): this/anchor/colour/flag on the stack (ret 0x10), id=EAX, kind=ECX,
    // size=ESI, pivot=EDI.
    void SetupIcon(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int id, int kind,
                   const CVec4 *colour, bool flag);
    // 0xF2140 (render_001): this on the stack, id=ECX, pivot=EDX, anchor=ESI, ret 4.
    void SetupButton(const CVec2 *anchor, const CVec2 *pivot, int id);
};

extern CVec2 g_feButtonSizes[];         // 0x00408BA0 (per button glyph)
void DrawFeButtonSprite(CFeSpriteDef *spr, void *ctx);  // 0xF2220
void DrawFeIconSprite(CFeSpriteDef *spr, void *ctx);    // 0xF9410

extern CVec4 g_feWhite;                 // 0x00557990
void DrawFeTextSprite(CFeSpriteDef *spr, void *ctx);    // 0xF9CE0


// Sprite draw callbacks (render_008): bind an icon texture, then draw the textured quad
// (0xF96F0: sprite=EAX, ctx=ECX). Called through pointers.
struct CFeQuad;
void DrawFeQuad(CFeQuad *quad, void *ctx);              // 0xF96F0
void DrawFeQuadIcon90(CFeQuad *quad, void *ctx);        // 0xF9650 (texture 0x90)
void DrawFeQuadIcon92(CFeQuad *quad, void *ctx);        // 0xF96A0 (texture 0x92)

#endif
