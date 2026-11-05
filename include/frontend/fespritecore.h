// CFeSprite: a sprite allocated from a widget's heap layer (only the fields used), and its two 2D-library
// set-up members. Split out of frontend/C_vt_003AB5D8.h (esc230) so that hud/hudwidget.h can forward the
// HUD's names (CHudSprite::SetImage / SetText) to these functions without the scroll-bar widget's header.
#ifndef FRONTEND_FESPRITECORE_H
#define FRONTEND_FESPRITECORE_H

#include "core/vec2.h"
#include "core/vec4.h"

struct CFeSprite;
typedef void (*PFN_FeSpriteFn)(CFeSprite *spr, void *ctx);
struct CFeSprite
{
    CVec2          pos;                 // +0x00
    CVec2          size;                // +0x08
    CVec4          colour;              // +0x10
    char           m_20[0x28 - 0x20];
    float          time;                // +0x28 (animated by some widgets)
    char           m_2C[0x3C - 0x2C];
    PFN_FeSpriteFn draw;                // +0x3C

    // Placement shared by the widgets' set-up code (inlined): anchor - size * pivot.
    void Place(const CVec2 &anchor, const CVec2 &pivot, const CVec2 &sz, const CVec4 &c,
               PFN_FeSpriteFn fn)
    {
        pos = anchor - sz * pivot;
        size = sz;
        colour = c;
        draw = fn;
    }

    // 0x1C19A0 (2D library; the HUD's CHudSprite::SetImage): this on the stack, size=ECX,
    // pivot=EDI, uv1=EDX, the rest on the stack (ret 0x18). Declared in this order (pivot
    // second): with it LTCG homes pivot in EDI like the game, and a stand-in with the plain
    // body matches 0x1C19A0 byte for byte (harness/frontend/widgets/fe_setimage.h). The order
    // used before (pos, colour, texture, uv0, flags, size, pivot, uv1) puts pivot in ESI.
    void SetImage(const CVec2 *pos, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour,
                  struct CTexture *texture, const CVec2 *uv0, const CVec2 *uv1, int flags);

    // 0xF68E0 (the HUD's CHudSprite::SetText): lays a string out in this sprite. this and the
    // next seven on the stack (ret 0x20), text=EAX, pivot=ECX.
    void SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height,
                 float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                 const unsigned short *text);
};

// 0x1C1930 (2D library, render2d_005): the plain coloured-quad draw callback. One declaration for the front
// end and the HUD (esc491: the HUD's `(CHudSprite *, void *)` copy did not resolve in the full link).
void Draw2DSprite(CFeSprite *spr, void *ctx);

#endif
