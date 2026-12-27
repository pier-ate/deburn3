// CFeTallyObj: the pictures and texts of the tally at the end of a crash event: a banner at the top, one or two texts
// that count up, and one or two round icons (70x70: medal or bonus) that swell, squash or fade. With two of them,
// player 1 stands left of the middle and player 2 right. The widget that drives it is crashtally.cpp.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/inobject.h"
#include <float.h>
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "core/maths.h"                 // Cos (x87 fcos)
#include "cg1/twod.h"
#include "cg1/wstring.h"
#include "hud/hudwidget.h"              // g_hudTextures
#include "core/textbank.h"
#include "fx/fxtypes.h"                 // g_breakerState
#include "game/raceobj.h"               // g_race.Is390
#include "game/racers.h"                // g_raceState
#include "game/eventrequest.h"          // g_race.crashSetup2P
#include "vehicle/netsnapshot.h"        // g_session
#include "debug/entitymgr.h"            // g_worldTime
#include "frontend/fetext.h"            // FormatMoney
#include "frontend/loadscreen.h"        // FormatWithText
#include "frontend/helpbar.h"
#include "gamemodes/modec.h"            // g_localCrashScore
#include "core/rdataconst.h"            // g_k3B1684
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
#include "core/vec4init.h"
const float krHalf          = 0.5f;
const float krCountTextSize = 52.0f;
const float krColumnOffset  = 120.0f;
const float krMedalSize     = 70.0f;
const float krCountY        = 55.0f;
const float krValueTextSize = 42.0f;
const float krLowestY       = 255.0f;
const float krFullAlpha     = 1.0f;
const float krRowTime       = 0.8f;
const float krSlideTime     = 0.8f;
const float krStampHalf     = 0.5f;
const float krBounceHalf    = 0.5f;
const float krFlashRate     = 2.0f;
const float krFlashTop      = 1.0f;
const float krSwellHeight   = 0.5f;
const float krLargeScale    = 1.5f;
const float krShakeEnd      = 0.6f;
const float krSquashEnd     = 0.2f;
const float krSwellEnd      = 0.75f;
const float krPeakTime      = 0.4f;
const float krDropEnd       = 0.3f;
const float krSwingRate     = 4.0f;
extern const char kStrikeTexture[] = "HUD_Strikeout";    // 0x00395580
const float krBounceTop     = 1.0f;
const float krDropDepth     = -0.3f;
const float krDropRange     = -1.3f;
const float krShrunkScale   = 0.7f;
const float krNormalScale   = 1.0f;

extern const CVec4F kTallyWhite(1.0f, 1.0f, 1.0f, 1.0f);                // 0x004064F0
const float krRowTallySlide = krTilePixels * 12.5f;                     // 0x0056FBE8 200
const float krSwellSpan = krPeakTime;                                   // 0x0056FBC4 0.4
const float krFirstCueTime = krRowTime * 0.42f;                         // 0x0056FB98 0.336
const float krNextRowTimeB = krRowTime * 0.62f;                         // 0x0056FC40 0.496
const float krTallyShakeRate = krTwoPi * 2.5f;                          // 0x0056FB90 15.708
const float krRowShadowScale = krShrunkScale * 0.05f;                   // 0x0056FC3C 0.035

// Never called: it only keeps constants in the file that the game's file has too. Several of them stand as plain
// numbers in the code below and must stay so.
inline float UnplacedConstants282(float r) { return r * krHalf + r * krColumnOffset + r * krCountY + r * krLowestY + r * krFullAlpha + r * krSlideTime + r * krStampHalf + r * krBounceHalf + r * krFlashRate + r * krFlashTop + r * krSwellHeight + r * krLargeScale + r * krShakeEnd + r * krSquashEnd + r * krSwellEnd + r * krDropEnd + r * krSwingRate + r * krBounceTop + r * krDropDepth + r * krDropRange + r * krNormalScale; }

// The animation of an icon, at +0x20 of its sprite.
struct STallyAnim
{
    char          pad00[8];
    float         time;                 // +0x28 of the sprite
    unsigned char state;                // +0x2C
    unsigned char flags : 1;            // +0x2D bit 0
};
struct STallySpriteState
{
    char          pad00[0x20];
    STallyAnim    anim;                 // +0x20
};
typedef char CheckOffset_STallyAnim_state[sizeof(STallySpriteState) == 0x30 ? 1 : -1];
// The same block as CFeTallySprite::Setup (0xB6ED0) fills it.
struct STallyData
{
    int           x;                    // +0x20 the texture
    int           y;                    // +0x24 the number
    float         time;                 // +0x28
    unsigned char state;                // +0x2C
    unsigned char flags;                // +0x2D
};


// Starts the icon's animation `state` (the effect bits of DrawTallySprite) from the beginning.
static __forceinline void RestartSprite(CFeSprite *spr, unsigned char state)
{
    STallySpriteState *s = (STallySpriteState *)spr;
    if (s) {
        s->anim.state = state;
        s->anim.time = 0.0f;
    }
}

// Keeps the rectangle of text `i` at rest; Update swells the text from it.
static __forceinline void CopyRects(CFeTallyObj *t, int i, const CFeSpriteDef *sp)
{
    const int *r = (const int *)sp;
    ((int *)&t->m_v[0][i])[0] = r[0];
    ((int *)&t->m_v[0][i])[1] = r[1];
    ((int *)&t->m_v[1][i])[0] = r[2];
    ((int *)&t->m_v[1][i])[1] = r[3];
}

static __forceinline void ShowPrompt(CFeTallyObj *t, const wchar_t *text, int style, const CVec4 *colour);

// The tally's sprites go under `parent`; its own sprite is allocated on first use.
static __forceinline void TallySetParent(CFeTallyObj *t, int parent)
{
    t->m_parent = parent;
    if (!t->m_bannerText)
        t->m_bannerText = t->m_dict->Alloc(parent, t->m_layerA);
}

// The centre row shows `text` (FeTallySetMode mode 5).
static __forceinline void TallyShowCentre(CFeTallyObj *t, int parent, const wchar_t *text)
{
    if (!t->m_sprite[0] && text)
        t->ShowCentre(parent, false, text);
    CopyRects(t, 0, t->m_sprite[0]);
    t->m_text[0] = text;
    t->m_textStartTime = g_audioTime;
    t->m_pulsing[0] = 1;
    t->m_turnedBright[0] = 0;
    t->m_turnedBack[0] = 0;
    t->m_banner = 1;
}

// The left and right rows show `text` and `text2` (FeTallySetMode mode 6).
static __forceinline void TallyShowPair(CFeTallyObj *t, int parent, const wchar_t *text, const wchar_t *text2)
{
    for (int i = 0; i < 2; i++) {
        if (!t->m_sprite[i]) {
            if (i == 0) {
                if (!text)
                    continue;
                t->ShowLeft(parent, false, text);
            } else {
                if (!text2)
                    continue;
                t->ShowRight(parent, false, text2);
            }
        }
        CopyRects(t, i, t->m_sprite[i]);
        if (i == 0)
            t->m_text[i] = text;
        else
            t->m_text[i] = text2;
        t->m_textStartTime = g_audioTime;
        t->m_pulsing[i] = 1;
        t->m_turnedBright[i] = 0;
        t->m_turnedBack[i] = 0;
        t->m_banner = 0;
    }
}

// Must stay a wrapper: a direct call changes the registers of Setup (0xB6ED0).
static __forceinline void SetupTallySprite(CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot,
                                           const CVec2 *size, int invX, int invY)
{
    ((CFeTallySprite *)spr)->Setup(anchor, pivot, size, invX, invY);
}

// FUNCTION: 0x000b6ed0
// Makes the sprite a tally icon at anchor - pivot * size, white. `invX` is really the texture and `invY` the number
// that DrawTallySprite shows.
void CFeTallySprite::Setup(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int invX,
                           int invY)
{
    CONV_STACK(invX);
    CONV_STACK(invY);
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = white;
    draw = DrawTallySprite;
    // must all go through one pointer
    STallyData *d = (STallyData *)&invSize;
    d->x = invX;
    d->y = invY;
    d->time = 0.0f;
    d->state = 0;
    d->flags = 0;
}

// The tally icon's animation (draw callback 0xB6F90). The context holds the texture, a number, the phase t (0 to 1) and
// the effect bits: 1 glow grows, 2 and 4 squash the quad with cos(), 8 swell, 0x10 slide up and show
// the number, 0x20 shrink the ring, 0x40 fade out.
struct STallyFx
{
    CTexture     *texture;              // +0x00
    int           number;               // +0x04 (-1: "1/2")
    float         t;                    // +0x08
    unsigned char bits;                 // +0x0C
    unsigned char ring;                 // +0x0D (bit 0: draw the strikeout ring)
};
struct SDrawRect { CVec2 lo, hi; };
// The bitmap font as eatrax.h's CFont/CFontGlyph (that header clashes with hudwidget.h's CFont here).
struct SFontGlyph
{
    CVec2          uv, uvSize, offset;  // 0x00, 0x08, 0x10 (uv.x < 0: nothing to draw)
    float          advance;             // 0x18
    unsigned short code;                // 0x1C
};
struct SFontView
{
    int         m_00;
    CTexture   *texture;                // 0x04
    CVec2       texSize;                // 0x08
    char        pad10[0x1C - 0x10];
    SFontGlyph *last;                   // 0x1C
    SFontGlyph *buckets[128];           // 0x20
    const SFontGlyph *Find(unsigned short c) const
    {
        const SFontGlyph *g = buckets[c & 0x7F];
        while (g->code != c && g != last)
            g++;
        return g;
    }
};

// Must stay a wrapper: a direct call from DrawTallySprite changes the registers of IntToWStr (0x1B2EF0).
static __forceinline void TallyDigits(UTF16 *p, int n)
{
    IntToWStr(p, n, 1, 0);
}

// Scales a value in place (the x / y halves of the tally sprite's half size).
static __forceinline void ScaleRef(float &v, float s)
{
    v *= s;
}

// The digits' size on screen. Must stay a helper that returns the value.
static __forceinline CVec2 GlyphScale(const CVec2 &texSize, const CVec2 &size)
{
    CVec2 s = texSize * size;
    s = CVec2(s.x * 0.7f, s.y * 0.7f);
    return s;
}

// The sum of two vectors. ONLY-MATCHING: volatile, so that `a` is read first (0xB6F90).
static __forceinline CVec2 AddFirst(const CVec2 &a, const CVec2 &b)
{
    CVec2 r;
    r.x = *(MATCH_VOLATILE const float *)&a.x + b.x;
    r.y = *(MATCH_VOLATILE const float *)&a.y + b.y;
    return r;
}

// FUNCTION: 0x000b6f90
// Draws a tally icon with the effects its bits ask for: the picture itself, a growing glow, the strikeout ring that
// shrinks onto it, and the number (or "1/2") that rises from it with a soft black shadow.
// The split sums and products and the many locals must stay as they are.
void DrawTallySprite(CFeSpriteDef *spr, void *ctx)
{
    const STallyFx *fx = (const STallyFx *)ctx;
    CONV_EXPOSE(ctx);                   // ONLY-MATCHING
    float t = fx->t;
    bool glowOn = false;
    bool ringOn = fx->ring & 1;
    bool textOn = false;
    unsigned char bits = fx->bits;
    CVec2 half = spr->size * 0.5f;
    CVec2 ctr = half;
    CVec2 sc = ctr;
    CVec4 col1;
    col1 = spr->colour;
    CVec2 ringSz = ctr;
    CVec4 col2;
    col2 = spr->colour;
    CVec2 glowSz = ctr;
    CVec4 col3;
    col3 = spr->colour;
    CVec2 off = ctr;
    float lit = 1.0f;
    float one = 1.0f;                   // ONLY-MATCHING: `* one` changes nothing

    if ((bits & 1) && t < 0.5f) {
        float u = t * 2.0f;
        float g = u + 1.0f;
        glowOn = true;                  // must stand before the two sizes
        glowSz.x = glowSz.x * g;
        glowSz.y = glowSz.y * g;
        col3.w *= 1.0f - u;
    }
    if ((bits & 2) && t < 0.75f) {
        float q = 1.0f - t * 1.3333334f;
        q = q * q;
        float q4 = q * q;
        q4 *= krTallyShakeRate;
        sc.x = (sc.x * one) * Cos(q4);
    }
    if ((bits & 4) && t < 0.6f) {
        float d = 1.0f - t * 1.6666666f;
        float w = Cos(d * 9.424778f);
        w *= d;
        w *= d;
        w *= 0.8f;
        w += 1.0f;
        sc.x = (sc.x * one) * w;
        ScaleRef(sc.y, w);
        if (t < 0.2f) {
            float a = t;
            a *= 5.0f;
            a *= col1.w;
            col1.w = a;
        }
    }
    if ((bits & 8) && t < 0.5f) {
        float m = t * 4.0f - 1.0f;
        float e = 1.0f - m * m;
        float k = e * e * 0.5f + 1.0f;
        sc.x = (k * one) * sc.x;
        ScaleRef(sc.y, k);
    }
    if ((bits & 0x10) && fx->number != 0 && t < 1.0f) {
        float t2 = t * t;
        textOn = true;
        lit = 1.0f - t2;
        off.y += (t2 * (0.3f - 1.3f) - 0.3f) * spr->size.y;     // must stay a difference: it is not exactly -1.0f (0x3B1FB0)
    }
    if ((bits & 0x20) && t < 0.4f) {
        float t25 = (t * one) * 2.5f;
        float k = 4.0f - t25 * 3.0f;
        ringSz.x = ringSz.x * k;
        ringSz.y = ringSz.y * k;
        if (t < 0.3f) {
            float a = t * 3.3333333f;
            col2.w = a * col2.w;
        }
    }
    if (bits & 0x40) {
        if (t < 1.0f) {
            float k = 1.0f - t;
            col1.w = (col1.w * one) * k;
            col2.w = (col2.w * one) * k;
        } else {
            ringOn = false;
            col1.w = 0.0f;
        }
    }

    CTexture *tex = fx->texture;
    SDrawRect rc;
    rc.lo = ctr - sc;
    rc.hi = ctr + sc;
    SDrawRect uv;
    uv.lo.x = 0.0f;
    uv.lo.y = 0.0f;
    uv.hi.x = 1.0f;
    uv.hi.y = 1.0f;
    Set2DTexture(tex);
    if (col1.w > 0.0f)
        Draw2DRects((const C2DColour *)&col1, &spr->pos, &rc.lo, 1, &uv.lo);
    if (glowOn) {
        rc.lo = ctr - glowSz;
        rc.hi = ctr + glowSz;
        Set2DMode(1);
        Draw2DRects((const C2DColour *)&col3, &spr->pos, &rc.lo, 1, &uv.lo);
        Set2DMode(0);
    }
    if (ringOn) {
        CTexture *strike = g_hudTextures->Find(kStrikeTexture);
        rc.lo = ctr - ringSz;
        rc.hi = ctr + ringSz;
        Set2DTexture(strike);
        Draw2DRects((const C2DColour *)&col2, &spr->pos, &rc.lo, 1, &uv.lo);
    }
    if (textOn) {
        UTF16 buf[10];
        CONV_EXPOSE(buf);
        CVec2 *cp = g_2dCorners;
        int number = ((const STallyFx *)ctx)->number;
        CVec2 *up = g_2dUVs;
        UTF16 c;
        if (number == -1) {
            buf[0] = '1';
            buf[1] = '/';
            buf[2] = '2';
            buf[3] = 0;
        } else {
            TallyDigits(buf, number);
        }

        float pen = 0.0f;
        CVec2 ts = ((const SFontView *)g_graphicsManager.m_font)->texSize;
        CVec2 gl = GlyphScale(ts, spr->size);
        const UTF16 *p = buf;           // must come after the glyph scale (0xB75F5)
        const SFontView *font = ((const SFontView *)g_graphicsManager.m_font);
        const SFontGlyph *g = font->Find(buf[0]);
        int n = 0;
        CVec2 tl;
        do {
            if (g->uv.x >= 0.0f) {
                CVec2 a = gl * g->offset;
                CVec2 adv(pen, 0.0f);
                tl = CVec2(a.x + adv.x, a.y);
                *cp++ = tl;
                *up++ = g->uv;
                CVec2 ext = g->uvSize * gl;
                *cp++ = tl + ext;
                *up++ = g->uv + g->uvSize;
                n++;
            }
            p++;
            c = *p;
            if (!c)
                break;
            pen = g->advance * gl.x + pen;
            font = (*(const SFontView *MATCH_VOLATILE *)&g_graphicsManager.m_font);   // ONLY-MATCHING: read again for each glyph
            g = font->Find(c);
        } while (true);

        float mid = (cp[-1].x + g_2dCorners[0].x) * 0.5f;
        CVec2 drop(mid, spr->size.y * 0.35f);
        CVec2 step;
        CVec2 pos = off + spr->pos;
        CVec2 org = pos - drop;
        CVec4 mainCol;
        mainCol = spr->colour;
        mainCol.w = lit * spr->colour.w;
        CVec4 shadow, zero;
        zero.v = _mm_setzero_ps();
        shadow = zero;
        shadow.w = mainCol.w * lit;
        step = spr->size * krRowShadowScale;
        const SFontView *tf = (*(const SFontView *MATCH_VOLATILE *)&g_graphicsManager.m_font);
        Set2DTexture((tf ? tf : tf)->texture);      // ONLY-MATCHING: equal arms
        for (int i = 0; i < 4; i++) {
            CVec2 at = AddFirst(step, org);
            Draw2DRects((const C2DColour *)&shadow, &at, g_2dCorners, n, g_2dUVs);
            if (i & 1)
                step.x = 0.0f - step.x;
            else
                step.y = 0.0f - step.y;
        }
        Draw2DRects((const C2DColour *)&mainCol, &org, g_2dCorners, n, g_2dUVs);
    }
}

// Copies a CVec2 field by field.
static inline void SetVec2(CVec2 &dst, const CVec2 &v)
{
    dst.x = v.x;
    dst.y = v.y;
}

// FUNCTION: 0x000b79a0
// Empties the tally: no sprites, nothing moving. `dict` and the two layers (texts, icons) are where its sprites come from.
// The two zeros must not become a named variable: that would change the stack frame.
void CFeTallyObj::Init(CFeTexDict *dict, int layerA, int layerB)
{
    m_bannerText = 0;
    for (int i = 0; i < 2; i++) {
        m_sprite[i] = 0;
        m_extra[i] = 0;
        m_pulsing[i] = 0;
        m_turnedBright[i] = 0;
        m_turnedBack[i] = 0;
    }
    m_dict = dict;
    m_layerA = layerA;
    m_layerB = layerB;
    for (int j = 0; j < 2; j++) {
        SetVec2(m_v[0][j], CVec2(0.0f, 0.0f));
        SetVec2(m_v[1][j], CVec2(0.0f, 0.0f));
    }
    m_textStartTime = -1.0f;
    m_banner = 0;
    m_pairMeeting = 0;
    m_dropping = 0;
}

// Shows `text` as the banner (sprite m_bannerText), centred at the top; `style` picks the colours.
static __forceinline void ShowPrompt(CFeTallyObj *t, const wchar_t *text, int style, const CVec4 *colour)
{
    CVec2 pivot(g_k3B1684, 0.0f);           // 0.5, which must come from 0x3B1684
    CVec2 pos(0.0f, 0.0f);
    ((CHudSprite *)t->m_bannerText)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, colour, style, 0, 0, krCountTextSize, text, 0, FLT_MAX);
}

// FUNCTION: 0x000b7a30 ?FeTallySetMode@@
// The next step of the tally, by `mode`: 0-4 a banner in one of four styles, 5 one text in the middle, 6 a text for each
// player, 7 / 8 one / two icons (`inv`, `inv2` = their textures), 9 the icons glow, 10 the two icons move to the middle,
// 11 they glow or shrink away, 12 icon and banner, 13 the icon drops down.
// The order of the cases, and that each ends in `return`, must stay.
void __stdcall FeTallySetMode(CFeTallyObj *t, int parent, const wchar_t *text, const wchar_t *text2, int mode, int inv, int inv2)
{
    TallySetParent(t, parent);
    switch (mode) {
    case 0:
        t->FreeAll();
        t->FreeSprites();
        ShowPrompt(t, text, 1, &kTallyWhite);
        return;
    case 1:
        t->FreeSprites();
        ShowPrompt(t, text, 4, &kTallyWhite);
        return;
    case 2:
        t->FreeAll();
        t->FreeSprites();
        ShowPrompt(t, text, 1, &kTallyWhite);
        return;
    case 3:
        t->FreeAll();
        t->FreeSprites();
        ShowPrompt(t, text, 2, &kTallyWhite);
        return;
    case 4:
        t->FreeAll();
        t->FreeSprites();
        ShowPrompt(t, text, 3, &kTallyWhite);
        return;
    case 5:
        TallyShowCentre(t, parent, text);
        return;
    case 6:
        TallyShowPair(t, parent, text, text2);
        return;
    case 7:
        t->FreeSprites();
        t->Rebuild(parent, inv);
        return;
    case 8:
        t->FreeSprites();
        t->RebuildPair(inv, parent, inv2);
        return;
    case 9: {
        int i = 0;
        do {
            RestartSprite((CFeSprite *)t->m_extra[i], 1);
        } while (++i < 2);
        return;
    }
    case 12:
        t->FreeSprites();
        t->FreeAll();
        t->Rebuild(parent, inv);
        ShowPrompt(t, text, 5, &g_hudManager.white);
        return;
    case 13:
        t->m_dropping = 1;
        return;
    case 10:
        t->m_pairMeeting = 1;
        return;
    case 11: {
        int i = 0;
        if (inv) {
            do {
                RestartSprite((CFeSprite *)t->m_extra[i], 1);
            } while (++i < 2);
        } else {
            do {
                STallySpriteState *s = (STallySpriteState *)t->m_extra[i];
                if (s) {
                    s->anim.state = 0x21;
                    s->anim.flags = 1;
                    s->anim.time = 0.0f;
                }
            } while (++i < 2);
        }
        return;
    }
    }
}

// Frees a sprite and forgets it. `s` must be a reference.
static __forceinline void FreeTallySprite(CFeTexDict *dict, int layer, CFeSpriteDef *&s)
{
    dict->Free(layer, s);
    s = 0;
}

// FUNCTION: 0x000b7e60 ?Update@CFeTally@@QAEXM@Z
// Per-frame update: a new text swells for 0.4 s and shrinks back, and changes to its bright form and back while it
// does; the icons' clocks run. Then the icon that drops (mode 13) moves down to y 255, or the two icons (mode 10) move
// to the middle, where the first to arrive removes the other. `half` must stay a local for the first slide only.
void CFeTally::Update(float dt)
{
    CFeTallyObj *t = (CFeTallyObj *)this;
#define TALLY_TEXT(i) (t->m_text[i])
#define TALLY_PARENT (t->m_parent)
    float elapsed = g_audioTime - t->m_textStartTime;
    for (int i = 0; i < 2; i++) {
        if (!t->m_pulsing[i] || !t->m_sprite[i])
            continue;
        if (elapsed > 0.8f) {
            t->m_pulsing[i] = 0;
            t->m_sprite[i]->size = t->m_v[1][i];
            t->m_sprite[i]->pos = t->m_v[0][i];
            continue;
        }
        if (TALLY_TEXT(i)) {
            if (!t->m_turnedBright[i]) {
                if (elapsed > krFirstCueTime) {
                    if (i == 0) {
                        if (t->m_banner)
                            t->ShowCentre(TALLY_PARENT, true, TALLY_TEXT(0));
                        else
                            t->ShowLeft(TALLY_PARENT, true, TALLY_TEXT(0));
                    } else {
                        t->ShowRight(TALLY_PARENT, true, TALLY_TEXT(i));
                    }
                    t->m_turnedBright[i] = 1;
                }
            }
            if (!t->m_turnedBack[i] && elapsed > krNextRowTimeB) {
                if (i == 0) {
                    if (t->m_banner)
                        t->ShowCentre(TALLY_PARENT, false, TALLY_TEXT(0));
                    else
                        t->ShowLeft(TALLY_PARENT, false, TALLY_TEXT(0));
                } else {
                    t->ShowRight(TALLY_PARENT, false, TALLY_TEXT(i));
                }
                t->m_turnedBack[i] = 1;
            }
        }
        float f;
        if (elapsed > krSwellSpan)
            f = krSwellSpan - (elapsed - krSwellSpan);
        else
            f = elapsed;
        float half = f * 0.5f;
        const CVec2 &pos = t->m_v[0][i];
        CVec2 grow = t->m_v[1][i] * half;
        CVec2 size = CVec2(grow.x + t->m_v[1][i].x, grow.y + t->m_v[1][i].y);
        t->m_sprite[i]->size = size;
        // must be statements of their own
        grow.x *= -0.5f;
        grow.y *= -0.5f;
        t->m_sprite[i]->pos = grow + pos;
    }
    for (short i = 0; i < 2; i++) {
        STallySpriteState *e = (STallySpriteState *)t->m_extra[i];
        if (e)
            e->anim.time += dt;
    }
    if (t->m_dropping) {
        CFeSpriteDef *s = t->m_extra[0];
        CVec2 p = s->pos;
        if (p.y >= 255.0f) {
            p.y = 255.0f;
            s->pos = p;
            STallyAnim *tail = &((STallySpriteState *)t->m_extra[0])->anim;
            tail->state = 2;
            tail->time = 0.0f;
            t->m_dropping = 0;
        } else {
            p.y += krRowTallySlide / (1.0f / dt);
            s->pos = p;
        }
    }
    CVec2 half(0.5f, 0.0f);
    if (t->m_pairMeeting) {
        CFeSpriteDef *s = t->m_extra[0];
        if (s) {
            CVec2 q;
            q = s->pos + s->size * half;
            if (q.x >= 0.0f) {
                CVec2 c(0.0f, q.y);
                s->pos = c - s->size * CVec2(0.5f, 0.0f);
                t->m_pairMeeting = 0;
                if (t->m_extra[1])
                    FreeTallySprite(t->m_dict, t->m_layerB, t->m_extra[1]);
            } else {
                CVec2 c(q.x + 120.0f / (0.8f / dt), q.y);
                s->pos = c - s->size * CVec2(0.5f, 0.0f);
            }
        }
        s = t->m_extra[1];
        if (s) {
            if (t->m_pairMeeting) {
                CVec2 q;
                q = s->pos + s->size * CVec2(0.5f, 0.0f);
                if (q.x <= 0.0f) {
                    s->pos = CVec2(0.0f, q.y) - s->size * CVec2(0.5f, 0.0f);
                    t->m_pairMeeting = 0;
                    if (t->m_extra[0])
                        FreeTallySprite(t->m_dict, t->m_layerB, t->m_extra[0]);
                } else {
                    CVec2 c(q.x - 120.0f / (0.8f / dt), q.y);
                    s->pos = c - s->size * CVec2(0.5f, 0.0f);
                }
            }
        }
    }
}
#undef TALLY_TEXT
#undef TALLY_PARENT

// FUNCTION: 0x000b8360
// Frees the two texts.
void CFeTallyObj::FreeSprites()
{
    for (int i = 0; i < 2; i++) {
        if (m_sprite[i]) {
            m_dict->FreeInline(m_sprite[i], m_layerA);
            m_sprite[i] = 0;
        }
    }
}

// FUNCTION: 0x000b8410
// Frees the two icons. The nested blocks must stay.
void CFeTallyObj::FreeAll()
{
    {
        {
            {
                {
                    long i = 0;
                    while (i < 2) {
                        if (m_extra[i]) {
                            CFeSpriteDef **tmp0 = m_extra;
                            m_dict->FreeInline(tmp0[i], m_layerB);
                            m_extra[i] = 0;
                        }
                        i++;
                    }
                }
            }
        }
    }
}

// FUNCTION: 0x000b84c0
// Shows `text` in the middle, `second` = in its bright form. ShowLeft and ShowRight do the same for player 1 and 2.
void CFeTallyObj::ShowCentre(int parent, bool second, const wchar_t *text)
{
    int style = (second != 0) + 1;
    if (!m_sprite[0])
        m_sprite[0] = m_dict->Alloc(parent, m_layerA);
    CVec2 pivot(0.5f, 0.0f);
    CVec2 pos(0.0f, 55.0f);
    ((CHudSprite *)m_sprite[0])->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &kTallyWhite, style, 1, 0, krValueTextSize, text, 0, FLT_MAX);
}

// FUNCTION: 0x000b8550
void CFeTallyObj::ShowLeft(int parent, bool second, const wchar_t *text)
{
    CONV_STACK(text);
    if (text) {
        int style = (second != 0) + 1;
        if (!m_sprite[0])
            m_sprite[0] = m_dict->Alloc(parent, m_layerA);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 pos(-120.0f, 55.0f);
        ((CHudSprite *)m_sprite[0])->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &kTallyWhite, style, 1, 0, krValueTextSize, text, 0, FLT_MAX);
    }
}

// FUNCTION: 0x000b85f0
void CFeTallyObj::ShowRight(int parent, bool second, const wchar_t *text)
{
    CONV_STACK(text);
    if (text) {
        int style = (second != 0) + 1;
        if (!m_sprite[1])
            m_sprite[1] = m_dict->Alloc(parent, m_layerA);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 pos(120.0f, 55.0f);
        ((CHudSprite *)m_sprite[1])->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &kTallyWhite, style, 1, 0, krValueTextSize, text, 0, FLT_MAX);
    }
}

// FUNCTION: 0x000b8690 ?Rebuild@CFeTallyObj@@QAEXHH@Z
// Shows the icon with the texture `inv` in the middle.
void CFeTallyObj::Rebuild(int parent, int inv)
{
    if (*(CFeSpriteDef * MATCH_VOLATILE *)&m_extra[0]) {   // ONLY-MATCHING: volatile
        m_dict->Free(m_layerB, m_extra[0]);
        m_extra[0] = 0;
    }
    CVec2 size(krMedalSize, krMedalSize);
    CVec2 pivot(0.5f, 0.0f);
    CVec2 anchor(0.0f, 55.0f);
    int layer = m_layerB;
    CFeTexDict *dict = m_dict;
    m_extra[0] = dict->Alloc(parent, layer);
    SetupTallySprite(m_extra[0], &anchor, &pivot, &size, inv, 0);
    char *tail = (char *)m_extra[0] + 0x20;
    *(tail + 0xc) = 2;
    *(float *)(tail + 8) = 0.0f;
}

// FUNCTION: 0x000b8730 ?RebuildPair@CFeTallyObj@@QAEXHHH@Z
// Shows an icon for each player, left and right of the middle; `invLeft` / `invRight` = their textures, 0 = no change.
void CFeTallyObj::RebuildPair(int invLeft, int parent, int invRight)
{
    CONV_STACK_ASM(parent);     // ONLY-MATCHING: `parent` stays on the stack
    if (invLeft) {
        if (*(CFeSpriteDef * MATCH_VOLATILE *)&m_extra[0]) {   // ONLY-MATCHING: volatile
            m_dict->Free(m_layerB, m_extra[0]);
            m_extra[0] = 0;
        }
        CVec2 size(krMedalSize, krMedalSize);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 anchor(-120.0f, 55.0f);
        m_extra[0] = m_dict->Alloc(parent, m_layerB);
        SetupTallySprite(m_extra[0], &anchor, &pivot, &size, invLeft, 0);
        char *tail = (char *)m_extra[0] + 0x20;
        *(tail + 0xc) = 2;
        *(float *)(tail + 8) = 0.0f;
    }
    if (invRight) {
        if (m_extra[1]) {
            m_dict->Free(m_layerB, m_extra[1]);
            m_extra[1] = 0;
        }
        CVec2 size(krMedalSize, 70.0f);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 anchor(120.0f, 55.0f);
        m_extra[1] = m_dict->Alloc(parent, m_layerB);
        SetupTallySprite(m_extra[1], &anchor, &pivot, &size, invRight, 0);
        char *tail = (char *)m_extra[1] + 0x20;
        *(tail + 0xc) = 2;
        *(float *)(tail + 8) = 0.0f;
    }
}

extern float g_fe_56FD58;
float g_fe_56FD58 = 640.0f;                              // 0x0056fd58 (initialiser 0x2A2340)
