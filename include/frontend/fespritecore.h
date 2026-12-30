// CFeSprite: a sprite allocated from a widget's heap layer (only the fields used), and its two 2D-library
// set-up functions (the HUD calls them as CHudSprite::SetImage / SetText).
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
    union
    {
        char       context[0x3C - 0x20];        // +0x20 what the draw callback needs, by its kind; it gets a pointer to here
        struct
        {
            char   m_pad20[0x28 - 0x20];
            float  time;                // +0x28 (animated by some widgets)
        };
    };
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
    // pivot=EDI, uv1=EDX, the rest on the stack (ret 0x18). pivot must stay second.
    void SetImage(const CVec2 *pos, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour,
                  class CGtTexture *texture, const CVec2 *uv0, const CVec2 *uv1, int flags);

    // 0xF68E0 (the HUD's CHudSprite::SetText): lays a string out in this sprite. this and the
    // next seven on the stack (ret 0x20), text=EAX, pivot=ECX.
    void SetText(const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, const CVec4 *colour2, float height, float scale, const unsigned short *text, unsigned char flags, float maxWidth);
};

// SetText's `flags`. Without FETEXT_ONE_COLOUR the letters go from the first colour to the second.
enum
{
    FETEXT_OUTLINE     = 0x01,
    FETEXT_SHADOW      = 0x02,
    FETEXT_ACROSS      = 0x04,          // the colours change from left to right, not from top to bottom
    FETEXT_ONE_COLOUR  = 0x08,
    FETEXT_ITALIC      = 0x10,
    FETEXT_NARROW      = 0x20,          // the letters stand closer together
    FETEXT_KEEP_OFFSET = 0x40           // the first letter keeps the gap that the font has in front of it
};

// The context of a text (SetText).
struct SFeTextTail
{
    const unsigned short *text;         // +0x20
    float                 invWidth;     // +0x24 1 / the string's width (0 when it has none)
    float                 invX;         // +0x28
    float                 invY;         // +0x2C
    unsigned char         colour[3];    // +0x30 colour clamped to 1, as bytes
    unsigned char         flags;        // +0x33
    unsigned char         colour2[3];   // +0x34
    unsigned char         glow;         // +0x37 how strong the glow around the letters is, 0 = none
};

// 0x1C1930 (2D library, render2d/sprites): the plain coloured-quad draw callback of the front
// end and the HUD.
void Draw2DSprite(CFeSprite *spr, void *ctx);

#endif
