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
// esc522: the real body (MATCH in src/game/game_010.cpp, copied verbatim with its view struct; esc510).
// The old sink stand-in took text in EDX (conv DIFF); esc363's text=ECX sink variant was neutral.
struct CPromptTextView
{
    struct CFont  *font;                // +0x00
    const wchar_t *text;                // +0x04
    float          scale;               // +0x08
    float          m_0c;                // +0x0C
    unsigned char  m_10;                // +0x10
    char           type;                // +0x11
    unsigned char  m_12;                // +0x12
    unsigned char  m_13;                // +0x13
    float          tableValue;          // +0x14
};
struct CUiFadeEntry { float a, b; };
float g_hudPromptTable[8];
CUiFadeEntry g_uiFadeTable[8];
void *volatile g_d63EscPrompt[] = { g_hudPromptTable, g_uiFadeTable };
// 0x5DFD0 MeasurePromptText (scale=EAX, view on the stack): a large body that calls out.
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view)
{
    CONV_STACK(view);
    g_d63SinkF = scale->x;
    g_d63Sink = (int)view->text;
    g_d63Clob();
    return g_d63Sink;
}
void PromptDrawA(CHudSprite *spr, void *ctx) { g_d63Sink = (int)spr + (int)ctx; g_d63Clob(); }
void PromptDrawB(CHudSprite *spr, void *ctx) { g_d63Sink = (int)spr - (int)ctx; g_d63Clob(); }
void StrikeSpriteDraw(CHudSprite *spr, void *ctx) { g_d63Sink = (int)spr ^ (int)ctx; g_d63Clob(); }
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d,
                               float maxWidth)
{
    CONV_STACK(c);                      // the game keeps it on the stack (byte store first)
    CPromptTextView *view = (CPromptTextView *)((char *)this + 0x20);
    view->font = font;
    view->text = text;
    view->scale = 1.0f;
    view->m_0c = 0.0f;
    view->m_10 = (unsigned char)a;
    view->type = (char)c;
    view->m_12 = 0;
    view->m_13 = (unsigned char)d;
    view->tableValue = g_hudPromptTable[b];
    CVec2 size;
    CVec2 unit(1.0f, 1.0f);
    int n = MeasurePromptText(&unit, view);
    float f;
    if (n > 0) {
        f = g_uiFadeTable[n].a - (0.5f - g_uiFadeTable[n].b) * 0.4f;
        if (f <= 0.0f)
            f = 1.0f;
    } else
        f = 1.0f;
    size.x = f * height;
    size.y = height;
    if (maxWidth < size.x) {
        float ratio = maxWidth / size.x;
        view->tableValue *= ratio;
        f = ratio * f;
        size.x = maxWidth;
    }
    view->scale = 1.0f / f;
    HudDrawFn fn;
    switch (c) {
    case 0:
    case 1: fn = PromptDrawA; break;
    case 2: fn = PromptDrawB; break;
    case 3: fn = StrikeSpriteDraw; break;
    }
    CVec2 offset = *pivot * size;
    this->pos = *pos - offset;
    this->size = size;
    this->colour = *colour;
    draw = fn;
}

void *volatile g_d63EscTex = &g_feTexDict.m_textureId;
static C2DTexture *volatile g_d63Icon;
// 0xF91D0 GetFeIcon: id=EAX, kind=ECX; a leaf. esc522: the real body (MATCH in
// src/frontend/render/render_007.cpp); the symmetric `id + kind` sink let LTCG swap the two registers.
C2DTexture *g_feIconTextures[200];
int g_feIconRemap[64];
C2DTexture *GetFeIcon(int id, int kind)
{
    if (id == -1)
        return g_feIconTextures[FEICON_MISSING];
    int index;
    switch (kind) {
    case 0: index = id + 0x15; break;
    case 1: index = id + 0x25; break;
    case 2: index = g_feIconRemap[id]; break;
    case 3: index = id + 0x20; break;
    }
    return g_feIconTextures[index];
}
void DrawFeIconSprite(CFeSpriteDef *spr, void *ctx) { g_d63Sink = (int)spr + (int)ctx; g_d63Clob(); }
// 0xF9240 CFeSpriteDef::SetupIcon: id=EAX, kind=ECX, size=ESI, pivot=EDI; this, anchor, colour and
// flag on the stack (ret 0x10).
void CFeSpriteDef::SetupIcon(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int id,
                             int kind, const CVec4 *colour, bool flag)
{
    // esc363: the real body (src/frontend/render/render_007.cpp; the call is the GetFeIcon leaf above, so
    // size/pivot stay in ESI/EDI unsaved as in the game). The opaque g_d63Clob() form put size on the stack.
    this->kind = (unsigned char)kind;
    this->id = (unsigned char)id;
    mode = kind == 1 ? 0xF : 0;
    m_28 = (int)GetFeIcon(id, kind);
    m_31 = flag;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    this->colour = *colour;
    draw = DrawFeIconSprite;
    invSize = CVec2(1.0f, 1.0f) / this->size;
}
