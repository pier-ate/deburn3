// Front-end widget C_vt_003AB540 (config/tu_split.csv tu 291, 0xC1630-0xC2360, .CRT$XCU segment
// 276: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far; 0xC1630 (a 6-way style
// switch, this=EDI, style=EAX), 0xC1970, 0xC1BD0 (set-up), 0xC1ED0 and 0xC21F0 are not.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB540.h"
#include "frontend/fesprite.h"
#include "core/conv.h"
#include "cg1/fenode.h"
#include "cg1/unicode.h"
#include <string.h>
#include <stdio.h>
#include "net/fesprites.h"
extern unsigned short *g_feTextHeap;            // 0x00559278 (frontend/online/screens_C_vt_003ABF04.h)

struct CFont;
extern CFont *g_fontSmall;              // 0x004D6188
// 0x001C1060 (render2d_005; cursor=ECX, text=EDX, font=EDI, scale=XMM3, next and flag on the stack, ret 8)
float __stdcall FeWrapLine(const unsigned short **cursor, const unsigned short *text, CFont *font, float scale,
                          const unsigned short **next, bool flag);

extern CVec2 g_fe_406C60[4];            // 0x00406C60 help box layout (style 0)
extern CVec2 g_fe_406C80;               // 0x00406C80 pos (style 1)
extern CVec2 g_fe_4A3270;               // 0x004A3270 pivot (style 1, runtime-initialised)
extern CVec2 g_fe_406C88;               // 0x00406C88 size (style 1)
extern CVec2 g_fe_406C90[4];            // 0x00406C90 layout (style 2)
extern CVec2 g_fe_406CB0[4];            // 0x00406CB0 layout (style 3)
extern float g_fe_5701F0;               // 0x005701F0 (runtime-initialised)
extern float g_fe_5701FC;               // 0x005701FC (runtime-initialised)
extern CVec4 g_feListColour;            // 0x00557980

// FUNCTION: 0x000c1630 ?Func_C1630@C_vt_003AB540@@QAEXH@Z (NONMATCHING the four style arms match except case 2/3 movss position (game loads the float after the 2nd dword); tail: game frame 0x18 with the root/panel temporaries bounced through two stack CVec2 slots, ours 0x20; tried: named off/p temps, one-expression p, CVec2(x,y) temps for root pos/size, ALIGN_NEED in callee stand-in + ALIGN_PROVIDER in C1BD0)
// Lays the log box out for one of four styles (this=EDI, style=EAX): copies the style's four
// rectangles to +0x840, then sets up the clip node and the two sprites from them and re-wraps.
void C_vt_003AB540::Func_C1630(int style)
{
    int mode = 0;
    float h;
    switch (style) {
    case 0:
        Raw<CVec2>(0x840) = g_fe_406C60[0];
        Raw<CVec2>(0x848) = g_fe_406C60[1];
        Raw<CVec2>(0x850) = g_fe_406C60[2];
        Raw<CVec2>(0x858) = g_fe_406C60[3];
        Raw<CVec2>(0x10) = g_fe_406C60[3];
        mode = 0x1d;
        Raw<float>(0xA8) = 16.0f;
        break;
    case 1:
        Raw<CVec2>(0x840) = g_fe_406C80;
        Raw<CVec2>(0x848) = g_fe_4A3270;
        Raw<CVec2>(0x850) = g_fe_406C88;
        Raw<CVec2>(0x858) = g_fe_406C88;
        Raw<CVec2>(0x10) = g_fe_406C88;
        mode = 0x1e;
        Raw<float>(0xA8) = 9.0f;
        break;
    case 2:
        h = g_fe_5701F0;
        Raw<CVec2>(0x840) = g_fe_406C90[0];
        Raw<CVec2>(0x848) = g_fe_406C90[1];
        Raw<CVec2>(0x850) = g_fe_406C90[2];
        Raw<CVec2>(0x858) = g_fe_406C90[3];
        Raw<CVec2>(0x10) = g_fe_406C90[3];
        Raw<float>(0xA8) = h;
        break;
    case 3:
        h = g_fe_5701FC;
        Raw<CVec2>(0x840) = g_fe_406CB0[0];
        Raw<CVec2>(0x848) = g_fe_406CB0[1];
        Raw<CVec2>(0x850) = g_fe_406CB0[2];
        Raw<CVec2>(0x858) = g_fe_406CB0[3];
        Raw<CVec2>(0x10) = g_fe_406CB0[3];
        Raw<float>(0xA8) = h;
        break;
    }
    CVec2 anchor(Raw<CVec2>(0x840).x, Raw<CVec2>(0x840).y - 1.0f);
    m_860->SetupAnchoredRect(&Raw<CVec2>(0x858), &Raw<CVec2>(0x848), &Raw<CVec2>(0x10), &anchor, &g_feListColour);
    CVec2 p = Raw<CVec2>(0x840) - Raw<CVec2>(0x848) * Raw<CVec2>(0x850);
    m_root->pos = CVec2(p.x, p.y + 2.0f);
    m_root->size = CVec2(Raw<float>(0x850), Raw<float>(0x854));
    ((CFeSpriteSetup *)m_864)->SetupPanelEx(&Raw<CVec2>(0x840), &Raw<CVec2>(0x848), &Raw<CVec2>(0x850), mode, 0);
    Func_C21F0(9);
}

// FUNCTION: 0x000c1970
// Gives the ten text rows their buffers from the screen-text heap (a short one, 0x22 bytes, and a
// long one, 0x80 bytes, each) and goes on to the set-up (0xC1BD0, a tail call).
void C_vt_003AB540::Func_C1970(int mode)
{
    for (int i = 0; i < 10; i++) {
        unsigned short *s = g_feTextHeap;
        g_feTextHeap += 0x11;
        Raw<unsigned short *>(0x7F0 + i * 4) = s;
        *s = 0;
        unsigned short *l = g_feTextHeap;
        g_feTextHeap += 0x40;
        Raw<unsigned short *>(0x818 + i * 4) = l;
        *l = 0;
    }
    Func_C1BD0(mode);
}

// FUNCTION: 0x000c1e60
// Slot 1: free the two sprites and the clip node.
void C_vt_003AB540::Release()
{
    m_active = false;
    g_feTexDict.Free(m_860, m_layer + 1);
    g_feTexDict.Free(m_864, m_layer);
    g_feHeapLayers[m_layer + 1].m_0C = 0;
    m_860 = 0;
    m_864 = 0;
    FeFreeRootSprite(m_root);
    m_root = 0;
}

void FeSpriteFunc_1C4A60(CFeSpriteDef *spr);    // 0x1C4A60 (sprite=ESI)

// FUNCTION: 0x000c1ed0 ?Func_C1ED0@C_vt_003AB540@@QAEXPBGPBD@Z (NONMATCHING structure/calls/constants and the nine unrolled row copies are right; register homes differ: game keeps tag in EBX (loaded at entry, reloaded at the loop head), rows in [esp+0x14], the flag in the dead `this` arg slot [esp+0x38], and has a dead [esp+0x1c] strlen result (frame 0x24 vs ours 0x20, rows in EBX); tried: tag copy local, volatile rows, flag as int, locals after the early return, named strlen local)
// Appends a line of text at the bottom of the ten-row log: every row moves up one (nine short and nine
// long copies), the new line is wrapped to the box width, and the first row of the entry carries `tag`
// followed by a colon in the short column (later rows get a blank).
void C_vt_003AB540::Func_C1ED0(const unsigned short *text, const char *tag)
{
    int rows = 10;
    bool flag = false;
    if (!m_active)
        return;
    float limit = (Raw<float>(0x858) - (Raw<float>(0xB4) + Raw<float>(0xAC) + Raw<float>(0xA8))) * 0.04347826f;
    const unsigned short *cursor = text;
    const unsigned short *next;
    FeWrapLine(&cursor, text, g_fontSmall, limit, &next, true);
    if (cursor == next)
        return;
    for (;;) {
        rows--;
        for (int k = 0; k < 9; k++) {
            memcpy(Raw<unsigned short *>(0x7F0 + k * 4), Raw<unsigned short *>(0x7F4 + k * 4), 0x20);
            memcpy(Raw<unsigned short *>(0x818 + k * 4), Raw<unsigned short *>(0x81C + k * 4), 0x80);
        }
        if (!flag && strlen(tag) != 0) {
            char buf[0x11];
            _snprintf(buf, 0x11, "%s:", tag);
            Utf8ToUnicode(buf, Raw<unsigned short *>(0x814), 0x11);
            flag = true;
            FeSpriteFunc_1C4A60(m_860);
            limit = (Raw<float>(0x858) - (Raw<float>(0xB4) + Raw<float>(0xAC) + Raw<float>(0xA8))) * 0.04347826f;
            rows = 9;
        } else {
            unsigned short *name = Raw<unsigned short *>(0x814);
            name[0] = 0x20;
            name[1] = 0;
        }
        FeWrapLine(&cursor, cursor, g_fontSmall, limit, &next, true);
        if (cursor == next)
            break;
        int len = (int)(next - cursor) * 2;
        memcpy(Raw<unsigned short *>(0x83C), cursor, len);
        *(unsigned short *)((char *)Raw<unsigned short *>(0x83C) + len) = 0;
        cursor = next;
        if (*next == 0)
            break;
    }
    Func_C21F0(rows - 1);
    FeSpriteFunc_1C4A60(m_860);
}

// FUNCTION: 0x000c21f0 ?Func_C21F0@C_vt_003AB540@@QAEXH@Z (NONMATCHING frame 0x88 vs 0x8c: the game spills the row counter i and keeps `next` in EDX across the memcpy (len in EBX), mine keeps i in EBX and reloads next from the stack after the stores; the rest of the shape and XMM4 limit match; tried: i>=1, i outside for, split condition, end local, cursor assigned before the copy)
// The widget keeps two parallel tables of text rows: short strings (+0x7F0, 0x22 bytes each) and
// long ones (+0x818, 0x80 bytes each, one-based from this side). Every long row wider than the box
// is cut to its first wrapped line; the remainder moves down one row at a time through the rows
// above it, the short rows alongside.
void C_vt_003AB540::Func_C21F0(int rows)
{
    CONV_STACK_THIS();
    if (!m_active)
        return;
    float limit = (Raw<float>(0x858) - (Raw<float>(0xB4) + Raw<float>(0xAC) + Raw<float>(0xA8))) * 0.04347826f;
    for (int i = rows; i > 0; i--) {
        unsigned short **row = &Raw<unsigned short *>(0x818 + i * 4);
        if (**row == 0 || !(HudFontTextWidth(g_fontSmall, *row) > limit))
            continue;
        unsigned short buf[64];
        memcpy(buf, *row, sizeof(buf));
        const unsigned short *cursor = buf;
        const unsigned short *next;
        do {
            FeWrapLine(&cursor, cursor, g_fontSmall, limit, &next, true);
            if (cursor == next)
                break;
            int len = (int)(next - cursor) * 2;
            memcpy(*row, cursor, len);
            *(unsigned short *)((char *)*row + len) = 0;
            cursor = next;
            if (*next == 0)
                break;
            if (i > 0) {
                unsigned short **s = &Raw<unsigned short *>(0x7F0);
                int k = i;
                do {
                    memcpy(s[0], s[1], 0x20);
                    memcpy(s[10], s[11], 0x80);
                    s++;
                    k--;
                } while (k != 0);
            }
            unsigned short *name = Raw<unsigned short *>(0x7F0 + i * 4);
            name[0] = 0x20;
            name[1] = 0;
        } while (*next != 0);
    }
}
