// Stand-ins for src/frontend/widgets/C_vt_003AB570.cpp's Func_D6320 (own file: hud/hudwidget.h's
// CFont clashes with render/eatrax.h that widget_standins.h pulls in).
#include "frontend/feicons.h"
#include "hud/hudwidget.h"
#include "common/conv.h"

static void (*volatile g_d63Clob)();
static volatile int g_d63Sink;
static volatile float g_d63SinkF;
float g_fe_571538 = 100.0f, g_fe_571518 = 200.0f, g_fe_5714dc = 300.0f, g_fe_5714b4 = 400.0f;
float g_fe_5714a0 = 10.0f, g_fe_5714c0 = 20.0f;
CFont *g_font;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5714b4, g_fe_571538, g_fe_5714dc, g_fe_5714c0, g_fe_5714a0, g_fe_571518
void *volatile g_d63Esc[] = { &g_font };

// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d,
                               float maxWidth)
{
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_d63Sink = *(int *)font;
    g_d63Sink += (int)text;
    g_d63Clob();
    g_d63SinkF = *(float *)font;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_d63Sink; i++)
        g_d63Clob();
}

void *volatile g_d63EscTex = &g_feTexDict.m_textureId;
static C2DTexture *volatile g_d63Icon;
// 0xF91D0 GetFeIcon: id=EAX, kind=ECX; a leaf.
C2DTexture *GetFeIcon(int id, int kind)
{
    g_d63Sink = id + kind;
    return g_d63Icon;
}
// 0xF9240 CFeSpriteDef::SetupIcon: id=EAX, kind=ECX, size=ESI, pivot=EDI; this, anchor, colour and
// flag on the stack (ret 0x10).
void CFeSpriteDef::SetupIcon(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int id,
                             int kind, const CVec4 *colour, bool flag)
{
    CONV_STACK(anchor);
    CONV_STACK(colour);
    CONV_STACK(flag);
    CONV_STACK_THIS();
    g_d63Sink = id + kind;
    g_d63Clob();
    g_d63SinkF = pivot->x + size->x;
    this->pos = *anchor;
    this->colour = *colour;
    this->m_31 = flag;
    g_d63SinkF += pivot->y + size->y;
}
