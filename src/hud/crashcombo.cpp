// CB3HUDCrashCombo (vtable 0x3AB32C): the line of reasons under CRASHED!, such as "Into The Wall + ...", in slanted text.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"

const float krPopupTime = 0.6f;

#include "core/consts/screen.h"
#include "hud/crashcombo.h"
#include "score/scoremessage.h"
#include "core/conv.h"
#include "net/fesprites.h"
#include "cg1/twod.h"
#include "render/graphicsmgr.h"

#include "fx/fxtypes.h"
#include "core/rdataconst.h"                    // g_k3B1684

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename
// or move them alone.
const float krPopupPanelHeight = 32.0f;
const float krPopupTextHeight  = 25.0f;
const float krPopupSlantShare  = 0.6f;
const float krPopupSlideTime   = 0.1f;
const float krPopupStartScale  = 1.5f;
static const unsigned short kSpaceText[] = { ' ', 0 };                  // 0x00388678 (must stay arrays: equal string literals would be one object for the whole program)
static const unsigned short kPlusText[]  = { '+', ' ', 0 };             // 0x0038867C

const float krReasonLineWidth = krScreenWidth;                          // 0x0054F5B0 640
const CVec2 kPopupTexelScale(1.0f / krReasonLineWidth, 1.0f / krPopupTextHeight); // 0x003FCD30 0.0015625
const float krComboSlantShare = krPopupSlantShare;                      // 0x0054F5AC 0.6

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants99(float r) { return r * krPopupSlideTime; }

// FUNCTION: 0x0004e3b0
// Makes this sprite draw the reason line. `scale` is the share of `extent` by which it lies left of and above `origin`; ctx
// is the racer's message ring.
void CHudSprite::SetPopupBar(const CVec2 *origin, const CVec2 *extent, const CVec2 *scale, void *ctx)
{
    CONV_STACK_THIS();
    CPopupBarCtx *c = (CPopupBarCtx *)&u;
    c->timer = 0.0f;
    c->owner = (char *)ctx;
    c->last = -1;
    CVec2 offset = *extent * *scale;
    CVec2 p = *origin - offset;
    pos = p;
    size = *extent;
    colour = g_hudManager.barColour;
    draw = HudDrawCrashComboLine;
}
float MeasureFontAdvance(const CFont *font, const unsigned short *text);   // 0x001C0FE0
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *corners, int count,
                const CVec2 *uvs);   // 0x001C7710

// Must stay a wrapper: a direct call from HudDrawCrashComboLine changes how WStrFormat takes its arguments.
static __forceinline void FormatScoreLineW(int index, UTF16 *buf, int size, const CScoreMessage *msg)
{
    FormatScoreLine(buf, size, index, msg);
}
int LayoutSlantedText(const CVec2 *scale, const CVec2 *offset, const UTF16 *text, const CHudSprite *spr);

// FUNCTION: 0x0004e450 HudDrawCrashComboLine
// Draws the score lines of the pop-up's message ring (CFxSlot ctx->owner, NextEntry 0x17AE50 from the slot's
// newest entry) right to left from the sprite's right edge: each "[+ ]<msg> " (FormatScoreLine) is laid out
// slanted (LayoutSlantedText), drawn four times as a black outline offset by +-(1.2 sx, 1.2 sy) and once in
// the colour (white over the bar colour, faded in by the timer). The timer (ctx +0) first scales the newest line
// in from 1.5x about its centre (t <= 0.5 s), then slides it in from the right (0.5..0.6 s).
void HudDrawCrashComboLine(CHudSprite *spr, void *ctxp)
{
    CPopupBarCtx *ctx = (CPopupBarCtx *)ctxp;
    CVec2 scale;
    scale = spr->size * kPopupTexelScale;
    CVec2 zero(0.0f, 0.0f);
    float grow = 1.0f;
    float slide = 1.0f;
    if (ctx->timer > 0.0f) {
        static float s_half = g_k3B1684;    // 0x00754BF8 (guard bit 0x754BFC, initialised at first use)
        if (ctx->timer > s_half) {
            slide = 1.0f - ClampF((ctx->timer - s_half) * 10.0f, 0.0f, 1.0f);
            grow = 0.0f;
        } else {
            float t = 1.0f - ClampF(ctx->timer * 1.9999999f, 0.0f, 1.0f);
            grow = t * t;
        }
    }
    CVec2 at;
    at.x = *(MATCH_VOLATILE float *)&spr->size.x + spr->pos.x;      // ONLY-MATCHING: volatile, so that size.x is loaded first
    at.y = spr->pos.y;
    float lead = scale.x * 46.0f;
    CVec4 col = Lerp(g_hudManager.barColour, g_hudManager.white, grow) * spr->colour;
    CVec4 shadow;
    shadow.v = _mm_setzero_ps();
    shadow.w = spr->colour.w;
    CVec2 offs[4];
    offs[0] = scale * 1.2f;
    offs[1] = CVec2(0.0f, 0.0f) - offs[0];
    offs[2].x = offs[0].x;
    offs[2].y = offs[1].y;
    offs[3] = CVec2(0.0f, 0.0f) - offs[2];
    Set2DTexture(*(C2DTexture **)((char *)g_graphicsManager.m_font + 4));
    // ctx->owner must be read again at each use
    void *msg;
    if (((char *)ctx->owner)[0x11B]) {
        msg = 0;
    } else {
        CFxSlot *owner = (CFxSlot *)ctx->owner;
        owner->m_readIndex = (short)((owner->m_tail + 15) % 16);
        owner->m_readBackwards = true;
        msg = owner->NextEntry();
    }
    int idx = ((CFxSlot *)ctx->owner)->m_count - 1;
    UTF16 buf[0x40];
    while (msg) {
        FormatScoreLineW(idx, buf, 0x40, (const CScoreMessage *)msg);
        // ONLY-MATCHING: the volatile read and BLOCK_BORDER, for the place where the call above cleans up its stack
        const CFont *font = *(const CFont *MATCH_VOLATILE *)&g_graphicsManager.m_font;
        BLOCK_BORDER(measure)
        float w = MeasureFontAdvance(font, (const unsigned short *)buf);
        w = w * scale.x * krPopupTextHeight;
        at.x -= w * slide + lead;
        slide = 1.0f;
        lead = 0.0f;
        int n = LayoutSlantedText(&scale, &at, buf, spr);
        if (n > 0) {
            if (1.0f > grow) {
                float f = LerpF(krPopupStartScale, 1.0f, grow);
                float k = 1.0f - f;
                float midX = (g_2dCorners[n - 1].x + g_2dCorners[0].x) * g_k3B1684;
                float midY = spr->size.y * g_k3B1684 + spr->pos.y;
                CVec2 c(midX * k, midY * k);
                // ONLY-MATCHING: the inner loop runs once; it keeps the compiler from unrolling the outer one.
                for (int j = 0; j < n; j++) {
                    for (int pass = 0; pass < 1; pass++)
                        g_2dCorners[j] = g_2dCorners[j] * f + c;
                }
                grow = 1.0f;
            }
            for (int k = 0; k < 4; k++)
                Draw2DTexturedStrip(&shadow, &offs[k], g_2dCorners, n, g_2dUVs);
            Draw2DTexturedStrip(&col, &zero, g_2dCorners, n, g_2dUVs);
        }
        if (0.0f > at.x)
            return;
        col = g_hudManager.white * spr->colour;
        idx--;
        msg = ((CFxSlot *)ctx->owner)->NextEntry();
    }
}

// The bitmap font as this file sees it (the full CFont/CFontGlyph are in render/eatrax.h, which clashes with the
// CFont of hud/hudwidget.h).
struct SPopGlyph
{
    CVec2          uv;                  // 0x00 (uv.x < 0: nothing to draw)
    CVec2          uvSize;              // 0x08
    CVec2          offset;              // 0x10
    float          advance;             // 0x18
    unsigned short code;                // 0x1C
};
struct SPopFont
{
    int            m_00;
    void          *texture;             // 0x04
    CVec2          texSize;             // 0x08
    char           pad10[0x1C - 0x10];
    SPopGlyph     *last;                // 0x1C
    SPopGlyph     *buckets[128];        // 0x20
    const SPopGlyph *Find(unsigned short c) const
    {
        const SPopGlyph *g = buckets[c & 0x7F];
        while (g->code != c && g != last)
            g++;
        return g;
    }
};

static __forceinline void SetXY(CVec2 &p, float x, float y)
{
    p.x = x;
    p.y = y;
}

// Slants one text corner: the further above `bottom`, the further right.
static __forceinline void SkewX(float &x, float y, float bottom, float slant)
{
    x += (bottom - y) * slant;
}

// FUNCTION: 0x0004e960
// Lays a line of slanted text out as one triangle strip in g_2dCorners / g_2dUVs, five points a glyph with one more between
// glyphs, and returns the number of points. The order of the statements in the loop must stay.
int LayoutSlantedText(const CVec2 *scale, const CVec2 *offset, const UTF16 *text, const CHudSprite *spr)
{
    CVec2 off = *offset;
    const SPopFont *font = (const SPopFont *)g_graphicsManager.m_font;
    const SPopGlyph *g = font->Find(*text);
    CVec2 *c = g_2dCorners;
    CVec2 *uv = g_2dUVs;
    float bottom = spr->size.y + spr->pos.y;
    float slant = scale->x;
    slant *= krComboSlantShare;
    slant *= 0.6f;
    CVec2 size = font->texSize;
    size = size * *scale;
    size = size * krPopupTextHeight;
    unsigned int n = 0;
    for (;;) {
        if (g->uv.x >= 0.0f) {
            if (n > 0x1f7)
                return n;
            c[3] = off + g->offset * size;
            uv[3] = g->uv;
            c[2] = g->uvSize * size + c[3];
            uv[2] = g->uv + g->uvSize;
            SetXY(c[1], c[3].x, c[2].y);
            SetXY(uv[1], uv[3].x, uv[2].y);
            SetXY(c[4], c[2].x, c[3].y);
            SetXY(uv[4], uv[2].x, uv[3].y);
            SkewX(c[1].x, c[1].y, bottom, slant);
            SkewX(c[2].x, c[2].y, bottom, slant);
            float &x3 = c[3].x;             // must be named before the copy below
            c[0] = c[1];
            SkewX(x3, c[3].y, bottom, slant);
            SkewX(c[4].x, c[4].y, bottom, slant);
            uv[0] = uv[1];
            c += 5;
            uv += 5;
            n += 5;
        }
        text++;
        if (!*text)
            return n;
        c[0] = c[-1];
        uv[0] = uv[-1];
        c++;
        uv++;
        n++;
        off.x += g->advance * size.x;
        g = ((const SPopFont *)g_graphicsManager.m_font)->Find(*text);
    }
}

// FUNCTION: 0x0004ed40
// The text of one message with a space behind it, and with "+ " in front unless it is the first (index 0).
void FormatScoreLine(UTF16 *buf, int size, int index, const CScoreMessage *msg)
{
    CONV_STACK(size);
    if (index)
        buf = WStrCpy(buf, kPlusText);
    GetScoreMessageText(msg, buf);
    const UTF16 *s = kSpaceText;
    UTF16 *p = buf;
    while (*p)
        p++;
    *p = *s;
    while (*s) {
        s++;
        p++;
        *p = *s;
    }
}

// FUNCTION: 0x0004edc0 ?Init@CB3HUDCrashCombo@@QAE_NHHH@Z
bool CB3HUDCrashCombo::Init(int player, int anchor, int flags)
{
    CONV_STACK_THIS();
    CB3HUDComponent::Init(1, player, 2, 0, anchor, flags);
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    m_progress = (CRaceProgress *)&g_raceState.racerPool[player].progress;
    m_spriteA = view->AllocSprite(pool, m_root);
    m_spriteB = view->AllocSprite(pool, m_root);
    CVec2 panelSize(krScreenWidth, krPopupPanelHeight);
    CVec2 panelPivot(0.0f, 0.0f);
    CVec2 panelAnchor(0.0f, krLetterboxBottomBarTop - krPopupPanelHeight);
    ((CFeSpriteSetup *)m_spriteB)->SetupPanel(&panelAnchor, &panelPivot, &panelSize);
    m_bar = m_spriteA;
    CVec2 scale(0.0f, 0.5f);
    CVec2 extent(krScreenWidth, krPopupTextHeight);
    CVec2 origin(0.0f, krLetterboxBottomBarTop - 16.0f);
    m_bar->SetPopupBar(&origin, &extent, &scale, *(void **)((char *)m_progress + 0x278));
    return true;
}

// FUNCTION: 0x0004eee0
// Starts the animation of the line when a message has been added, and else runs its time down.
void CB3HUDCrashCombo::Update(float dt)
{
    if (*(char *)(*(char **)((char *)m_progress + 0xC8) + 0x18FA)) {
        CPopupBarCtx *c = (CPopupBarCtx *)&m_bar->u;
        if (c->last != *(int *)(c->owner + 0x100)) {
            c->timer = krPopupTime;
            c->last = *(int *)(c->owner + 0x100);
            return;
        }
        c->timer -= dt;
        if (c->timer < 0.0f)
            c->timer = 0.0f;
    } else {
        ((CPopupBarCtx *)&m_bar->u)->last = -1;
    }
}

// FUNCTION: 0x0004ef50
// Slides the bar sprite in from below and fades the root sprite's alpha.
void CB3HUDCrashCombo::UpdateTransition(float t, bool fadeIn, int state, int prevState)
{
    if ((t == 1.0f && !fadeIn) || (t == 0.0f && fadeIn))
        SetVisible(fadeIn);
    if (fadeIn)
        t = 1.0f - t;
    CVec2 base(0.0f, krLetterboxBottomBarTop - krPopupPanelHeight);
    CVec2 p = CVec2(t * 0.0f, krLetterboxBottomBarHeight * t) + base;     // must stay a sum of whole vectors, though x is 0
    m_spriteB->pos = p;
    CVec4 colour;
    colour.x = 1.0f;
    colour.y = 1.0f;
    colour.z = 1.0f;
    colour.w = 1.0f - t;
    m_root->colour = colour;
}
