// Front-end widget C_vt_003AB580 (config/tu_split.csv tu 306, .CRT$XCU segment 291: headers
// H1 H2 H3 H5 H4 H6). Split correction: the TU starts at 0xCD350 (the set-up, this=ESI, called
// from 0x7A1A9); 0xCD2A0 is C_vt_003AB5A0's prompt poll (this = g_widgetMgr+0xE70) and belongs
// to C_vt_003AB5A0.cpp. 0xCD350 and 0xCD5E0 (the layout it calls) are not decompiled yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB580.h"
#include "cg1/wstring.h"

// FUNCTION: 0x000cd560 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// NONMATCHING: the game hoists only layer*16 out of the loop and adds the block-list offset in the loop (`lea edx,[edi+ecx+4]`); here LTCG hoists layer*16+4 (the same difference as 0xEEFD0). The rest matches.
// Slot 1: free the six sprites (FeFree inlined).
void C_vt_003AB580::Release()
{
    int layer = m_layer;
    m_active = false;
    for (int i = 0; i < 6; i++) {
        g_feTexDict.Free(m_sprites[i], layer);
        m_sprites[i] = 0;
    }
}

// The widget's layout block past the sprites (m_24): the column rectangle and the text buffers.
struct CTallyTextView
{
    char            pad00[0x28];
    float           left;               // +0x28
    float           top;                // +0x2C
    float           width;              // +0x30
    float           height;             // +0x34
    unsigned short *numbers[2];         // +0x38 one string buffer per column
};

extern UTF16  g_playerNames[][18];      // 0x004CFAD4 (g_race+0x28934), 0x24 bytes per player
extern int    g_fe_4D4960[2];           // 0x004D4960 (g_crashSetup2P+0x1C8) the two numbers shown
extern CVec4  g_feColourSelected;       // 0x00557890
extern CVec4  g_feCaptionColour;        // 0x00557A00 (g_feFade+0x180)
extern CVec2  g_fe_407880;              // 0x00407880 (1.2, 1.2)
static const float s_columns[2] = { 0.55f, 0.83f };     // 0x397278

// FUNCTION: 0x000cd5e0 (NONMATCHING the body's calls and structure agree, but the game takes `this` from [ebp+8] into EBX (ret 4) and reuses that slot as the table pointer, with only 0.5/1.0 hoisted; ours has this in EDI (as a member with an aligned caller), hoists 0.55/2.0/0.7/1.2 into XMM5-7 and walks the arrays by index; tried: CVec2 aligned caller, CVec4 caller (adds and esp,-8), index loop)
// Writes the number under each column's player name (the name above, the number below).
void C_vt_003AB580::LayoutTexts()
{
    CTallyTextView *v = (CTallyTextView *)this;
    CVec2 pivotA(0.5f, 1.0f);
    CVec2 pivotB(0.5f, 0.5f);
    float yB = v->height * 0.5f + v->top;
    for (int i = 0; i < 2; i++) {
        float x = s_columns[i] * v->width + v->left;
        IntToWStr(v->numbers[i], g_fe_4D4960[i], 0, 0);
        CVec2 posA(x, v->top - 2.0f);
        CFeSpriteDef *name = m_sprites[1 + i];
        name->SetupFontText(g_font, &posA, &pivotA, &g_feColourSelected, g_playerNames[i], g_2dTextDraw[2],
                            v->height * 0.7f);
        CVec2 tsA(g_fe_407880.x / name->size.x, g_fe_407880.y / name->size.y);
        name->textScale = *(CFeTextScale *)&tsA;
        CVec2 posB(x, yB);
        CFeSpriteDef *num = m_sprites[3 + i];
        num->SetupFontText(g_font, &posB, &pivotB, &g_feCaptionColour, v->numbers[i], g_2dTextDraw[2],
                           v->height * 1.2f);
        CVec2 tsB(g_fe_407880.x / num->size.x, g_fe_407880.y / num->size.y);
        num->textScale = *(CFeTextScale *)&tsB;
    }
}
