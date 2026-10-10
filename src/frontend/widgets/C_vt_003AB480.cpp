// Front-end widget C_vt_003AB480 (config/tu_split.csv tu 296, .CRT$XCU segment 281: headers H1
// H2 H3 H5 H4 H6). Split correction: the TU starts at 0xC4620 (Init, which the split puts at the
// end of C_vt_003AB4B0.cpp). Not decompiled yet: 0xC4690, 0xC4AC0, 0xC5670 (Release), 0xC5A20,
// 0xC5AC0.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB480.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"         // g_feScreenPhase
#include <stdio.h>
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "hud/timerwidget.h"            // FormatTitleText
#include "cg1/fenode.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"                // Draw2DImage
#include "frontend/C_vt_003AB5D8.h"       // g_feIconUVs, g_feArrowTexture
#include "hud/hudwidget.h"                // CHudSprite::SetPromptText, g_hudGridRight/Left
#include "core/textbank.h"
#include "frontend/online/screens_C_vt_003ABF34.h"      // g_feColourSelected

extern unsigned short *g_feTextHeap;    // 0x00559278 bump allocator for screen texts

// FUNCTION: 0x000c4620 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// NONMATCHING: register allocation; the game zeroes with EDX (and EDI for the pair, through a copy of the item pointer in EBX), reads the layer counter before saving registers and keeps g_feWidgets' old value in EAX. Body, loop shape and stores match.
// Called by the widget manager's set-up (0x60A6B). Takes three heap layers.
void C_vt_003AB480::Init()
{
    m_active = false;
    m_0B = false;
    m_layer = (short)g_feNextLayer;
    g_feNextLayer += 3;
    m_next = g_feWidgets;
    g_feWidgets = this;
    CFeItem480 *item = m_items;
    for (int n = 3; n != 0; n--, item++) {
        item->sprite = 0;
        item->m_0C = 0;
        CFePair480 zero = { 0, 0 };
        item->pair = zero;
        item->m_10 = 0;
    }
    m_48[0] = 0;
    m_48[1] = 0;
    m_48[2] = 0;
    m_48[3] = 0;
    m_48[4] = 0;
    m_48[5] = 0;
    m_60 = 0;
}

// TU-local layout constants (dynamic initialisers: 0x570600 / 0x5705f8 / 0x570604 / 0x5705b8 / 0x570638 / 0x5705cc).
static float kRowBase = 120.0f;
static float kRowStep = kRowBase * 0.5f;
static float kRowX0 = 220.0f;
static float kRowX1 = kRowX0;
static float kRowX2 = kRowX1;
static float kTextX = kRowX2 + 80.0f;

extern CVec4 g_feCaptionColour;         // 0x00557A00 (g_feFade+0x180)
static const signed char kRowIcon[4] = { 14, 15, 16, 0 };          // 0x396668
static const signed char kRowPrompt[4] = { 1, 2, 3, 0 };           // 0x396670
static const int kRowString[4] = { 0x2e4, 0x2e5, 0x2e6, 0xc1c };   // 0x396674

// FUNCTION: 0x000c4690 ?BuildRow@C_vt_003AB480@@QAEXHPBG0_N@Z (NONMATCHING first draft written from the disassembly: structure and call order agree, but index/this registers, constant loads, the two CVec2 locals per sprite and the icon UV copy differ; tried: nothing beyond the first draft; the TU statics kRowBase.. are guessed names)
void C_vt_003AB480::BuildRow(int index, const unsigned short *caption, const unsigned short *value, bool wide)
{
    int layer = m_layer;
    CFeItem480 *item = &m_items[index];
    float y = (float)index * kRowStep + 210.0f;
    item->m_10 = g_feTexDict.Alloc((int)m_60, layer);
    item->m_0C = g_feTexDict.Alloc((int)m_60, layer + 1);
    int *pair = &item->pair.a;
    for (int k = 2; k != 0; k--, pair++)
        *pair = (int)g_feTexDict.Alloc((int)m_60, layer + 2);
    item->sprite = g_feTexDict.Alloc((int)m_60, layer + 2);

    CFeSpriteDef *s = (CFeSpriteDef *)item->pair.a;
    CVec2 anchor(kTextX, y);
    CVec2 pivot(0.0f, 0.5f);
    s->SetupFontText(g_font, &anchor, &pivot, &g_feCaptionColour, caption, g_2dTextDraw[2], 40.0f);
    s->textScale.x = 1.2f / s->size.x;
    s->textScale.y = 1.2f / s->size.y;
    float gap = 8.0f;
    if (!wide)
        gap = 0.0f;

    CFeSpriteDef *t = (CFeSpriteDef *)item->pair.b;
    CVec2 anchor2(s->size.x + s->pos.x + gap + 5.0f, y);
    t->SetupFontText(g_font, &anchor2, &pivot, &g_feColourSelected, value, g_2dTextDraw[2], 28.0f);
    t->textScale.x = 1.2f / t->size.x;
    t->textScale.y = 1.2f / t->size.y;

    // the value bar
    float grid = (g_hudGridRight - g_hudGridLeft) * 32.0f;
    CFeSpriteDef *r = (CFeSpriteDef *)item->pair.b;
    float w = r->size.x + r->pos.x - kRowX2 + 60.0f;
    float invGrid = 1.0f / grid;
    float invW = 1.0f / w;
    CFeSpriteDef *bar = (CFeSpriteDef *)item->m_10;
    CVec2 barSize(w, 30.0f);
    CVec2 barPivot(0.0f, 0.5f);
    CVec2 barAnchor(kRowX2, y);
    bar->invSize.x = invGrid * 38.0f * invW * 30.0f;
    bar->invSize.y = invGrid * 19.0f * invW * 30.0f;
    bar->pos = CVec2(barAnchor.x - barPivot.x * barSize.x, barAnchor.y - barPivot.y * barSize.y);
    bar->size = barSize;
    bar->colour = *(CVec4 *)g_feCameraTarget;
    bar->draw = (PFN_FeSpriteDraw)HudDrawBar;

    // the arrow icon
    CFeSpriteDef *icon = (CFeSpriteDef *)item->m_0C;
    ((struct CTexture **)icon)[0x30 / 4] = (&g_feArrowTexture)[kRowIcon[index]];
    ((int *)icon)[0x34 / 4] = 0;
    *(CFeUVRect *)((char *)icon + 0x20) = g_feIconUVs[0];
    CVec2 iconSize(50.0f, 50.0f);
    CVec2 iconPivot(0.5f, 0.5f);
    CVec2 iconAnchor(kRowX1, y);
    icon->pos = CVec2(iconAnchor.x - iconPivot.x * iconSize.x, iconAnchor.y - iconPivot.y * iconSize.y);
    icon->size = iconSize;
    icon->colour = *(CVec4 *)g_feCameraTarget;
    icon->draw = (PFN_FeSpriteDraw)Draw2DImage;

    // the prompt text
    CVec2 promptPos(kRowX0, y);
    CVec2 promptPivot(0.5f, 0.5f);
    CHudSprite *prompt = (CHudSprite *)item->sprite;
    prompt->SetPromptText(g_font, (const wchar_t *)g_textBank->strings[kRowString[index]], &promptPos, &promptPivot,
                          (const CVec4 *)g_feCameraTarget, kRowPrompt[index], 2, 0, 32.0f, 0, 3.4028235e38f);
}

// FUNCTION: 0x000c5610
// Slot 0: fade the frame with the screen while it opens or closes.
void C_vt_003AB480::Slot0(int arg)
{
    if (g_feScreenPhase >= 2 && g_feScreenPhase <= 4) {
        CVec4 colour = m_60->colour;
        colour.w = g_fe_557A60;
        m_60->colour = colour;
    }
}

// FUNCTION: 0x000c5670 ?Release@C_vt_003AB480@@UAEXXZ (NONMATCHING prologue: game loads m_layer (eax, lea edi/esi from it) before the +0x68 flag, ours the flag first; tail: ECX/EDX swapped in the inlined root-node unlink and this reloaded via EDX; tried: layer locals, inline layer+1, flag local)
// Widget slot 1: frees the items' blocks, the extra blocks and the root node. Byte +0x68 selects
// the whole-block form (out-of-line FeFree) over the per-item form (FeFree inlined).
void C_vt_003AB480::Release()
{
    int layer = m_layer;
    int layerA = layer + 2;
    int layerB = layer + 1;
    m_active = false;
    if (m_64[4]) {
        if (m_48[3]) g_feTexDict.Free(m_48[3], layerA);
        if (m_48[4]) g_feTexDict.Free(m_48[4], layerA);
        if (m_48[5]) g_feTexDict.Free(m_48[5], layerA);
        if (m_48[0]) { g_feTexDict.Free(m_48[0], layerA); m_48[0] = 0; }
        if (m_48[2]) { g_feTexDict.Free(m_48[2], layerA); m_48[2] = 0; }
        if (m_items[0].m_0C) g_feTexDict.Free(m_items[0].m_0C, layerB);
        m_48[3] = 0;
        m_48[4] = 0;
        m_48[5] = 0;
        m_48[0] = 0;
        m_48[2] = 0;
        m_items[0].m_0C = 0;
    } else {
        CFeItem480 *item = m_items;
        for (int n = 3; n != 0; n--, item++) {
            if (item->sprite) {
                g_feTexDict.Free(item->sprite, layerA);
                item->sprite = 0;
            }
            int *pair = &item->pair.a;
            for (int k = 2; k != 0; k--, pair++) {
                if (*pair) {
                    g_feTexDict.FreeInline((void *)*pair, layerA);
                    *pair = 0;
                }
            }
            if (item->m_0C) {
                g_feTexDict.FreeInline(item->m_0C, layerB);
                item->m_0C = 0;
            }
            if (item->m_10) {
                g_feTexDict.FreeInline(item->m_10, layer);
                item->m_10 = 0;
            }
        }
        if (m_48[0]) { g_feTexDict.FreeInline(m_48[0], layerA); m_48[0] = 0; }
        if (m_48[1]) { g_feTexDict.FreeInline(m_48[1], layerA); m_48[1] = 0; }
        if (m_48[2]) { g_feTexDict.FreeInline(m_48[2], layerA); m_48[2] = 0; }
    }
    FeFreeRootSprite(m_60);
    m_60 = 0;
}

// FUNCTION: 0x000c5a20
void __stdcall FeSplitTitleText(const unsigned short *text, unsigned short **start, unsigned short **end)
{
    int len = 0;
    while (text[len])
        len++;
    int size = len * 2;
    unsigned short *dst = g_feTextHeap;
    g_feTextHeap += size;
    FormatTitleText(dst, text, size, false);
    unsigned short *p = dst + size / 2;
    while (*p != ' ' && p != dst)
        p--;
    if (p == dst) {
        p = dst + size / 2;
        while (*p != ' ' && *p != 0)
            p++;
        if (*p != 0)
            p = dst + size / 2;
    }
    *p = 0;
    *start = dst;
    *end = p + 1;
}

// FUNCTION: 0x000c5ac0
void FeFormatByteText(const unsigned char *value, unsigned short *dst, const unsigned short *fmt)
{
    char number[32];
    struct { UTF16 wide[30]; const UTF16 *extra; } t;
    t.extra = 0;
    sprintf(number, "%d", *value);
    Utf8ToUnicode(number, t.wide, 30);
    const UTF16 *arg = t.extra;
    if (!arg)
        arg = t.wide;
    WStrFormat(dst, fmt, arg, 0, 0, 0);
}
