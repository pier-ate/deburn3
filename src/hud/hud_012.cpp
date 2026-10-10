// HUD TU 106 (config/tu_split.csv, 0x57040-0x58AD0). Only small pieces are decompiled so far.
#include <stdio.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "cg1/wstring.h"
#include "score/scoremessage.h"
#include "hud/barwidget.h"
#include "core/conv.h"
#include <float.h>

// The TU's own animation constants (the 31 TU-local .CRT$XCU initialisers 0x267660+, after the H1-H5 blocks), as
// non-const statics so the code loads them like the game. Names are the last digits of the .bss address 0x54fXXX.
static float kBar_bc4 = 21.0f;
static float kBar_c38 = kHudTop;
static float kBar_be4 = 0.3f;
static float kBar_bc0 = 0.07f;
static float kBar_bc8 = kBar_bc0 + 0.1f;
static float kBar_bf8 = kBar_bc8 + 0.2f;
static float kBar_bf0 = kBar_bf8 + 1.0f;
static float kBar_c3c = kBar_bf0 + 0.3f;
static float kBar_c24 = kBar_c3c + 0.1f;
static float kBar_bd4 = kBar_c24;
static float kBar_c10 = 0.2f;
static float kBar_c20 = kBar_c10 + 0.1f;
static float kBar_bd0 = kBar_c20 + 4.5f;
static float kBar_ba0 = kBar_bd0 + 0.2f;
static float kBar_bec = kBar_ba0;
static float kBar_c34 = kScreenWidth;
static float kBar_bd8 = kScreenWidth * 0.5f;
static float kBar_c50 = kBar_c34 - kBar_bd8;
static float kBar_bb0 = kBar_bd8 + 50.0f;
static float kBar_bcc = kBar_bd8;
static float kBar_c28 = kBar_bb0 - kBar_bcc;
static float kBar_bbc = kBar_bb0;
static float kBar_c08 = 0.0f - kBar_bbc;
static float kBar_bf4 = 128.0f - (kBar_bc4 + 15.0f);
static float kBar_bdc = 94.0f - (kBar_bc4 + 15.0f);
static float kBar_c44 = kBar_bd4 + 2.0f;
static float kBar_c0c = 0.1f;
static float kBar_c30 = kBar_c44 + kBar_c0c;
static float kBar_c04 = kBar_c30 + 0.1f;
static float kBar_c14 = kBar_c04;
static float kBar_bb8 = kScreenRight - 30.0f;
static float kBar_c58 = 36.0f;

// A short string buffer: the inline text and an optional heap pointer that replaces it.
struct SShortText
{
    UTF16  text[30];
    UTF16 *heap;
};

// FUNCTION: 0x000589e0 ?FormatInt@@YAXPBHPAGPBG@Z
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    SShortText arg;
    char       num[32];
    arg.heap = 0;
    sprintf(num, "%d", *value);
    Utf8ToUnicode(num, arg.text, 30);
    WStrFormat(dst, fmt, arg.heap ? arg.heap : arg.text, 0, 0, 0);
}

// FUNCTION: 0x00058a40 ?FormatIntUnit@@YAXPBHPAGPBGPAPBG@Z
void FormatIntUnit(const int *value, UTF16 *dst, const UTF16 *fmt, const UTF16 **unit)
{
    SShortText t[2];                    // the number, then the unit
    char       num[32];
    t[0].heap = 0;
    sprintf(num, "%d", *value);
    Utf8ToUnicode(num, t[0].text, 30);
    t[1].text[0] = 0;
    t[1].heap = (UTF16 *)*unit;
    WStrFormat(dst, fmt, t[0].heap ? t[0].heap : t[0].text, t[1].heap ? t[1].heap : t[1].text, 0, 0);
}

// FUNCTION: 0x00058380 ?Update@CBarWidget@@UAEXM@Z (m31: harness MATCH now; old note: (formerly not matching: the game builds an ebp frame with `and esp,-8` (an alignment mode inherited from its callees) and pushes edi then esi; ours has no frame; tried aligned CVec2/CVec4 locals in the 0x57040 and 0x585B0 stand-ins and in the driver entry)
void CBarWidget::Update(float dt)
{
    StepBarWidget(this, dt);
    Refresh(dt);
}

// FUNCTION: 0x000584f0
void __fastcall SetBarSlot(int idx, int value, CBarWidget *w)
{
    CONV_STACK(w);
    if (w->m_on && w->m_slot[idx] != value) {
        if (w->m_pos < 0.0f)
            w->m_pos = kBar_c14;
        else if (w->m_pos < kBar_c0c) {
            float t = (kBar_c0c - w->m_pos) * 10.0f;
            w->m_pos = t * 0.1f + kBar_c30;
        } else if (w->m_pos < kBar_c30)
            w->m_pos = kBar_c30;
        w->m_slot[idx] = value;
        int total = 0;
        w->m_total = 0;
        for (int i = 0; i < 2; i++) {
            total += w->m_slot[i];
            w->m_total = total;
        }
    }
}

// FUNCTION: 0x000583b0
void PlaceBarGauge(CBarGauge *g, CBarWidget *w)
{
    float x;
    if (g->slide < kBar_c10) {
        float d = (kBar_c10 - g->slide) * 5.0f;
        x = d * kBar_c08 + kBar_bbc;
    } else if (g->slide < kBar_c20) {
        float d = (kBar_c20 - g->slide) * 10.0f;
        x = d * kBar_c28 + kBar_bcc;
    } else if (g->slide < kBar_bd0)
        x = kBar_bd8;
    else if (g->slide < kBar_ba0)
        x = (1.0f - (kBar_bec - g->slide) * 5.0f) * kBar_c50 + kBar_bd8;
    CVec2 pos;
    pos.x = x - kScreenWidth * 0.5f;
    pos.y = w->m_on ? 55.0f : 0.0f;
    g->sprite->pos = pos;
    CVec2 size;
    size.x = 1.0f;
    size.y = 1.0f;
    g->sprite->size = size;
}

// FUNCTION: 0x000585b0 ?Refresh@CBarWidget@@QAEXM@Z (NONMATCHING frame 0x2c and the bar's pivot/off/size slots now match the game (esc51: the bar is placed with the inline CHudSprite::Place, whose by-reference arguments keep their own slots; was 0x1c); left: m_total is loaded into EDX before the subtract, the Max/Min calls take different registers, and the bar's inverse-width maths is scheduled differently; tried: view per call vs hoisted, shared pivot/pos locals, total local)
void CBarWidget::Refresh(float dt)
{
    m_10c = *(int *)((char *)m_progress + 0x4C) - m_total;
    m_108 = m_108 + Max((m_10c - m_108) / 20, 1);
    m_108 = Min(m_108, m_10c);
    float p = m_pos - dt;
    m_pos = p;
    if (p < 0.0f) {
        if (m_20) {
            m_owner->players[m_player].view.FreeSprite(m_poolId + 1, (CHudSprite *)m_20);
            m_owner->players[m_player].view.FreeSprite(m_poolId + 1, (CHudSprite *)m_24);
            m_20 = 0;
            m_24 = 0;
            m_owner->players[m_player].view.FreeSprite(m_poolId + 1, (CHudSprite *)m_28);
            m_28 = 0;
        }
        return;
    }
    float a;
    if (kBar_c0c > p)
        a = 1.0f - (kBar_c0c - p) * 10.0f;
    else if (kBar_c30 > p)
        a = 1.0f;
    else
        a = (kBar_c04 - p) * 10.0f;
    if (!m_20) {
        CHudView *view = &m_owner->players[m_player].view;
        m_20 = (int)view->AllocSprite(m_poolId + 1, m_root);
        m_24 = (int)view->AllocSprite(m_poolId + 1, m_root);
        CVec2 pivot(1.0f, 0.5f);
        CVec2 pos(7.0f, kBar_c38 - 22.0f);
        ((CHudSprite *)m_20)->SetText(&pos, &g_hudWhite, &g_hudWhite, 27.0f, 1.0f, 9, FLT_MAX, &pivot,
                                      g_textBank->strings[0x7DB]);
        CHudSprite *bar = view->AllocSprite(m_poolId + 1, m_root);
        float inv = 1.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f);
        CVec2 size(190.0f, 27.0f);
        m_28 = (int)bar;
        bar->v = inv * 19.0f * 0.14210526f;
        bar->u = inv * 38.0f * 0.14210526f;
        bar->Place(CVec2(0.0f, kBar_c58 - 22.0f), CVec2(0.5f, 0.5f), size, g_hudBarColour, HudDrawBar);
    }
    CVec4 c = g_hudWhite;
    c.w = a;
    ((CHudSprite *)m_20)->colour = c;
    wchar_t *text = (wchar_t *)m_padE8;
    wchar_t *end = FormatInt(text, m_108);
    CVec2 pivot(0.0f, 0.5f);
    CVec2 pos(14.0f, kBar_c38 - 22.0f);
    ((CHudSprite *)m_24)->SetText(&pos, &g_hudBarColour, &g_hudColourLo, 30.0f, 1.0f, 0x41, FLT_MAX,
                                  &pivot, text);
    CVec4 c2;
    c2.x = 1.0f;
    c2.y = 1.0f;
    c2.z = 1.0f;
    c2.w = a;
    ((CHudSprite *)m_24)->colour = c2;
}
