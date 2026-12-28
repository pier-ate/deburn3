// The sprites of the front end (CFeSpriteDef): the set-up functions for icons, buttons, rectangles and texts, and the
// callbacks that draw them.
#ifndef FRONTEND_FEICONS_H
#define FRONTEND_FEICONS_H

#include "core/inobject.h"
#include "cg1/twod.h"
#include "core/vec4.h"


enum { FEICON_MISSING = 167,            // 0x4646B4
       FEICON_VEHICLE_FALLBACK = 162 }; // 0x4646A0

// The pictures in g_feIconTextures that the code asks for by number. The number is the place of the texture's name in
// g_feSlotTexNames (frontend/carslots.cpp); from 143 on it is that of g_hudSlotTexNames + 143.
enum EFeIcon
{
    FEICON_FIRST_HEADLINE   = 0x15,     // "HDWaterfront", then the other nine
    FEICON_FIRST_SKILL      = 0x20,     // "easy", "advanced", "expert", "champion", "driving-skills"
    FEICON_FIRST_POSTCARD   = 0x25,     // "PCWinterCity", then the other nine
    FEICON_RACE             = 0x2F,     // "RaceIcon": a location with races
    FEICON_RACE_PULSE       = 0x30,     // the outline that grows around it
    FEICON_RACE_HOLLOW      = 0x31,     // all its races are won
    FEICON_CRASH            = 0x32,     // the same for the places of crash junctions
    FEICON_CRASH_PULSE      = 0x33,
    FEICON_CRASH_HOLLOW     = 0x34,
    FEICON_GRAND_PRIX       = 0x35,
    FEICON_GRAND_PRIX_PULSE = 0x36,
    FEICON_START_FLAG       = 0x37,
    FEICON_TICK_NO_MEDAL    = 0x38,     // "Tick_MedalEmpty"
    FEICON_TICK_BRONZE      = 0x39,
    FEICON_TICK_SILVER      = 0x3A,
    FEICON_TICK_GOLD        = 0x3B,
    FEICON_CAR_NOT_WON      = 0x3D,     // "Car_MedalEmpty"
    FEICON_PADLOCK          = 0x3E,
    FEICON_TRAFFIC_CAMERA   = 0x40,
    FEICON_TAKEDOWN         = 0x41,
    FEICON_TRACK_GLOW       = 111,      // "Circuit_glow"
    FEICON_TRACK_LINE       = 112,      // "Circuit_line"
    FEICON_MEMORY_CARD      = 0x84,     // the pictures of the menu screens, from here to the newspaper
    FEICON_TOOLBOX          = 0x85,
    FEICON_TRAINING_CAR     = 0x86,
    FEICON_DRIVER_DETAILS   = 0x87,     // "DD_Icons"
    FEICON_GLOBE            = 0x88,
    FEICON_TROPHY           = 0x89,
    FEICON_CAR              = 0x8A,
    FEICON_POLAROIDS        = 0x8B,     // "Polariods"
    FEICON_LETTER           = 0x8C,
    FEICON_NEWSPAPER        = 0x8D,
    FEICON_BACKGROUND       = 0x90,     // "BG"
    FEICON_GRID             = 0x92,     // "grid"
    FEICON_SMALL_CURVE      = 0x93      // "small_curve"
};

// The flags of a box (CFeSpriteDef::SetupText).
enum
{
    FEBOX_FILL       = 0x01,            // filled with the colour of boxes, or black with FEBOX_BLACK
    FEBOX_BLACK      = 0x02,
    FEBOX_BEVEL      = 0x04,            // bright and dark edges
    FEBOX_SHADOW     = 0x10,            // a shadow to the right and below
    FEBOX_FLAT_EDGES = 0x20             // edges in one colour
};

// The kinds of icons (GetFeIcon, CFeSpriteDef::kind). The first three are the collections of the REWARDS menu, which
// CB3CarouselComponent (m_kind) and CB3RewardImageComponent show; the carousel lists the cars too.
enum EFeIconKind
{
    FEICONKIND_HEADLINE  = 0,           // crash headlines
    FEICONKIND_POSTCARD  = 1,           // special events won with gold
    FEICONKIND_SIGNATURE = 2,           // signature takedowns
    FEICONKIND_SKILL     = 3,           // no caller found
    FEICONKIND_CAR       = 4            // the picture has the car's name (GetVehicleIcon)
};

#define g_feIconTextures IN_OBJECT(g_carSlots, 0x400, C2DTexture *(*)[])  // 0x00464418
extern int       g_feIconRemap[];       // 0x0039EA68 (kind 2: id -> icon)

// 0xF91D0: the icon for id (-1 = none) in one of four sets (id=EAX, kind=ECX).
C2DTexture *GetFeIcon(int id, int kind);

// 0xF9170: the texture named after the n-th vehicle of class cls (n=EAX, cls on the stack).
C2DTexture *GetVehicleIcon(int n, int cls);

// The context the icon draw callback (0xF9410) reads.
struct CFeIconCtx
{
    char           pad0[8];
    C2DTexture    *texture;             // +0x08
    signed char    rot;                 // +0x0C degrees
    char           pad0D;
    signed char    rotValid;            // +0x0E the sprite's `id`; negative (a car's 0xFF) = no rotation
    char           pad0F[2];
    signed char    palette;             // +0x11 palette index (0 = the texture's own)
};

struct C2DColour;

// A front-end sprite record as the set-up helpers fill it (0xF9240, 0xF9320, 0xF9C00).
struct CFont;                           // the bitmap font (include/render/eatrax.h)
struct CGt2dFrame;                      // a node of the sprite tree (feheap.h)
struct CFeSpriteDef;
struct CFeTextScale { float x, y; };   // a CVec2 without constructors, for the union below
typedef void (*PFN_FeSpriteDraw)(CFeSpriteDef *spr, void *ctx);
struct CFeSpriteDef
{
    CVec2            pos;               // +0x00 top-left (anchor - pivot * size)
    CVec2            size;              // +0x08
    CVec4            colour;            // +0x10
    CVec2            invSize;           // +0x20
    int              drawData;              // +0x28 (text: string; icon: texture)
    union {
        float        drawParam;              // +0x2C (text sprites)
        struct {
            unsigned char mode;         // +0x2C (icons: 0xF for kind 1)
            unsigned char kind;         // +0x2D
            unsigned char id;           // +0x2E
            unsigned char vehicleClass;         // +0x2F
        };
    };
    union {
        struct {
            unsigned char vehicleId;         // +0x30
            unsigned char palette;         // +0x31
        };
        CFeTextScale textScale;         // +0x30 (text sprites from the widgets: 2 / size)
        struct {
            const void *source;         // +0x30 what the sprite draws: a grid's layout, a CXmvMovie
            union {
                int     sourceArg;      // +0x34 what a grid's cells get
                unsigned char scaled;   // +0x34 a movie: 1 = SetupMovieSpriteWithBorder made it
            };
        };
    };
    union {
        char                nodeBytes[0x3C - 0x38];
        CGt2dFrame         *node;     // +0x38 the node it hangs on
    };
    PFN_FeSpriteDraw draw;             // +0x3C

    // 0xF9C00 (render/boxsprite): this on the stack, size=ECX, pivot=EDX, anchor=ESI, ret 0xC.
    // Not a text but a box; `flags` = FEBOX_ (render/boxsprite.cpp), `shadow` how far its shadow falls. The pointers must stay
    // before the two.
    void SetupText(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int flags, float shadow);
    // 0x1C2790 text box (this=ESI, width=XMM6, seven stack arguments,
    // ret 0x1C): the text is wrapped at `width`. `params` is the 0x571DA0 block (CFeTextBoxParams in
    // frontend/online/terms.h), `drawKind` 0 plain, 1 with a shadow,
    // 2 with an outline. flags & 3: the alignment (0, 1 left, 2 right, 3 centred); with all of 0x64 long words are broken too.
    void SetupTextBox(float width, const struct CVec2 *pos, const struct CVec2 *pivot,
                      const struct CFeFade *fade, const unsigned short *text, const void *params, int flags, int drawKind);
    // 0xF9240 (render/iconsprite): this/anchor/colour/flag on the stack (ret 0x10), id=EAX, kind=ECX,
    // size=ESI, pivot=EDI.
    void SetupIcon(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int kind, int id, const CVec4 *colour, bool secondPalette);
    // 0xF9320 (render/iconsprite): this=ESI, size=EDI, id=EBX, the rest on the stack (ret 0x14). size must
    // stay before id.
    void SetupVehicleIcon(const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, int cls, const CVec2 *size, int id, bool secondPalette);
    // 0xF2140 (render/buttonsprite): this on the stack, id=ECX, pivot=EDX, anchor=ESI, ret 4.
    void SetupButton(const CVec2 *anchor, const CVec2 *pivot, int id);
    // 0xF24A0: this=EAX, pivot=ESI, anchor=EDI, flags on the stack
    // (ret 4). Clears the four bytes at +0x20 and sets one per flag bit.
    void SetupFlagBox(const CVec2 *anchor, const CVec2 *pivot, int flags);

    // 0x1C1B20 (2D library, render2d/sprites): lays out a string in `font`, `height` high, placed
    // at anchor - pivot * size. this=ESI, font=EAX, height=XMM2, the rest on the stack (ret 0x14).
    // Text sprites keep the font at +0x20, the string at +0x24 and 1/width at +0x28.
    void SetupFontText(float height, CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw);
    // 0x1C18A0 (2D library): a plain coloured rectangle at anchor - pivot * size, drawn by
    // 0x1C1930. this on the stack, size=ECX, pivot=EDX, anchor=ESI, colour on the stack (ret 8).
    void SetupRect(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour);

    // 0x1C32C0 (render2d/sprites): a rectangle that also keeps anchor and
    // pivot at +0x20/+0x28 and `data` at +0x30; draw callback 0x1C35B0. this on the stack,
    // size=EAX, pivot=ECX, then data, anchor and colour on the stack (ret 0x10).
    // The parameters must stay in this order.
    void SetupAnchoredRect(const void *data, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot, const CVec2 *size);

    // 0x1C5E70 (render2d/moviesprite): a rectangle with a transition between two colours (four bytes r, g, b, a each), kept in
    // invSize. style: 0 = from left to right, 1 = from top to bottom (g_2dRectDraw). this, anchor, the colours and style on the
    // stack (ret 0x14), size=ECX, pivot=EDX.
    void SetupScaledRect(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int firstColour, int secondColour, int style);

    // 0x1C1BF0 / 0x1C4EE0 (render2d/sprites): SetupFontText with draw = g_2dTextDraw[style] (B: the
    // g_2dTextDrawB set), then textScale = *scale / size. this on the stack, style=EAX, text=EDX,
    // scale=EDI, the rest on the stack (ret 0x14). u0 and u1 are not used, but must stay:
    // they put the height into XMM2.
    void SetupStyledText(float u0, float u1, float height, const unsigned short *text, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *scale, int style, const CVec4 *colour, CFont *font);
    void SetupStyledTextB(float u0, float u1, float height, const CVec2 *anchor, const CVec2 *pivot, const unsigned short *text, const CVec2 *scale, int style, const CVec4 *colour, CFont *font);
    // 0x1C1C50 / 0x1C4F40: SetupFontText with the draw callback 0x1C23E0 / 0x1C5500, then
    // textScale = 1 / size and drawParam = extra, the address of the CFeCaptionStyle (render2d/sprites). text=EAX, colour=ECX, the rest on the stack (ret 0x14).
    // colour must stay after anchor/pivot.
    void SetupCaptionText(float u0, float u1, float height, const unsigned short *text, const CVec2 *anchor, const CVec2 *pivot,
                          const CVec4 *colour, CFont *font, int extra);
    void SetupCaptionTextB(float u0, float u1, float height, const unsigned short *text, const CVec2 *anchor, const CVec2 *pivot,
                           const CVec4 *colour, CFont *font, int extra);
};
// 0x1C5F40 (render2d/moviesprite): SetupScaledRect with the two colours packed to bytes (*255).
// c0=ECX, the rest on the stack (ret 0x18).
void __fastcall SetupGradientRect(const CVec4 *c0, CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot,
                                  const CVec2 *size, const CVec4 *c1, int style);
void DrawMovieSprite(CFeSpriteDef *spr, void *ctx);  // 0x1C59A0
void DrawFeCaptionText(CFeSpriteDef *spr, void *ctx);   // 0x1C23E0
void DrawFeCaptionTextB(CFeSpriteDef *spr, void *ctx);  // 0x1C5500

// The 2D library's text draw callbacks (0x3A7ADC, .rdata), indexed by style; 0x1C1BF0 picks one.
extern PFN_FeSpriteDraw const g_2dTextDraw[];   // 0x003A7ADC
extern PFN_FeSpriteDraw const g_2dTextBoxDraw[]; // 0x003A7B18 (SetupTextBox: 0x1C2BC0, 0x1C2D90, 0x1C3020)
extern PFN_FeSpriteDraw const g_2dTextDrawB[];  // 0x003A7B80 (a second set: 0x1C51A0, 0x1C5230, 0x1C5330)

extern CVec2 g_feButtonSizes[];         // 0x00408BA0 (per button glyph)
// Button-glyph texture rectangles (0xF2010 turns the pixel tables into 0..1 UVs, 11 glyphs).
struct CFeUvRect { float u0, v0, u1, v1; CFeUvRect() {} };     // the empty constructor must stay: it decides where the two tables below lie
extern CVec2 g_feGlyphSizeA[];          // 0x00408BF8 (= g_feButtonSizes[11])
extern CVec2 g_feGlyphPosA[];           // 0x00408C50
extern CVec2 g_feGlyphSizeB[];          // 0x00408CA8
extern CVec2 g_feGlyphPosB[];           // 0x00408D00
extern CFeUvRect g_feGlyphUvB[];        // 0x00572218
extern CFeUvRect g_feGlyphUvA[];        // 0x005722D8
void InitFeGlyphUvs();                  // 0x000F2010
void DrawFeButtonSprite(CFeSpriteDef *spr, void *ctx);  // 0xF2220
// The context the button-glyph draw callback (0xF2220) reads.
struct CFeButtonCtx
{
    CVec2 scale;                        // +0x00 1 / the button's size
    int   glyph;                        // +0x08 index into the glyph tables
};
#define g_feButtonTexture IN_OBJECT(g_carSlots, 0x66c, C2DTexture **)  // 0x00464684
void DrawFeIconSprite(CFeSpriteDef *spr, void *ctx);    // 0xF9410

void DrawFeTextSprite(CFeSpriteDef *spr, void *ctx);    // 0xF9CE0


// Sprite draw callbacks (render/listbar): bind an icon texture, then draw the textured quad
// (0xF96F0: sprite=EAX, ctx=ECX). Called through pointers.
struct CFeQuad;
void DrawFeQuad(CFeQuad *quad, void *ctx);              // 0xF96F0
void DrawFeQuadIcon90(CFeQuad *quad, void *ctx);        // 0xF9650 (texture 0x90)
void DrawFeQuadIcon92(CFeQuad *quad, void *ctx);        // 0xF96A0 (texture 0x92)

// 0xF67B0 (text=EAX, flags on the stack): width of a string in the bitmap font g_graphicsManager.m_font; the
// sibling of MeasureFontText (0xF8480). flags: 0x20 = apply the space kerning, 0x40 = measure to
// the last glyph's advance instead of its extent.
float MeasureFeText(const unsigned short *text, unsigned char flags);

// The box behind a key of the on-screen keyboard, drawn by 0xCF640 (the sibling of 0x1C4510). It has nothing to do with text.
struct SFeScaledText                    // the object at +0x50 of its owner (size >= 0x20)
{
    char  m_pad00[0x10];
    CVec2 pivot;                        // +0x10
    CVec2 size;                         // +0x18
};
struct SFeTextStyle                     // the draw parameters (size >= 0x40)
{
    char  m_pad00[0x20];
    CVec2 offset;                       // +0x20
    CVec2 scale;                        // +0x28
    CVec4 colour;                       // +0x30
};
// 0xCF640 (text=EAX, cellSize=ECX, pos and style on the stack, caller-pop): draws a box in the usual box colour (SetupText,
// no text) at pos + cellSize * pivot, with the offset, scale and colour of `style` applied (colour clamped to 1).
// The parameters must stay in this order.
void FeDrawScaledText(const CVec2 *pos, const SFeTextStyle *style, const CVec2 *cellSize, const SFeScaledText *text);

#endif
