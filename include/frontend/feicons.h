// Front-end icon textures (render_007). Names are placeholders.
#ifndef FRONTEND_FEICONS_H
#define FRONTEND_FEICONS_H

#include "core/inobject.h"
#include "cg1/twod.h"
#include "core/vec4.h"


enum { FEICON_MISSING = 167,            // 0x4646B4
       FEICON_VEHICLE_FALLBACK = 162 }; // 0x4646A0

#define g_feIconTextures IN_OBJECT(g_carSlots, 0x400, C2DTexture *(*)[])  // 0x00464418
extern int       g_feIconRemap[];       // 0x0039EA68 (kind 2: id -> icon)

// 0xF91D0: the icon for id (-1 = none) in one of four sets (id=EAX, kind=ECX).
C2DTexture *GetFeIcon(int id, int kind);

// 0xF9170: the texture named after the n-th vehicle of class cls (n=EAX, cls on the stack).
C2DTexture *GetVehicleIcon(int n, int cls);

// The context the icon draw callback (0xF9410) reads; placeholder layout.
struct CFeIconCtx
{
    char           pad0[8];
    C2DTexture    *texture;             // +0x08
    signed char    rot;                 // +0x0C degrees
    char           pad0D;
    signed char    rotValid;            // +0x0E negative = no rotation
    char           pad0F[2];
    signed char    palette;             // +0x11 palette index (0 = the texture's own)
};

// 0x1C7710 Draw2DTexturedStrip (pos=EAX, colour=ECX, the rest on the stack): queue a textured polygon of
// `count` corners offset by *origin; declared in cg1/twod.h in the game's order (colour, origin, corners,
// count, uvs) (esc99/esc100; was Draw2DPoly here and HudDrawPoly in hud/hudwidget.h).
struct C2DColour;

// A front-end sprite record as the set-up helpers fill it (0xF9240, 0xF9320, 0xF9C00).
struct CFont;                           // the bitmap font (include/render/eatrax.h)
extern CFont *g_font;                   // 0x004D6180 (g_graphicsManager+0x10)
struct CFeSpriteDef;
struct CFeTextScale { float x, y; };   // a CVec2 without constructors, for the union below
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
    union {
        struct {
            unsigned char m_30;         // +0x30
            unsigned char m_31;         // +0x31
        };
        CFeTextScale textScale;         // +0x30 (text sprites from the widgets: 2 / size)
    };
    char             m_38[0x3C - 0x38];
    PFN_FeSpriteDraw draw;              // +0x3C

    // 0xF9C00 (render_010): this on the stack, size=ECX, pivot=EDX, anchor=ESI, ret 0xC.
    // (With the pointers declared after a/b, LTCG passes this in EAX and anchor on the stack.)
    void SetupText(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int a, float b);
    // p37_fe (added; placeholder name): 0x1C2790 text box (this=ESI, height=XMM6, seven stack arguments,
    // ret 0x1C). `params` is the 0x571DA0 block (CFeTextBoxParams in frontend/online/screens_C_vt_003AC0C0.h).
    void SetupTextBox(float height, const struct CVec2 *pos, const struct CVec2 *pivot,
                      const struct CFeFade *fade, const unsigned short *text, const void *params, int a, int b);
    // 0xF9240 (render_007): this/anchor/colour/flag on the stack (ret 0x10), id=EAX, kind=ECX,
    // size=ESI, pivot=EDI.
    void SetupIcon(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int kind, int id, const CVec4 *colour, bool flag);
    // 0xF9320 (render_007): this=ESI, size=EDI, id=EBX, the rest on the stack (ret 0x14). size stands before id: arguments are set up from
    // right to left, and the caller 0xBCBA0 ends id's register before it sets EDI (m42x).
    void SetupVehicleIcon(const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, int cls, const CVec2 *size, int id, bool flag);
    // 0xF2140 (render_001): this on the stack, id=ECX, pivot=EDX, anchor=ESI, ret 4.
    void SetupButton(const CVec2 *anchor, const CVec2 *pivot, int id);
    // 0xF24A0 (p41; placeholder name, not decompiled): this=EAX, pivot=ESI, anchor=EDI, flags on the stack
    // (ret 4); `and esp,-16` frame. Clears the four bytes at +0x20 and sets one per flag bit.
    void SetupFlagBox(const CVec2 *anchor, const CVec2 *pivot, int flags);

    // 0x1C1B20 (2D library, render2d_005): lays out a string in `font`, `height` high, placed
    // at anchor - pivot * size. this=ESI, font=EAX, height=XMM2, the rest on the stack (ret 0x14).
    // Text sprites keep the font at +0x20, the string at +0x24 and 1/width at +0x28.
    void SetupFontText(float height, CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw);
    // 0x1C18A0 (2D library): a plain coloured rectangle at anchor - pivot * size, drawn by
    // 0x1C1930. this on the stack, size=ECX, pivot=EDX, anchor=ESI, colour on the stack (ret 8).
    // (Added by W4B, frontend/screens/headdu.cpp.)
    void SetupRect(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour);

    // 0x1C32C0 (render2d_005; p16_fe, placeholder name): a rectangle that also keeps anchor and
    // pivot at +0x20/+0x28 and `data` at +0x30; draw callback 0x1C35B0. this on the stack,
    // size=EAX, pivot=ECX, then data, anchor and colour on the stack (ret 0x10).
    // Declared (pivot, size) (esc139): register arguments are set up in reverse declaration order
    // (R9) and the game's callers load EAX (size) before ECX (pivot) (0xA83A3, 0xBADCA, 0xA822F).
    // esc224: the register params go after the stack ones (esc210/esc219 rule): declared
    // (pivot, size, data, anchor, colour) LTCG gave size=EDX; (data, anchor, colour, pivot, size)
    // gives the game's size=EAX, pivot=ECX, anchor in EDX (0x1C32C0 24 -> 2, callers unchanged).
    void SetupAnchoredRect(const void *data, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot, const CVec2 *size);

    // 0x1C5E70 (render2d_006): like SetupRect (white), but with the inverse size taken from the
    // caller and the draw callback g_2dRectDraw[style]. this, anchor, invX, invY, style on the
    // stack (ret 0x14), size=ECX, pivot=EDX.
    void SetupScaledRect(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int invX, int invY, int style);   // invX/invY: float bit patterns, copied as dwords

    // 0x1C1BF0 / 0x1C4EE0 (render2d_005): SetupFontText with draw = g_2dTextDraw[style] (B: the
    // g_2dTextDrawB set), then textScale = *scale / size. this on the stack, style=EAX, text=EDX,
    // scale=EDI, the rest on the stack (ret 0x14). The height reaches SetupFontText in XMM2
    // straight from the caller: declared as a third float after two unused leading floats (LTCG
    // gives the first two XMM0/XMM1, the third XMM2).
    void SetupStyledText(float u0, float u1, float height, const unsigned short *text, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *scale, int style, const CVec4 *colour, CFont *font);
    void SetupStyledTextB(float u0, float u1, float height, const CVec2 *anchor, const CVec2 *pivot, const unsigned short *text, const CVec2 *scale, int style, const CVec4 *colour, CFont *font);
    // 0x1C1C50 / 0x1C4F40: SetupFontText with the draw callback 0x1C23E0 / 0x1C5500, then
    // textScale = 1 / size and m_2C = extra. text=EAX, colour=ECX, the rest on the stack (ret 0x14).
    // esc561: colour (ECX) is declared after anchor/pivot, as in SetupStyledText: the callers evaluate it
    // before the pivot/anchor addresses, which then reuse EAX (0x1C4750, 0x1C4850 MATCH).
    void SetupCaptionText(float u0, float u1, float height, const unsigned short *text, const CVec2 *anchor, const CVec2 *pivot,
                          const CVec4 *colour, CFont *font, int extra);
    void SetupCaptionTextB(float u0, float u1, float height, const unsigned short *text, const CVec2 *anchor, const CVec2 *pivot,
                           const CVec4 *colour, CFont *font, int extra);
};
// 0x1C5F40 (render2d_006; placeholder name): SetupScaledRect with the two colours packed to bytes (*255)
// and passed as the "inverse size" dwords. c0=ECX, the rest on the stack (ret 0x18); `and esp,-16` frame.
void __fastcall SetupGradientRect(const CVec4 *c0, CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot,
                                  const CVec2 *size, const CVec4 *c1, int style);
void DrawFeCameraSprite(CFeSpriteDef *spr, void *ctx);  // 0x1C59A0
void DrawFeCaptionText(CFeSpriteDef *spr, void *ctx);   // 0x1C23E0
void DrawFeCaptionTextB(CFeSpriteDef *spr, void *ctx);  // 0x1C5500

// The 2D library's text draw callbacks (0x3A7ADC, .rdata), indexed by style; 0x1C1BF0 picks one.
extern PFN_FeSpriteDraw const g_2dTextDraw[];   // 0x003A7ADC
extern PFN_FeSpriteDraw const g_2dTextBoxDraw[]; // 0x003A7B18 (SetupTextBox: 0x1C2BC0, 0x1C2D90, 0x1C3020)
extern PFN_FeSpriteDraw const g_2dTextDrawB[];  // 0x003A7B80 (a second set: 0x1C51A0, 0x1C5230, 0x1C5330)

extern CVec2 g_feButtonSizes[];         // 0x00408BA0 (per button glyph)
// p194: button-glyph texture rectangles (0xF2010 turns the pixel tables into 0..1 UVs, 11 glyphs).
struct CFeUvRect { float u0, v0, u1, v1; };
extern CVec2 g_feGlyphSizeA[];          // 0x00408BF8 (= g_feButtonSizes[11])
extern CVec2 g_feGlyphPosA[];           // 0x00408C50
extern CVec2 g_feGlyphSizeB[];          // 0x00408CA8
extern CVec2 g_feGlyphPosB[];           // 0x00408D00
extern CFeUvRect g_feGlyphUvB[];        // 0x00572218
extern CFeUvRect g_feGlyphUvA[];        // 0x005722D8
void InitFeGlyphUvs();                  // 0x000F2010
void DrawFeButtonSprite(CFeSpriteDef *spr, void *ctx);  // 0xF2220
// p194: the context the button-glyph draw callback (0xF2220) reads (placeholder layout).
struct CFeButtonCtx
{
    CVec2 scale;                        // +0x00 per-axis scale of the glyph padding
    int   glyph;                        // +0x08 index into the glyph tables
};
#define g_feButtonTexture IN_OBJECT(g_carSlots, 0x66c, C2DTexture **)  // 0x00464684 (placeholder name; shown as g_carSlots+0x66C)
extern CVec4 g_feFadeColour2;           // 0x00557950 (g_feFade+0xD0)
void DrawFeIconSprite(CFeSpriteDef *spr, void *ctx);    // 0xF9410

extern char g_feCameraTarget[];  // 0x00557990
#define g_feWhite IN_OBJECT(g_feCameraTarget, 0, CVec4 *)  // 0x00557990
void DrawFeTextSprite(CFeSpriteDef *spr, void *ctx);    // 0xF9CE0


// Sprite draw callbacks (render_008): bind an icon texture, then draw the textured quad
// (0xF96F0: sprite=EAX, ctx=ECX). Called through pointers.
struct CFeQuad;
void DrawFeQuad(CFeQuad *quad, void *ctx);              // 0xF96F0
void DrawFeQuadIcon90(CFeQuad *quad, void *ctx);        // 0xF9650 (texture 0x90)
void DrawFeQuadIcon92(CFeQuad *quad, void *ctx);        // 0xF96A0 (texture 0x92)

// 0xF67B0 (text=EAX, flags on the stack): width of a string in the bitmap font g_font; the
// sibling of MeasureFontText (0xF8480). flags: 0x20 = apply the space kerning, 0x40 = measure to
// the last glyph's advance instead of its extent (p61_new: added).
float MeasureFeText(const unsigned short *text, unsigned char flags);

// p216_fe (added; placeholder names): the scaled-text draw at 0xCF640 (the sibling of 0x1C4510).
struct SFeScaledText                    // the object at +0x50 of its owner (size >= 0x20)
{
    char  m_00[0x10];
    CVec2 pivot;                        // +0x10
    CVec2 size;                         // +0x18
};
struct SFeTextStyle                     // the draw parameters (size >= 0x40)
{
    char  m_00[0x20];
    CVec2 offset;                       // +0x20
    CVec2 scale;                        // +0x28
    CVec4 colour;                       // +0x30
};
// 0xCF640 (text=EAX, scale=ECX, pos and style on the stack, caller-pop; `and esp,-16` frame): lays
// the text out with SetupText at pos + scale * pivot, then draws it through the sprite's callback
// with offset/scale/colour applied (colour clamped to 1).
// 0xCF640: text=EAX, scale=ECX, pos/style on the stack (caller-pop). esc224: the register params are
// declared after the stack ones, the last-declared taking EAX: (text, scale, pos, style) gave text=EDX,
// scale=ECX; (pos, style, text, scale) text=ECX, scale=EAX; (pos, style, scale, text) the game's
// (0xCF640 121 -> 78, callers 0xCF510 110 -> 106, 0xCF820 196 -> 186).
void FeDrawScaledText(const CVec2 *pos, const SFeTextStyle *style, const CVec2 *scale, const SFeScaledText *text);

#endif
