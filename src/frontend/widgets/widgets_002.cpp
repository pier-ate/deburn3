// Front-end widgets, second group (config/tu_split.csv tu 283, 0xB5D80-0xB8850, .CRT$XCU segment
// 268: headers H1 H2 H3 H5 H4 H6). The tally widget C_vt_003AB488's helpers. (p13_fe)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include <float.h>
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "core/conv.h"

// FUNCTION: 0x000b69a0
// Frees the tally's sprites and zeroes the clock.
void C_vt_003AB488::ResetTally()
{
    *(float *)&m_a4[0xd4 - 0xa4] = 0.0f;
    CFeTallyObj *t = (CFeTallyObj *)&m_tally;
    if (t->m_0c) {
        t->m_dict->Free(t->m_0c, t->m_layerA);
        t->m_0c = 0;
    }
    t->FreeSprites();
    t->FreeAll();
}

// FUNCTION: 0x000b6dc0
// The count kept for a game mode (1-7).
int C_vt_003AB488::GetCount(int mode)
{
    int *counts = (int *)((char *)this + 0xa4);
    switch (mode) {
    case 1: return counts[0];
    case 2: return counts[1];
    case 3: return counts[2];
    case 4: return counts[3];
    case 5: return counts[4];
    case 6: return counts[5];
    case 7: return counts[6];
    default: return 0;
    }
}

// FUNCTION: 0x000b6e20
// The points step for a game mode.
int FeTallyPoints(int mode)
{
    switch (mode) {
    case 1:
    case 4:
        return 5000;
    case 2:
        return 10000;
    case 3:
        return 20000;
    case 5:
        return 2;
    case 6:
        return 4;
    case 7:
        return -1;
    default:
        return 0;
    }
}

// FUNCTION: 0x000b6e70
// Adds the mode's points to a slot's running score and returns it.
int C_vt_003AB488::AddPoints(int idx, int mode)
{
    int *score = (int *)((char *)this + 0xcc) + idx;
    switch (mode) {
    case 2:
        *score += 10000;
        return *score;
    case 3:
        *score += 20000;
        return *score;
    case 1:
    case 4:
        *score += 5000;
        break;
    }
    return *score;
}

// FUNCTION: 0x000b79a0 (NONMATCHING the game's Init has an `and esp,-8` frame with no local: esc5 (R7b) its only caller 0xB5770 realigns for itself and gives it no aligned entry; the harness reproduces the frame with an address-taken caller (no aligned helpers) plus field-wise zero stores and a deleted CVec2 (score 16), but then m_layerA/m_layerB are stored after the float zeroes; tried: named CVec2 local (spills, sub esp,0xc), field-wise copies from a named local, dead CVec2 local, aligned caller helpers in the driver (one and two))
void CFeTallyObj::Init(CFeTexDict *dict, int layerA, int layerB)
{
    m_0c = 0;
    for (int i = 0; i < 2; i++) {
        m_sprite[i] = 0;
        m_extra[i] = 0;
        m_b50[i] = 0;
        m_b52[i] = 0;
        m_b54[i] = 0;
    }
    m_dict = dict;
    m_layerA = layerA;
    m_layerB = layerB;
    m_v[0][0] = CVec2(0.0f, 0.0f);
    m_v[1][0] = CVec2(0.0f, 0.0f);
    m_v[0][1] = CVec2(0.0f, 0.0f);
    m_v[1][1] = CVec2(0.0f, 0.0f);
    m_4c = -1.0f;
    m_b56 = 0;
    m_b57 = 0;
    m_b58 = 0;
}

// FUNCTION: 0x000b8360
// Returns the two row sprites to the heap.
void CFeTallyObj::FreeSprites()
{
    for (int i = 0; i < 2; i++) {
        if (m_sprite[i]) {
            m_dict->FreeInline(m_sprite[i], m_layerA);
            m_sprite[i] = 0;
        }
    }
}

// FUNCTION: 0x000b84c0
void CFeTallyObj::ShowCentre(int parent, bool second, const wchar_t *text)
{
    int style = (second != 0) + 1;
    if (!m_sprite[0])
        m_sprite[0] = m_dict->Alloc(m_layerA, parent);
    CVec2 pivot(0.5f, 0.0f);
    CVec2 pos(0.0f, 55.0f);
    ((CHudSprite *)m_sprite[0])->SetPromptText(g_font, text, &pos, &pivot, &g_feColourOne, style, 1, 0,
                                               42.0f, 0, FLT_MAX);
}

// FUNCTION: 0x000b8550
void CFeTallyObj::ShowLeft(int parent, bool second, const wchar_t *text)
{
    CONV_STACK(text);
    if (text) {
        int style = (second != 0) + 1;
        if (!m_sprite[0])
            m_sprite[0] = m_dict->Alloc(m_layerA, parent);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 pos(-120.0f, 55.0f);
        ((CHudSprite *)m_sprite[0])->SetPromptText(g_font, text, &pos, &pivot, &g_feColourOne, style, 1,
                                                   0, 42.0f, 0, FLT_MAX);
    }
}

// FUNCTION: 0x000b85f0
void CFeTallyObj::ShowRight(int parent, bool second, const wchar_t *text)
{
    CONV_STACK(text);
    if (text) {
        int style = (second != 0) + 1;
        if (!m_sprite[1])
            m_sprite[1] = m_dict->Alloc(m_layerA, parent);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 pos(120.0f, 55.0f);
        ((CHudSprite *)m_sprite[1])->SetPromptText(g_font, text, &pos, &pivot, &g_feColourOne, style, 1,
                                                   0, 42.0f, 0, FLT_MAX);
    }
}

// FUNCTION: 0x000b8690 (NONMATCHING only the stand-in's convention for 0xB6ED0 differs (this arrives on the stack in the stand-in, EAX in the original) so the call set-up and constant order differ; the Free and local layout now agree; tried: size/pivot/anchor declaration orders, a CVec2[3] block, free function vs member stand-in, this-first stand-in bodies)
void CFeTallyObj::Rebuild(int parent, int inv)
{
    if (*(CFeSpriteDef * volatile *)&m_extra[0]) {
        m_dict->Free(m_extra[0], m_layerB);
        m_extra[0] = 0;
    }
    CVec2 anchor(0.0f, 55.0f);
    CVec2 pivot(0.5f, 0.0f);
    CVec2 size(70.0f, 70.0f);
    m_extra[0] = m_dict->Alloc(m_layerB, parent);
    ((CFeTallySprite *)m_extra[0])->Setup(&anchor, &pivot, &size, inv, 0);
    char *tail = (char *)m_extra[0] + 0x20;
    *(tail + 0xc) = 2;
    *(float *)(tail + 8) = 0.0f;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
extern float g_fe_56FD58;
float g_fe_56FD58;                                       // 0x0056fd58
// ==== end datadefs ====
