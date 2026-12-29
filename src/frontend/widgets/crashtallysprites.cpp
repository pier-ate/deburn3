// CFeTallyObj: the pictures and texts of the tally at the end of a crash event: a banner at the top, one or two texts
// that count up, and one or two round icons (70x70: medal or bonus) that spin, glow or drop. With two of them,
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
#include "fx/fxtypes.h"                 // g_crashScore
#include "game/b3game.h"                // g_game.IsSplitScreen
#include "game/racers.h"                // g_raceState
#include "game/eventrequest.h"          // g_game.crashSetup2P
#include "vehicle/snapshotbuffer.h"     // g_session
#include "world/entitymgr.h"            // g_worldTime
#include "frontend/fetext.h"            // FormatMoney
#include "frontend/raceresults.h"       // FormatWithText
#include "frontend/helpbar.h"
#include "gamemodes/onlinemodeglobals.h" // g_localCrashScore
#include "core/rdataconst.h"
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
const float krRowTallySlide = krTilePixels * 12.5f;                     // 0x0056FBE8 200, the speed of an icon that drops, a second
const float krSwellSpan = krPeakTime;                                   // 0x0056FBC4 0.4
const float krFirstCueTime = krRowTime * 0.42f;                         // 0x0056FB98 0.336 a new text turns bright now
const float krNextRowTimeB = krRowTime * 0.62f;                         // 0x0056FC40 0.496 and back now
const float krTallyShakeRate = krTwoPi * 2.5f;                          // 0x0056FB90 15.708 the angle of the whole spin
const float krRowShadowScale = krShrunkScale * 0.05f;                   // 0x0056FC3C 0.035

// Never called: it only keeps constants in the file that the game's file has too. Several of them stand as plain
// numbers in the code below and must stay so.
inline float UnplacedConstants282(float r) { return r * krHalf + r * krColumnOffset + r * krCountY + r * krLowestY + r * krFullAlpha + r * krSlideTime + r * krStampHalf + r * krBounceHalf + r * krFlashRate + r * krFlashTop + r * krSwellHeight + r * krLargeScale + r * krShakeEnd + r * krSquashEnd + r * krSwellEnd + r * krDropEnd + r * krSwingRate + r * krBounceTop + r * krDropDepth + r * krDropRange + r * krNormalScale; }

// Starts the icon's animation `state` (the effect bits of DrawTallySprite) from the beginning.
static __forceinline void RestartSprite(CFeSprite *spr, unsigned char state)
{
    STallySprite *s = (STallySprite *)spr;
    if (s) {
        s->anim.state = state;
        s->anim.time = 0.0f;
    }
}

// Keeps the rectangle of text `i` at rest; Update swells the text from it.
static __forceinline void CopyRects(CFeTallyObj *t, int i, const CFeSpriteDef *sp)
{
    const int *r = (const int *)sp;
    ((int *)&t->m_textRest[0][i])[0] = r[0];
    ((int *)&t->m_textRest[0][i])[1] = r[1];
    ((int *)&t->m_textRest[1][i])[0] = r[2];
    ((int *)&t->m_textRest[1][i])[1] = r[3];
}

static __forceinline void ShowBanner(CFeTallyObj *t, const wchar_t *text, int style, const CVec4 *colour);

// The tally's sprites go under `parent`; its own sprite is allocated on first use.
static __forceinline void TallySetParent(CFeTallyObj *t, int parent)
{
    t->m_parent = parent;
    if (!t->m_bannerText)
        t->m_bannerText = t->m_pool->Alloc(parent, t->m_textLayer);
}

// The centre row shows `text` (TALLYMODE_POINTS).
static __forceinline void TallyShowCentre(CFeTallyObj *t, int parent, const wchar_t *text)
{
    if (!t->m_textSprites[0] && text)
        t->ShowCentre(parent, false, text);
    CopyRects(t, 0, t->m_textSprites[0]);
    t->m_text[0] = text;
    t->m_textStartTime = g_audioTime;
    t->m_pulsing[0] = 1;
    t->m_turnedBright[0] = 0;
    t->m_turnedBack[0] = 0;
    t->m_centred = 1;
}

// The left and right rows show `text` and `text2` (TALLYMODE_POINTS_PAIR).
static __forceinline void TallyShowPair(CFeTallyObj *t, int parent, const wchar_t *text, const wchar_t *text2)
{
    for (int i = 0; i < 2; i++) {
        if (!t->m_textSprites[i]) {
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
        CopyRects(t, i, t->m_textSprites[i]);
        if (i == 0)
            t->m_text[i] = text;
        else
            t->m_text[i] = text2;
        t->m_textStartTime = g_audioTime;
        t->m_pulsing[i] = 1;
        t->m_turnedBright[i] = 0;
        t->m_turnedBack[i] = 0;
        t->m_centred = 0;
    }
}

// Must stay a wrapper: a direct call changes the registers of Setup (0xB6ED0).
static __forceinline void SetupTallySprite(CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot,
                                           const CVec2 *size, int texture, int number)
{
    ((CFeTallySprite *)spr)->Setup(anchor, pivot, size, texture, number);
}

// FUNCTION: 0x000b6ed0
// Makes the sprite a tally icon at anchor - pivot * size, white. `texture` is a CTexture, `number` what DrawTallySprite shows.
void CFeTallySprite::Setup(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int texture,
                           int number)
{
    CONV_STACK(texture);
    CONV_STACK(number);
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
    STallyAnim *d = (STallyAnim *)&invSize;
    d->texture = (CTexture *)texture;
    d->number = number;
    d->time = 0.0f;
    d->state = 0;
    d->flags = 0;
}

struct SDrawRect { CVec2 lo, hi; };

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
    const STallyAnim *fx = (const STallyAnim *)ctx;
    CONV_EXPOSE(ctx);                   // ONLY-MATCHING
    float t = fx->time;
    bool glowOn = false;
    bool ringOn = fx->ringed;
    bool textOn = false;
    unsigned char bits = fx->state;
    CVec2 half = spr->size * 0.5f;
    CVec2 middle = half;
    CVec2 iconHalf = middle;
    CVec4 iconColour;
    iconColour = spr->colour;
    CVec2 ringHalf = middle;
    CVec4 ringColour;
    ringColour = spr->colour;
    CVec2 glowHalf = middle;
    CVec4 glowColour;
    glowColour = spr->colour;
    CVec2 numberPos = middle;
    float alphaLeft = 1.0f;
    float one = 1.0f;                   // ONLY-MATCHING: `* one` changes nothing

    if ((bits & TALLYFX_GLOW) && t < 0.5f) {
        float share = t * 2.0f;
        float scale = share + 1.0f;
        glowOn = true;                  // must stand before the two sizes
        glowHalf.x = glowHalf.x * scale;
        glowHalf.y = glowHalf.y * scale;
        glowColour.w *= 1.0f - share;
    }
    if ((bits & TALLYFX_SPIN) && t < 0.75f) {
        float left = 1.0f - t * 1.3333334f;
        left = left * left;
        float angle = left * left;
        angle *= krTallyShakeRate;
        iconHalf.x = (iconHalf.x * one) * Cos(angle);
    }
    if ((bits & TALLYFX_BOUNCE) && t < 0.6f) {
        float left = 1.0f - t * 1.6666666f;
        float scale = Cos(left * 9.424778f);
        scale *= left;
        scale *= left;
        scale *= 0.8f;
        scale += 1.0f;
        iconHalf.x = (iconHalf.x * one) * scale;
        ScaleRef(iconHalf.y, scale);
        if (t < 0.2f) {
            float alpha = t;
            alpha *= 5.0f;
            alpha *= iconColour.w;
            iconColour.w = alpha;
        }
    }
    if ((bits & TALLYFX_SWELL) && t < 0.5f) {
        float fromPeak = t * 4.0f - 1.0f;
        float swell = 1.0f - fromPeak * fromPeak;
        float scale = swell * swell * 0.5f + 1.0f;
        iconHalf.x = (scale * one) * iconHalf.x;
        ScaleRef(iconHalf.y, scale);
    }
    if ((bits & TALLYFX_NUMBER) && fx->number != 0 && t < 1.0f) {
        float risen = t * t;
        textOn = true;
        alphaLeft = 1.0f - risen;
        numberPos.y += (risen * (0.3f - 1.3f) - 0.3f) * spr->size.y;  // must stay a difference: it is not exactly -1.0f (0x3B1FB0)
    }
    if ((bits & TALLYFX_RING) && t < 0.4f) {
        float share = (t * one) * 2.5f;
        float scale = 4.0f - share * 3.0f;
        ringHalf.x = ringHalf.x * scale;
        ringHalf.y = ringHalf.y * scale;
        if (t < 0.3f) {
            float alpha = t * 3.3333333f;
            ringColour.w = alpha * ringColour.w;
        }
    }
    if (bits & TALLYFX_FADE) {
        if (t < 1.0f) {
            float alpha = 1.0f - t;
            iconColour.w = (iconColour.w * one) * alpha;
            ringColour.w = (ringColour.w * one) * alpha;
        } else {
            ringOn = false;
            iconColour.w = 0.0f;
        }
    }

    CTexture *tex = fx->texture;
    SDrawRect rc;
    rc.lo = middle - iconHalf;
    rc.hi = middle + iconHalf;
    SDrawRect uv;
    uv.lo.x = 0.0f;
    uv.lo.y = 0.0f;
    uv.hi.x = 1.0f;
    uv.hi.y = 1.0f;
    // the icon, its glow (added to the picture) and the ring
    Set2DTexture(tex);
    if (iconColour.w > 0.0f)
        Draw2DRects((const C2DColour *)&iconColour, &spr->pos, &rc.lo, 1, &uv.lo);
    if (glowOn) {
        rc.lo = middle - glowHalf;
        rc.hi = middle + glowHalf;
        Set2DMode(1);
        Draw2DRects((const C2DColour *)&glowColour, &spr->pos, &rc.lo, 1, &uv.lo);
        Set2DMode(0);
    }
    if (ringOn) {
        CTexture *strike = g_hudTextures->Find(kStrikeTexture);
        rc.lo = middle - ringHalf;
        rc.hi = middle + ringHalf;
        Set2DTexture(strike);
        Draw2DRects((const C2DColour *)&ringColour, &spr->pos, &rc.lo, 1, &uv.lo);
    }
    // the number: its glyphs side by side, drawn four times as a shadow, a little off to each corner, then once in colour
    if (textOn) {
        UTF16 buf[10];
        CONV_EXPOSE(buf);
        CVec2 *corner = g_2dCorners;
        int number = ((const STallyAnim *)ctx)->number;
        CVec2 *cornerUV = g_2dUVs;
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
        CVec2 ts = g_graphicsManager.m_font->texSize;
        CVec2 glyphScale = GlyphScale(ts, spr->size);
        const UTF16 *p = buf;           // must come after the glyph scale (0xB75F5)
        const CFont *font = g_graphicsManager.m_font;
        const CFontGlyph *glyph = font->Find(buf[0]);
        int n = 0;
        CVec2 tl;
        do {
            if (glyph->uv.x >= 0.0f) {
                CVec2 a = glyphScale * glyph->offset;
                CVec2 adv(pen, 0.0f);
                tl = CVec2(a.x + adv.x, a.y);
                *corner++ = tl;
                *cornerUV++ = glyph->uv;
                CVec2 ext = glyph->uvSize * glyphScale;
                *corner++ = tl + ext;
                *cornerUV++ = glyph->uv + glyph->uvSize;
                n++;
            }
            p++;
            c = *p;
            if (!c)
                break;
            pen = glyph->advance * glyphScale.x + pen;
            font = (*(const CFont *MATCH_VOLATILE *)&g_graphicsManager.m_font);   // ONLY-MATCHING: read again for each glyph
            glyph = font->Find(c);
        } while (true);

        float mid = (corner[-1].x + g_2dCorners[0].x) * 0.5f;
        CVec2 drop(mid, spr->size.y * 0.35f);
        CVec2 step;
        CVec2 pos = numberPos + spr->pos;
        CVec2 org = pos - drop;
        CVec4 mainCol;
        mainCol = spr->colour;
        mainCol.w = alphaLeft * spr->colour.w;
        CVec4 shadow, zero;
        zero.v = _mm_setzero_ps();
        shadow = zero;
        shadow.w = mainCol.w * alphaLeft;
        step = spr->size * krRowShadowScale;
        const CFont *tf = (*(const CFont *MATCH_VOLATILE *)&g_graphicsManager.m_font);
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
// Empties the tally: no sprites, nothing moving. `pool` and the two layers are where its sprites come from.
// The two zeros must not become a named variable: that would change the stack frame.
void CFeTallyObj::Init(CFeSpritePool *pool, int textLayer, int iconLayer)
{
    m_bannerText = 0;
    for (int i = 0; i < 2; i++) {
        m_textSprites[i] = 0;
        m_icons[i] = 0;
        m_pulsing[i] = 0;
        m_turnedBright[i] = 0;
        m_turnedBack[i] = 0;
    }
    m_pool = pool;
    m_textLayer = textLayer;
    m_iconLayer = iconLayer;
    for (int j = 0; j < 2; j++) {
        SetVec2(m_textRest[0][j], CVec2(0.0f, 0.0f));
        SetVec2(m_textRest[1][j], CVec2(0.0f, 0.0f));
    }
    m_textStartTime = -1.0f;
    m_centred = 0;
    m_pairMeeting = 0;
    m_dropping = 0;
}

// Shows `text` as the banner (sprite m_bannerText), centred at the top; `style` picks the colours.
static __forceinline void ShowBanner(CFeTallyObj *t, const wchar_t *text, int style, const CVec4 *colour)
{
    CVec2 pivot(kHalf, 0.0f);               // 0.5, which must come from 0x3B1684
    CVec2 pos(0.0f, 0.0f);
    ((CHudSprite *)t->m_bannerText)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, colour, style, 0, 0, krCountTextSize, text, 0, FLT_MAX);
}

// FUNCTION: 0x000b7a30 ?FeTallySetMode@@
// Shows the next text or icon of the tally, by `mode` (ETallyMode). For TALLYMODE_PAIR_RESULT `iconTexture` only says
// whether the icons glow (not 0) or are struck out.
// The order of the cases, and that each ends in `return`, must stay.
void __stdcall FeTallySetMode(CFeTallyObj *t, int parent, const wchar_t *text, const wchar_t *text2, int mode, int iconTexture, int iconTexture2)
{
    TallySetParent(t, parent);
    switch (mode) {
    // the banners
    case TALLYMODE_BANNER:
        t->FreeIcons();
        t->FreeTexts();
        ShowBanner(t, text, 1, &kTallyWhite);
        return;
    case TALLYMODE_BANNER_KEEP_ICONS:
        t->FreeTexts();
        ShowBanner(t, text, 4, &kTallyWhite);
        return;
    case TALLYMODE_GOLD:
        t->FreeIcons();
        t->FreeTexts();
        ShowBanner(t, text, 1, &kTallyWhite);
        return;
    case TALLYMODE_SILVER:
        t->FreeIcons();
        t->FreeTexts();
        ShowBanner(t, text, 2, &kTallyWhite);
        return;
    case TALLYMODE_BRONZE:
        t->FreeIcons();
        t->FreeTexts();
        ShowBanner(t, text, 3, &kTallyWhite);
        return;
    // the points
    case TALLYMODE_POINTS:
        TallyShowCentre(t, parent, text);
        return;
    case TALLYMODE_POINTS_PAIR:
        TallyShowPair(t, parent, text, text2);
        return;
    // the big icons
    case TALLYMODE_ICON:
        t->FreeTexts();
        t->ShowIcon(parent, iconTexture);
        return;
    case TALLYMODE_ICON_PAIR:
        t->FreeTexts();
        t->ShowIconPair(iconTexture, parent, iconTexture2);
        return;
    case TALLYMODE_GLOW: {
        int i = 0;
        do {
            RestartSprite((CFeSprite *)t->m_icons[i], TALLYFX_GLOW);
        } while (++i < 2);
        return;
    }
    case TALLYMODE_ICON_BANNER:
        t->FreeTexts();
        t->FreeIcons();
        t->ShowIcon(parent, iconTexture);
        ShowBanner(t, text, 5, &g_hudManager.lightBlue);
        return;
    case TALLYMODE_DROP:
        t->m_dropping = 1;
        return;
    case TALLYMODE_PAIR_MEETS:
        t->m_pairMeeting = 1;
        return;
    case TALLYMODE_PAIR_RESULT: {
        int i = 0;
        if (iconTexture) {
            do {
                RestartSprite((CFeSprite *)t->m_icons[i], TALLYFX_GLOW);
            } while (++i < 2);
        } else {
            do {
                STallySprite *icon = (STallySprite *)t->m_icons[i];
                if (icon) {
                    icon->anim.state = TALLYFX_GLOW | TALLYFX_RING;
                    icon->anim.ringed = 1;
                    icon->anim.time = 0.0f;
                }
            } while (++i < 2);
        }
        return;
    }
    }
}

// Frees a sprite and forgets it. `s` must be a reference.
static __forceinline void FreeTallySprite(CFeSpritePool *dict, int layer, CFeSpriteDef *&s)
{
    dict->Free(layer, s);
    s = 0;
}

// FUNCTION: 0x000b7e60 ?Update@CFeTally@@QAEXM@Z
// Per-frame update: a new text swells for 0.4 s and shrinks back, and changes to its bright form and back while it
// does; the icons' clocks run. Then the icon that drops moves down to y 255, or the two icons that meet move
// to the middle, where the first to arrive removes the other. `half` must stay a local for the first slide only.
void CFeTally::Update(float dt)
{
    CFeTallyObj *t = (CFeTallyObj *)this;
#define TALLY_TEXT(i) (t->m_text[i])
#define TALLY_PARENT (t->m_parent)
    float elapsed = g_audioTime - t->m_textStartTime;
    for (int i = 0; i < 2; i++) {
        if (!t->m_pulsing[i] || !t->m_textSprites[i])
            continue;
        if (elapsed > 0.8f) {
            t->m_pulsing[i] = 0;
            t->m_textSprites[i]->size = t->m_textRest[1][i];
            t->m_textSprites[i]->pos = t->m_textRest[0][i];
            continue;
        }
        if (TALLY_TEXT(i)) {
            if (!t->m_turnedBright[i]) {
                if (elapsed > krFirstCueTime) {
                    if (i == 0) {
                        if (t->m_centred)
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
                    if (t->m_centred)
                        t->ShowCentre(TALLY_PARENT, false, TALLY_TEXT(0));
                    else
                        t->ShowLeft(TALLY_PARENT, false, TALLY_TEXT(0));
                } else {
                    t->ShowRight(TALLY_PARENT, false, TALLY_TEXT(i));
                }
                t->m_turnedBack[i] = 1;
            }
        }
        // the text grows about its middle by up to a fifth, and back
        float fromRest;
        if (elapsed > krSwellSpan)
            fromRest = krSwellSpan - (elapsed - krSwellSpan);
        else
            fromRest = elapsed;
        float growth = fromRest * 0.5f;
        const CVec2 &pos = t->m_textRest[0][i];            // the place and, in [1], the size of the text at rest
        CVec2 grow = t->m_textRest[1][i] * growth;
        CVec2 size = CVec2(grow.x + t->m_textRest[1][i].x, grow.y + t->m_textRest[1][i].y);
        t->m_textSprites[i]->size = size;
        // must be statements of their own
        grow.x *= -0.5f;
        grow.y *= -0.5f;
        t->m_textSprites[i]->pos = grow + pos;
    }
    for (short i = 0; i < 2; i++) {
        STallySprite *icon = (STallySprite *)t->m_icons[i];
        if (icon)
            icon->anim.time += dt;
    }
    if (t->m_dropping) {
        CFeSpriteDef *icon = t->m_icons[0];
        CVec2 iconPos = icon->pos;
        if (iconPos.y >= 255.0f) {
            iconPos.y = 255.0f;
            icon->pos = iconPos;
            STallyAnim *anim = &((STallySprite *)t->m_icons[0])->anim;
            anim->state = TALLYFX_SPIN;
            anim->time = 0.0f;
            t->m_dropping = 0;
        } else {
            iconPos.y += krRowTallySlide / (1.0f / dt);
            icon->pos = iconPos;
        }
    }
    // The left icon moves right and the right one left, 120 in 0.8 s.
    CVec2 half(0.5f, 0.0f);
    if (t->m_pairMeeting) {
        CFeSpriteDef *icon = t->m_icons[0];
        if (icon) {
            CVec2 centre;               // of its upper edge
            centre = icon->pos + icon->size * half;
            if (centre.x >= 0.0f) {
                CVec2 newCentre(0.0f, centre.y);
                icon->pos = newCentre - icon->size * CVec2(0.5f, 0.0f);
                t->m_pairMeeting = 0;
                if (t->m_icons[1])
                    FreeTallySprite(t->m_pool, t->m_iconLayer, t->m_icons[1]);
            } else {
                CVec2 newCentre(centre.x + 120.0f / (0.8f / dt), centre.y);
                icon->pos = newCentre - icon->size * CVec2(0.5f, 0.0f);
            }
        }
        icon = t->m_icons[1];
        if (icon) {
            if (t->m_pairMeeting) {
                CVec2 centre;
                centre = icon->pos + icon->size * CVec2(0.5f, 0.0f);
                if (centre.x <= 0.0f) {
                    icon->pos = CVec2(0.0f, centre.y) - icon->size * CVec2(0.5f, 0.0f);
                    t->m_pairMeeting = 0;
                    if (t->m_icons[0])
                        FreeTallySprite(t->m_pool, t->m_iconLayer, t->m_icons[0]);
                } else {
                    CVec2 newCentre(centre.x - 120.0f / (0.8f / dt), centre.y);
                    icon->pos = newCentre - icon->size * CVec2(0.5f, 0.0f);
                }
            }
        }
    }
}
#undef TALLY_TEXT
#undef TALLY_PARENT

// FUNCTION: 0x000b8360
// Frees the two texts.
void CFeTallyObj::FreeTexts()
{
    for (int i = 0; i < 2; i++) {
        if (m_textSprites[i]) {
            m_pool->FreeInline(m_textSprites[i], m_textLayer);
            m_textSprites[i] = 0;
        }
    }
}

// FUNCTION: 0x000b8410
// Frees the two icons. The nested blocks must stay.
void CFeTallyObj::FreeIcons()
{
    {
        {
            {
                {
                    long i = 0;
                    while (i < 2) {
                        if (m_icons[i]) {
                            CFeSpriteDef **tmp0 = m_icons;
                            m_pool->FreeInline(tmp0[i], m_iconLayer);
                            m_icons[i] = 0;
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
    if (!m_textSprites[0])
        m_textSprites[0] = m_pool->Alloc(parent, m_textLayer);
    CVec2 pivot(0.5f, 0.0f);
    CVec2 pos(0.0f, 55.0f);
    ((CHudSprite *)m_textSprites[0])->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &kTallyWhite, style, 1, 0, krValueTextSize, text, 0, FLT_MAX);
}

// FUNCTION: 0x000b8550
void CFeTallyObj::ShowLeft(int parent, bool second, const wchar_t *text)
{
    CONV_STACK(text);
    if (text) {
        int style = (second != 0) + 1;
        if (!m_textSprites[0])
            m_textSprites[0] = m_pool->Alloc(parent, m_textLayer);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 pos(-120.0f, 55.0f);
        ((CHudSprite *)m_textSprites[0])->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &kTallyWhite, style, 1, 0, krValueTextSize, text, 0, FLT_MAX);
    }
}

// FUNCTION: 0x000b85f0
void CFeTallyObj::ShowRight(int parent, bool second, const wchar_t *text)
{
    CONV_STACK(text);
    if (text) {
        int style = (second != 0) + 1;
        if (!m_textSprites[1])
            m_textSprites[1] = m_pool->Alloc(parent, m_textLayer);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 pos(120.0f, 55.0f);
        ((CHudSprite *)m_textSprites[1])->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &kTallyWhite, style, 1, 0, krValueTextSize, text, 0, FLT_MAX);
    }
}

// FUNCTION: 0x000b8690 ?ShowIcon@CFeTallyObj@@QAEXHH@Z
// Shows the icon with the texture `iconTexture` in the middle.
void CFeTallyObj::ShowIcon(int parent, int iconTexture)
{
    if (*(CFeSpriteDef * MATCH_VOLATILE *)&m_icons[0]) {   // ONLY-MATCHING: volatile
        m_pool->Free(m_iconLayer, m_icons[0]);
        m_icons[0] = 0;
    }
    CVec2 size(krMedalSize, krMedalSize);
    CVec2 pivot(0.5f, 0.0f);
    CVec2 anchor(0.0f, 55.0f);
    int layer = m_iconLayer;
    CFeSpritePool *dict = m_pool;
    m_icons[0] = dict->Alloc(parent, layer);
    SetupTallySprite(m_icons[0], &anchor, &pivot, &size, iconTexture, 0);
    STallyAnim *anim = &((STallySprite *)m_icons[0])->anim;
    anim->state = TALLYFX_SPIN;
    anim->time = 0.0f;
}

// FUNCTION: 0x000b8730 ?ShowIconPair@CFeTallyObj@@QAEXHHH@Z
// Shows an icon for each player, left and right of the middle; `leftTexture` / `rightTexture` = their textures, 0 = no change.
void CFeTallyObj::ShowIconPair(int leftTexture, int parent, int rightTexture)
{
    CONV_STACK_ASM(parent);     // ONLY-MATCHING: `parent` stays on the stack
    if (leftTexture) {
        if (*(CFeSpriteDef * MATCH_VOLATILE *)&m_icons[0]) {   // ONLY-MATCHING: volatile
            m_pool->Free(m_iconLayer, m_icons[0]);
            m_icons[0] = 0;
        }
        CVec2 size(krMedalSize, krMedalSize);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 anchor(-120.0f, 55.0f);
        m_icons[0] = m_pool->Alloc(parent, m_iconLayer);
        SetupTallySprite(m_icons[0], &anchor, &pivot, &size, leftTexture, 0);
        STallyAnim *anim = &((STallySprite *)m_icons[0])->anim;
        anim->state = TALLYFX_SPIN;
        anim->time = 0.0f;
    }
    if (rightTexture) {
        if (m_icons[1]) {
            m_pool->Free(m_iconLayer, m_icons[1]);
            m_icons[1] = 0;
        }
        CVec2 size(krMedalSize, 70.0f);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 anchor(120.0f, 55.0f);
        m_icons[1] = m_pool->Alloc(parent, m_iconLayer);
        SetupTallySprite(m_icons[1], &anchor, &pivot, &size, rightTexture, 0);
        STallyAnim *anim = &((STallySprite *)m_icons[1])->anim;
        anim->state = TALLYFX_SPIN;
        anim->time = 0.0f;
    }
}

extern float g_feBackgroundWidth;
float g_feBackgroundWidth = 640.0f;                              // 0x0056fd58 (initialiser 0x2A2340)
