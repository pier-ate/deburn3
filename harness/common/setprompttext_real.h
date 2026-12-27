// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24) for a driver: the body of
// src/hud/stylisedtext2d.cpp with its two callees (MeasurePromptText, the draw callbacks) and its tables opaque.
// m1l: a sink with CONV_STACK on pos / pivot makes the callers' vector locals escape (h3s), and a body without an
// 8-aligned local whose address goes to a call changes the callers' argument scheduling: CB3OnlineCrashResultsPage::Refresh
// 0x97520 scored 9 with the sink, 30 with this body without `unit`, 0 as it stands. Include from one harness file per TU.
#ifndef HARNESS_SETPROMPTTEXT_REAL_H
#define HARNESS_SETPROMPTTEXT_REAL_H
#include "hud/hudwidget.h"
#include "common/conv.h"

struct SPromptTextFields
{
    CFont *font;
    const wchar_t *text;
    float scale, m_0c;
    unsigned char m_10;
    char type;
    unsigned char m_12, m_13;
    float tableValue;
};
float g_sptTable[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
static int (*volatile g_sptMeasure)(const CVec2 *unit, SPromptTextFields *view);
static volatile int g_sptSink;

void CHudSprite::SetPromptText(CFont *font, const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, int a, int b, int c, float height, const wchar_t *text, int d, float maxWidth)
{
    CONV_STACK(c);
    SPromptTextFields *view = (SPromptTextFields *)((char *)this + 0x20);
    view->font = font;
    view->text = text;
    view->scale = 1.0f;
    view->m_0c = 0.0f;
    view->m_10 = (unsigned char)a;
    view->type = (char)c;
    view->m_12 = 0;
    view->m_13 = (unsigned char)d;
    view->tableValue = g_sptTable[b];
    CVec2 size;
    CVec2 unit(1.0f, 1.0f);
    int n = g_sptMeasure(&unit, view);
    float f = 1.0f;
    if (n > 0)
        f = g_sptTable[n];
    size.x = f * height;
    size.y = height;
    if (maxWidth < size.x) {
        float ratio = maxWidth / size.x;
        view->tableValue *= ratio;
        f = ratio * f;
        size.x = maxWidth;
    }
    view->scale = 1.0f / f;
    CVec2 offset = *pivot * size;
    this->pos = *pos - offset;
    this->size = size;
    this->colour = *colour;
    g_sptSink = c;
}
#endif
