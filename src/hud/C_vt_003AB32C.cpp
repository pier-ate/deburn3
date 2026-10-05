// In-game HUD widget of vtable 0x3AB32C (provisional; config/tu_split.csv tu 92, 0x4E3B0-0x4F020).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/hud3ab32cwidget.h"
#include "score/scoremessage.h"
#include "core/conv.h"
#include "net/fesprites.h"
#include "cg1/twod.h"

// FUNCTION: 0x0004e3b0 (NONMATCHING the original takes extent=ECX, scale=EDX, origin=ESI, ctx=EDI with no push/pop (only `this` on the stack, ret 4); mine keeps scale on the stack (ret 8) and copies through ESI; tried: temporaries vs locals, offset first, CVec2 operators inline, parameter order)
void CHudSprite::SetPopupBar(const CVec2 *extent, const CVec2 *scale, const CVec2 *origin, void *ctx)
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
    colour = g_hudBarColour;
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

// FUNCTION: 0x0004e960 (NONMATCHING semantics and frame style reproduced (ebp frame, memory round-trips of the CVec2 temporaries) but the pointer homes differ: the game keeps induction pointers for c[-1],c[0..3] and uv[-1..3] (c[4]/uv[4] via c[0]/uv[0]+0x20), ours keeps ~12 and a 0x94 frame vs 0x68; the game compares n unsigned (ja); tried: texSize local, unsigned n, += vs a=b+a stores, off declared late)
int LayoutSlantedText(const CVec2 *scale, const CVec2 *offset, const UTF16 *text, const CHudSprite *spr)
{
    CVec2 off = *offset;
    const SPopFont *font = (const SPopFont *)g_hudFont;
    const SPopGlyph *g = font->Find(*text);
    float bottom = spr->size.y + spr->pos.y;
    float slant = scale->x * kPop_5ac * 0.6f;
    CVec2 size = *scale * font->texSize * 25.0f;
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

// FUNCTION: 0x0004edc0 ?Init@CHudWidget3AB32C@@QAE_NHHH@Z (NONMATCHING everything up to the SetupPanel call matches; the last call differs only because the real SetPopupBar (0x4E3B0, itself NONMATCHING) takes scale on the stack where the game passes ECX/EDX/ESI/EDI, so the arg set-up and temp slots shift; tried: stand-in callees for Alloc/Init/SetupPanel, local declaration orders, temporaries)
bool CHudWidget3AB32C::Init(int player, int anchor, int flags)
{
    CONV_STACK_THIS();
    CHudWidget::Init(1, player, 2, 0, anchor, flags);
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    m_progress = (CRaceProgress *)&g_raceState.racerPool[player].progress;
    m_spriteA = view->AllocSprite(pool, m_root);
    m_spriteB = view->AllocSprite(pool, m_root);
    CVec2 panelSize(kH4_Epsilon, 32.0f);
    CVec2 panelPivot(0.0f, 0.0f);
    CVec2 panelAnchor(0.0f, kLetterboxBottom - 32.0f);
    ((CFeSpriteSetup *)m_spriteB)->SetupPanel(&panelAnchor, &panelPivot, &panelSize);
    m_bar = m_spriteA;
    CVec2 scale(0.0f, 0.5f);
    CVec2 extent(kH4_Epsilon, 25.0f);
    CVec2 origin(0.0f, kLetterboxBottom - 16.0f);
    m_bar->SetPopupBar(&extent, &scale, &origin, *(void **)((char *)m_progress + 0x278));
    return true;
}

// FUNCTION: 0x0004ed40 (NONMATCHING convention matches; the two string copy loops differ: the original walks one induction variable with src-dst kept in ECX (`mov dx,[ecx+eax+2]`), mine keeps two pointers; tried: pointer pair, index, do-while post-increment, explicit pointer difference)
void FormatScoreLine(int index, UTF16 *buf, int size, const CScoreMessage *msg)
{
    CONV_STACK(size);
    if (index) {
        const UTF16 *s = (const UTF16 *)L"+ ";
        *buf = *s;
        while (*s) {
            s++;
            buf++;
            *buf = *s;
        }
    }
    GetScoreMessageText(msg, buf);
    UTF16 *p = buf;
    while (*p)
        p++;
    const UTF16 *s = (const UTF16 *)L" ";
    *p = *s;
    while (*s) {
        s++;
        p++;
        *p = *s;
    }
}

// FUNCTION: 0x0004eee0
void CHudWidget3AB32C::Update(float dt)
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

// FUNCTION: 0x0004ef50 (NONMATCHING only the XMM allocation: the original keeps t in XMM2 and the shared zero in XMM1 with the constants loaded k5b4-32, t*0, k58c; mine swaps t/zero (XMM1/XMM2) and loads in another order; tried: local rest/slide, u copy (t then XMM2 but the branch layout changes), temp CVec2, mul order, p.y first)
// Slides the bar sprite in from below and fades the root sprite's alpha.
void CHudWidget3AB32C::SetFade(float t, bool fadeIn, int state, int prevState)
{
    if ((t == 1.0f && !fadeIn) || (t == 0.0f && fadeIn))
        SetVisible(fadeIn);
    if (fadeIn)
        t = 1.0f - t;
    CVec2 p(t * 0.0f, kLetterboxHeight * t + (kLetterboxBottom - 32.0f));
    m_spriteB->pos = p;
    CVec4 colour;
    colour.x = 1.0f;
    colour.y = 1.0f;
    colour.z = 1.0f;
    colour.w = 1.0f - t;
    m_root->colour = colour;
}
