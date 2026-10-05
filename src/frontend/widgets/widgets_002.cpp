// Front-end widgets, second group (config/tu_split.csv tu 283, 0xB5D80-0xB8850, .CRT$XCU segment
// 268: headers H1 H2 H3 H5 H4 H6). The tally widget C_vt_003AB488's helpers. (p13_fe)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include <float.h>
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"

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

// The heap's block release (0x1C68C0's body), written with the header step as `mem - 8`.
static __forceinline void FreeBlockAt(CFeHeapLayer *layers, void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)((char *)mem - 8);
    CFeBlockList *list = &layers[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

static __forceinline void FreeRowSprite(CFeSprite *&slot, int layer)
{
    FreeBlockAt(g_feHeapLayers, slot, layer);
    slot = 0;
}

// FUNCTION: 0x000b69e0
// Returns the two rows of five sprites to the heap.
void C_vt_003AB488::FreeRows()
{
    int layer = m_layer;
    for (int row = 0; row < 2; row++) {
        if (m_rows[row][0]) FreeRowSprite(m_rows[row][0], layer);
        if (m_rows[row][1]) FreeRowSprite(m_rows[row][1], layer);
        if (m_rows[row][2]) FreeRowSprite(m_rows[row][2], layer);
        if (m_rows[row][3]) FreeRowSprite(m_rows[row][3], layer);
        if (m_rows[row][4]) FreeRowSprite(m_rows[row][4], layer);
    }
}

// FUNCTION: 0x000b6bb0 (NONMATCHING only the two AddTallyRow call sites: the game passes first in AL and this in ECX, ours this=EAX/first=ECX because the NONMATCHING callee 0xB6D00 has that convention; everything else in the body equals the original; tried: 1 run)
// Adds a tally row for each non-zero mode (A to the first column, B to the second, both with the
// points step of mode A), plays the row cue and then the cue for each mode (4..7).
void FeTallyAwardRows(int modeA, int modeB, C_vt_003AB488 *w)
{
    if (modeA)
        w->AddTallyRow(true, w->GetCount(modeA), FeTallyPoints(modeA));
    if (modeB)
        w->AddTallyRow(false, w->GetCount(modeB), FeTallyPoints(modeA));
    g_sfx.Play(g_sfx.m_channelB, 0x59515E7D68200000ui64, 1.0f, 1.0f, false, 0.2f);
    switch (modeA) {
    case 4:
        g_sfx.Play(g_sfx.m_channelA, 0x5975A035F95C0000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 5:
    case 6:
        g_sfx.Play(g_sfx.m_channelA, 0x96695B9936200000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 7:
        g_sfx.PlayHBreak();
        break;
    }
    switch (modeB) {
    case 4:
        g_sfx.Play(g_sfx.m_channelA, 0x5975A035F95C0000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 5:
    case 6:
        g_sfx.Play(g_sfx.m_channelA, 0x96695B9936200000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 7:
        g_sfx.PlayHBreak();
        break;
    }
}

// FUNCTION: 0x000b6d00 (NONMATCHING the game has the bool in EAX and this in ECX; here this takes EAX and the bool ECX, the rest of the body follows that swap; tried: member, free __stdcall (w,first) and (first,w), unsigned char flag)
// Adds a row sprite to the first or second tally column (the column's counter steps up).
void C_vt_003AB488::AddTallyRow(bool first, int count, int points)
{
    C_vt_003AB488 *const self = this;
    int n, col, sign;
    if (first) {
        n = *(int *)((char *)self + 0xc4);
        sign = n;
        col = 0;
        *(int *)((char *)self + 0xc4) = n + 1;
    } else {
        n = *(int *)((char *)self + 0xc8);
        sign = -n;
        col = 1;
        *(int *)((char *)self + 0xc8) = n + 1;
    }
    int parent = *(int *)((char *)self + 0x74 + col * 4);
    CFeSprite **slot = &self->m_rows[0][n + col];
    CVec2 size(38.0f, 38.0f);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor((float)sign * 40.0f, 0.0f);
    CFeTexDict *dict = &g_feTexDict;
    CFeSpriteDef *spr = dict->Alloc(*(short *)((char *)self + 8), parent);
    *slot = (CFeSprite *)spr;
    ((CFeTallySprite *)spr)->Setup(&anchor, &pivot, &size, count, points);
    char *tail = (char *)*slot + 0x20;
    *(tail + 0xc) = 6;
    *(float *)(tail + 8) = 0.0f;
}

// FUNCTION: 0x000b6ed0 (NONMATCHING the game receives this in EAX (ret 8); here this arrives on the stack (ret 0xc) once the body lives in the same TU as its callers, although the same body as a driver stand-in got EAX; tried: draw/m_28 stores first or last, CONV_STACK on invX/invY on and off, named white vs c.x=c.y=.., static vs extern draw callback)
// A sprite record at anchor - pivot * size, white, with the caller's inverse size words.
void CFeTallySprite::Setup(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int invX,
                           int invY)
{
    CONV_STACK(invX);
    CONV_STACK(invY);
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = white;
    draw = DrawTallySprite;
    *(int *)&invSize.x = invX;
    *(int *)&invSize.y = invY;
    m_28 = 0;
    mode = 0;
    kind = 0;
}

// FUNCTION: 0x000b8410
// Returns the two extra sprites to the heap.
void CFeTallyObj::FreeAll()
{
    {
        {
            {
                {
                    long i = 0;
                    while (i < 2) {
                        if (m_extra[i]) {
                            CFeSpriteDef **tmp0 = m_extra;
                            m_dict->FreeInline(tmp0[i], m_layerB);
                            m_extra[i] = 0;
                        }
                        i++;
                    }
                }
            }
        }
    }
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

// FUNCTION: 0x000b8730 ?RebuildPair@CFeTallyObj@@QAEXHHH@Z (NONMATCHING only the call into 0xB6ED0: the game has this=EAX (the new sprite), ours (this-on-stack NONMATCHING Setup in this TU) pushes it; frame, constants, slots and Free/Alloc set-up otherwise agree; tried: size/pivot/anchor declaration order (size,pivot,anchor is right), volatile m_extra[0] check on the first half only)
// Rebuilds the two extra sprites (m_extra[0] left of centre, m_extra[1] right of it) of the
// tally when their inverse size word (`invLeft` / `invRight`) is non-zero.
void CFeTallyObj::RebuildPair(int invLeft, int parent, int invRight)
{
    if (invLeft) {
        if (*(CFeSpriteDef * volatile *)&m_extra[0]) {
            m_dict->Free(m_extra[0], m_layerB);
            m_extra[0] = 0;
        }
        CVec2 size(70.0f, 70.0f);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 anchor(-120.0f, 55.0f);
        m_extra[0] = m_dict->Alloc(m_layerB, parent);
        ((CFeTallySprite *)m_extra[0])->Setup(&anchor, &pivot, &size, invLeft, 0);
        char *tail = (char *)m_extra[0] + 0x20;
        *(tail + 0xc) = 2;
        *(float *)(tail + 8) = 0.0f;
    }
    if (invRight) {
        if (m_extra[1]) {
            m_dict->Free(m_extra[1], m_layerB);
            m_extra[1] = 0;
        }
        CVec2 size(70.0f, 70.0f);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 anchor(120.0f, 55.0f);
        m_extra[1] = m_dict->Alloc(m_layerB, parent);
        ((CFeTallySprite *)m_extra[1])->Setup(&anchor, &pivot, &size, invRight, 0);
        char *tail = (char *)m_extra[1] + 0x20;
        *(tail + 0xc) = 2;
        *(float *)(tail + 8) = 0.0f;
    }
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
extern float g_fe_56FD58;
float g_fe_56FD58;                                       // 0x0056fd58
// ==== end datadefs ====
