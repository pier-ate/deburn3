// In-game HUD widget of vtable 0x3AB32C (provisional; config/tu_split.csv tu 92, 0x4E3B0-0x4F020).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/hud3ab32cwidget.h"
#include "score/scoremessage.h"
#include "core/conv.h"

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
