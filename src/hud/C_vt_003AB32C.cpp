// In-game HUD widget of vtable 0x3AB32C (provisional; config/tu_split.csv tu 92, 0x4E3B0-0x4F020).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/hud3ab32cwidget.h"
#include "score/scoremessage.h"
#include "core/conv.h"
#include "net/fesprites.h"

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
