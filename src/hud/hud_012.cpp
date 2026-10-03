// HUD TU 106 (config/tu_split.csv, 0x57040-0x58AD0). Only small pieces are decompiled so far.
#include <stdio.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "cg1/wstring.h"
#include "score/scoremessage.h"
#include "hud/barwidget.h"
#include "core/conv.h"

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

// FUNCTION: 0x00058380 ?Update@CBarWidget@@UAEXM@Z (NONMATCHING: the game builds an ebp frame with `and esp,-8` (an alignment mode inherited from its callees) and pushes edi then esi; ours has no frame; tried aligned CVec2/CVec4 locals in the 0x57040 and 0x585B0 stand-ins and in the driver entry)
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
