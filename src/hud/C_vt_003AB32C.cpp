// In-game HUD widget of vtable 0x3AB32C (provisional; config/tu_split.csv tu 92, 0x4E3B0-0x4F020).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/hud3ab32cwidget.h"
#include "score/scoremessage.h"
#include "core/conv.h"
#include "net/fesprites.h"
#include "cg1/twod.h"

// FUNCTION: 0x0004e3b0
// extent=ECX, scale=EDX, origin=ESI, ctx=EDI, `this` on the stack (ret 4). Declared (origin, extent, scale, ctx):
// the caller 0x4EDC0 sets them up scale, extent, origin (R9 right to left).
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
    draw = HudDrawPopupBar;
}

// The bitmap font as this TU sees it (the full CFont/CFontGlyph are in render/eatrax.h, which clashes with the
// placeholder CFont of hud/hudwidget.h).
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

// TU-local constant (the .CRT$XCU initialiser 0x2655C0 copies 0.6f from .rdata).
static float kPop_5ac = 0.6f;

// FUNCTION: 0x0004e960 (NONMATCHING semantics and frame style reproduced (ebp frame, memory round-trips of the CVec2 temporaries) but the pointer homes differ: the game keeps induction pointers for c[-1],c[0..3] and uv[-1..3] (c[4]/uv[4] via c[0]/uv[0]+0x20), ours keeps ~12 and a 0x94 frame vs 0x68; the game compares n unsigned (ja); tried: texSize local, unsigned n, += vs a=b+a stores, off declared late; esc224: game scale/offset=EAX/ECX, ours ECX/EDX under every declaration order (register params last, swapped: 435-439), so EAX is taken by the body, not the declaration; esc444: `size` computed BEFORE bottom/slant gives the game's convention (scale=EAX, offset=ECX; convverdict SAME, 441 vs 439: a param read early is registerised, spr read first took EAX); the driver's register text/spr were not the cause (stack buffer + global spr: identical). Writing c[1]/uv[1]/c[4]/uv[4] component-wise gives the game's 0x68 frame and drops the c[4]/uv[4] IVs (276 insns vs 279) but flips offset back to EDX (467-473); c[4]/uv[4] alone 453)
int LayoutSlantedText(const CVec2 *scale, const CVec2 *offset, const UTF16 *text, const CHudSprite *spr)
{
    CVec2 off = *offset;
    const SPopFont *font = (const SPopFont *)g_hudFont;
    const SPopGlyph *g = font->Find(*text);
    CVec2 size = *scale * font->texSize * 25.0f;
    float bottom = spr->size.y + spr->pos.y;
    float slant = scale->x * kPop_5ac * 0.6f;
    CVec2 *c = g_2dCorners;
    CVec2 *uv = g_2dUVs;
    int n = 0;
    for (;;) {
        if (g->uv.x >= 0.0f) {
            if (n > 0x1f7)
                return n;
            c[3] = g->offset * size + off;
            uv[3] = g->uv;
            c[2] = c[3] + g->uvSize * size;
            uv[2] = uv[3] + g->uvSize;
            c[1] = CVec2(c[3].x, c[2].y);
            uv[1] = CVec2(uv[3].x, uv[2].y);
            c[4] = CVec2(c[2].x, c[3].y);
            uv[4] = CVec2(uv[2].x, uv[3].y);
            c[1].x = (bottom - c[1].y) * slant + c[1].x;
            c[2].x = (bottom - c[2].y) * slant + c[2].x;
            c[0] = c[1];
            c[3].x = (bottom - c[3].y) * slant + c[3].x;
            c[4].x = (bottom - c[4].y) * slant + c[4].x;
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
        off.x = g->advance * size.x + off.x;
        g = font->Find(*text);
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
    // Both widths are the full 640-unit screen (the game's xmm4 = this TU's H5 copy at 0x54F5C0, 640 after the
    // .CRT$XCU initialisers). The draft had kH4_Epsilon (0.001): the reason line was laid out 0.001 units wide,
    // so nothing showed under CRASHED! (mvploop76 r7 vs o4: sprite size.x 0.001 vs 640).
    CVec2 panelSize(kScreenWidth, 32.0f);
    CVec2 panelPivot(0.0f, 0.0f);
    CVec2 panelAnchor(0.0f, kLetterboxBottom - 32.0f);
    ((CFeSpriteSetup *)m_spriteB)->SetupPanel(&panelAnchor, &panelPivot, &panelSize);
    m_bar = m_spriteA;
    CVec2 scale(0.0f, 0.5f);
    CVec2 extent(kScreenWidth, 25.0f);
    CVec2 origin(0.0f, kLetterboxBottom - 16.0f);
    m_bar->SetPopupBar(&origin, &extent, &scale, *(void **)((char *)m_progress + 0x278));
    return true;
}

// FUNCTION: 0x0004ed40
void FormatScoreLine(int index, UTF16 *buf, int size, const CScoreMessage *msg)
{
    CONV_STACK(size);
    if (index)
        buf = WStrCpy(buf, (const UTF16 *)L"+ ");
    GetScoreMessageText(msg, buf);
    const UTF16 *s = (const UTF16 *)L" ";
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

// FUNCTION: 0x0004eee0
void CB3HUDCrashCombo::Update(float dt)
{
    if (*(char *)(*(char **)((char *)m_progress + 0xC8) + 0x18FA)) {
        CPopupBarCtx *c = (CPopupBarCtx *)&m_bar->u;
        if (c->last != *(int *)(c->owner + 0x100)) {
            c->timer = 0.6f;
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

// FUNCTION: 0x0004ef50 (NONMATCHING only the XMM allocation: the original keeps t in XMM2 and the shared zero in XMM1 with the constants loaded k5b4-32, t*0, k58c; mine swaps t/zero (XMM1/XMM2) and loads in another order; tried: local rest/slide, u copy (t then XMM2 but the branch layout changes), temp CVec2, mul order, p.y first, literal-first compares (30), named zero local (26); esc154: a `CVec2 base(0, bottom - 32)` local declared after the fadeIn flip gives the game's order (base.y sub first, then t*0, then height*t): 26 -> 16, left: t/zero/base in XMM1/XMM3/XMM2 vs the game's XMM2/XMM1/XMM3 (pure regalloc; base declared at the top or before the flip 31-35, x as base.x*t, a dir vector, ctor form all 16); best score 16)
// Slides the bar sprite in from below and fades the root sprite's alpha.
void CB3HUDCrashCombo::UpdateTransition(float t, bool fadeIn, int state, int prevState)
{
    if ((t == 1.0f && !fadeIn) || (t == 0.0f && fadeIn))
        SetVisible(fadeIn);
    if (fadeIn)
        t = 1.0f - t;
    CVec2 base(0.0f, kLetterboxBottom - 32.0f);
    CVec2 p;
    p.x = t * 0.0f;
    p.y = kLetterboxHeight * t + base.y;
    m_spriteB->pos = p;
    CVec4 colour;
    colour.x = 1.0f;
    colour.y = 1.0f;
    colour.z = 1.0f;
    colour.w = 1.0f - t;
    m_root->colour = colour;
}

// ---- Round 70: the pop-up bar's draw (the "Into The Wall + ..." reason line of the CRASHED! screen). ----
#include "fx/fxtypes.h"
float MeasureFontAdvance(const CFont *font, const unsigned short *text);   // 0x001C0FE0 (font=EDI, text=EDX)
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *corners, int count,
                const CVec2 *uvs);   // 0x001C7710 (the game's order, esc99/esc100)
// .data 0x3FCD30 is 0 in the image; its .CRT$XCU initialiser sets 0.0015625 (1/640; xcu_snapshot.bin).
static const float kPopScaleX = 0.0015625f;     // 0x003FCD30
static const float kPopScaleY = 0.04f;          // 0x003FCD34

// esc44 wrapper (esc72): HudDrawPopupBar realigns; its direct call into FormatScoreLine -> WStrFormat took EBX
// (WStrFormat's arg4) away in the whole program.
static __forceinline void FormatScoreLineW(int index, UTF16 *buf, int size, const CScoreMessage *msg)
{
    FormatScoreLine(index, buf, size, msg);
}

// FUNCTION: 0x0004e450 HudDrawPopupBar (NONMATCHING not tuned: draft from the disassembly, harness-visible (p555); cdecl draw callback)
// Draws the score lines of the pop-up's message ring (CFxSlot ctx->owner, NextEntry 0x17AE50 from the slot's
// newest entry) right to left from the sprite's right edge: each "[+ ]<msg> " (FormatScoreLine) is laid out
// slanted (LayoutSlantedText), drawn four times as a black outline offset by +-(1.2 sx, 1.2 sy) and once in
// the colour (white over the bar colour, faded in by the timer). The timer (ctx +0) first scales the newest line
// in from 1.5x about its centre (t <= 0.5 s), then slides it in from the right (0.5..0.6 s).
void HudDrawPopupBar(CHudSprite *spr, void *ctxp)
{
    CPopupBarCtx *ctx = (CPopupBarCtx *)ctxp;
    float sw = spr->size.x * kPopScaleX;
    float sh = spr->size.y * kPopScaleY;
    float grow = 1.0f;
    float slide = 1.0f;
    if (ctx->timer > 0.0f) {
        static float s_half = 0.5f;     // 0x00754BF8 (guard bit 0x754BFC)
        if (ctx->timer > s_half) {
            float t = (ctx->timer - s_half) * 10.0f;
            t = t > 0.0f ? t : 0.0f;
            t = t < 1.0f ? t : 1.0f;
            slide = 1.0f - t;
            grow = 0.0f;
        } else {
            float t = ctx->timer * 1.9999999f;
            t = t > 0.0f ? t : 0.0f;
            t = t < 1.0f ? t : 1.0f;
            grow = (1.0f - t) * (1.0f - t);
        }
    }
    CVec2 at;
    at.x = spr->size.x + spr->pos.x;
    at.y = spr->pos.y;
    float lead = sw * 46.0f;
    CVec4 col;
    col.x = ((g_hudManager.white.x - g_hudManager.barColour.x) * grow + g_hudManager.barColour.x) * spr->colour.x;
    col.y = ((g_hudManager.white.y - g_hudManager.barColour.y) * grow + g_hudManager.barColour.y) * spr->colour.y;
    col.z = ((g_hudManager.white.z - g_hudManager.barColour.z) * grow + g_hudManager.barColour.z) * spr->colour.z;
    col.w = ((g_hudManager.white.w - g_hudManager.barColour.w) * grow + g_hudManager.barColour.w) * spr->colour.w;
    CVec4 shadow;
    shadow.x = 0.0f;
    shadow.y = 0.0f;
    shadow.z = 0.0f;
    shadow.w = spr->colour.w;
    CVec2 zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    float qx = sw * 1.2f;
    float qy = sh * 1.2f;
    CVec2 offs[4];
    offs[0].x = qx;  offs[0].y = qy;
    offs[1].x = -qx; offs[1].y = -qy;
    offs[2].x = qx;  offs[2].y = -qy;
    offs[3].x = -qx; offs[3].y = qy;
    Set2DTexture(*(C2DTexture **)((char *)g_hudFont + 4));
    CFxSlot *owner = (CFxSlot *)ctx->owner;
    void *msg;
    if (((char *)owner)[0x11B]) {
        msg = 0;
    } else {
        owner->m_22c = (short)((owner->m_108 + 15) % 16);
        owner->m_22e = true;
        msg = owner->NextEntry();
    }
    int idx = owner->m_100 - 1;
    UTF16 buf[0x40];
    CVec2 scale;
    scale.x = sw;
    scale.y = sh;
    while (msg) {
        FormatScoreLineW(idx, buf, 0x40, (const CScoreMessage *)msg);
        float w = MeasureFontAdvance(g_hudFont, (const unsigned short *)buf);
        at.x -= w * sw * 25.0f * slide + lead;
        slide = 1.0f;
        lead = 0.0f;
        int n = LayoutSlantedText(&scale, &at, buf, spr);
        if (n > 0) {
            if (1.0f > grow) {
                float f = grow * -0.5f + 1.5f;
                float cx = (g_2dCorners[n - 1].x + g_2dCorners[0].x) * 0.5f * (1.0f - f);
                float cy = (spr->size.y * 0.5f + spr->pos.y) * (1.0f - f);
                for (int i = 0; i < n; i++) {
                    g_2dCorners[i].x = g_2dCorners[i].x * f + cx;
                    g_2dCorners[i].y = g_2dCorners[i].y * f + cy;
                }
                grow = 1.0f;
            }
            for (int k = 0; k < 4; k++)
                Draw2DTexturedStrip(&shadow, &offs[k], g_2dCorners, n, g_2dUVs);
            Draw2DTexturedStrip(&col, &zero, g_2dCorners, n, g_2dUVs);
        }
        if (0.0f > at.x)
            return;
        idx--;
        col.x = g_hudManager.white.x * spr->colour.x;
        col.y = g_hudManager.white.y * spr->colour.y;
        col.z = g_hudManager.white.z * spr->colour.z;
        col.w = g_hudManager.white.w * spr->colour.w;
        msg = owner->NextEntry();
    }
}
