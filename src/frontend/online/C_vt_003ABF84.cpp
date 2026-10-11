// Online screen C_vt_003ABF84 (config/tu_split.csv tu 251, 0x96B00-0x977D0, .CRT$XCU segment 239:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include <stdlib.h>
#include <float.h>
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/fetextrecord.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABF04.h"      // g_feTextHeap
#include "gamemodes/modec.h"                            // g_localPlayerKey
#include "gamemodes/modetext.h"                         // FormatWithText
#include "cg1/wstring.h"                                // IntToWStr, g_minusSign, g_thousandSep
#include "core/textbank.h"
#include "hud/hudwidget.h"                              // SetPromptText

// FUNCTION: 0x00096b00 ?Slot2@COnlineScreen3ABF84@@
void COnlineScreen3ABF84::Slot2(int arg)
{
    ApplyDecrease(arg);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), CompareOnlineRows);
    Refresh();
}

// FUNCTION: 0x00096b30 ?Slot3@COnlineScreen3ABF84@@
void COnlineScreen3ABF84::Slot3(int arg)
{
    ApplyIncrease(arg);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), CompareOnlineRows);
    Refresh();
}

// FUNCTION: 0x00096b60 ?CompareOnlineRows@@
int __cdecl CompareOnlineRows(const void *a, const void *b)
{
    const SOnlineBoardRow *rowA = (const SOnlineBoardRow *) a;
    const SOnlineBoardRow *rowB = (const SOnlineBoardRow *) b;
    if (!rowB->m_used) {
        return -1;
    }
    if (!rowA->m_used) {
        return 1;
    } else {
        int sa = rowA->m_score, sb = rowB->m_score;
        if (sa < sb) {
            return 1;
        }
        return (sa <= sb) - 1;
    }
}

// The screen's two helpers (same TU, not decompiled): 0x96BA0 takes the screen on the stack (ret 4);
// 0x96FE0 lays one board row out (row in EAX, mode on the stack, ret 4).
void __stdcall Func_96BA0(COnlineScreen3ABF84 *screen);        // 0x96BA0
void __stdcall Func_96FE0(int row, int mode);                  // 0x96FE0

extern CVec4 g_feCaptionColour;                 // 0x00557A00 (g_feFade+0x180)
extern CFeTextRecord g_fe_56D850;               // 0x0056D850 (template)
extern CFeTextRecord g_fe_56D250;               // 0x0056D250 (the caption's record)
extern UTF16 g_fe_4682E8[];                     // 0x004682E8 (the caption's text buffer)
extern struct SFeCellDraw { void *draw; void *xform; CFeTextRecord *record; } g_fe_4678E0;    // 0x004678E0
void DrawFeCellTextXformA();                    // 0x1C3DB0 (callback; only its address is stored)
void FeDrawCellTextA();                         // 0x1C4850 (callback; only its address is stored)

// FUNCTION: 0x00097520 ?Refresh@COnlineScreen3ABF84@@QAEXXZ (NONMATCHING prologue, calls, branch structure and all globals follow the disassembly; differs in: the m_49 test layout (game: test/je to the search loop placed after `xor eax,eax; jmp`, ours hoists `xor edx,edx` and jumps over the search), 0x96FE0's row arrives in EDX in the stand-in (game EAX), and the text-record copy is scheduled differently (game loads m_00 first and interleaves int moves of +0x10..+0x1C with the stores; the centre CVec2 lives at esp+0x18); tried: pointer loops with int-cast compares (jl now matches), int-typed copies of +0x10..+0x1C, if/else for the m_49 search)
// Lays the sorted table out: the local player's row is shown first, and with the totals flag the
// caption gets the sum of the first two scores, otherwise the first two players' names.
void COnlineScreen3ABF84::Refresh()
{
    if (g_fe_55490A) {
        g_widgetMgr.m_w49D0.Func_ED140();
        Func_96BA0(this);
    }
    int me;
    if (m_49) {
        me = 0;
    } else {
        me = 0;
        int i = 0;
        for (const SOnlineBoardRow *r = g_onlineBoard; (int)&r->m_player < (int)&g_onlineBoard[8].m_player; r++, i++) {
            if (r->m_player == &g_localPlayerKey) {
                me = i;
                break;
            }
        }
    }
    Func_96FE0(me, 1);
    if (!m_49)
        goto done;
    Func_96FE0(1, 3);
    if (m_48) {
        int total = 0;
        for (const SOnlineBoardRow *r = g_onlineBoard; (int)&r->m_score < (int)&g_onlineBoard[2].m_score; r++) {
            if (r->m_used)
                total += r->m_score;
        }
        UTF16 *dst = g_fe_4682E8;
        if (total < 0) {
            g_fe_4682E8[0] = g_minusSign;
            total = -total;
            dst = g_fe_4682E8 + 1;
        }
        IntToWStr(dst, total, 0, g_thousandSep);
        CFeTextRecord &rec = g_fe_56D250;
        const CFeTextRecord &tmpl = g_fe_56D850;
        rec.m_00 = tmpl.m_00;
        *(int *)&rec.m_10 = *(const int *)&tmpl.m_10;
        *(int *)&rec.m_14 = *(const int *)&tmpl.m_14;
        *(int *)&rec.m_18 = *(const int *)&tmpl.m_18;
        *(int *)&rec.m_1c = *(const int *)&tmpl.m_1c;
        rec.m_40 = tmpl.m_40;
        CVec2 centre(0.0f, 0.5f);
        rec.m_38 = tmpl.m_38;
        rec.m_3c = tmpl.m_3c;
        rec.m_44 = tmpl.m_44;
        rec.m_4c = tmpl.m_4c;
        *(int *)&rec.m_30 = *(const int *)&centre.x;
        *(int *)&rec.m_34 = *(const int *)&centre.y;
        rec.m_20 = g_feCaptionColour;
        rec.m_text = (const char *)g_fe_4682E8;
        g_fe_4678E0.draw = (void *)DrawFeCellTextXformA;
        g_fe_4678E0.record = &rec;
        g_fe_4678E0.xform = (void *)FeDrawCellTextA;
    } else if (g_onlineBoard[0].m_used && g_onlineBoard[1].m_used) {
        unsigned short *text = g_feTextHeap;
        const CPlayerKey *key = g_onlineBoard[0].m_player;
        g_feTextHeap += 0x40;
        CUtf8Text name = { (const char *)key };
        FormatWithText(name, text, g_textBank->strings[0x2F0]);
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(320.0f, 340.0f);
        int root = g_feTextureId;
        g_widgetMgr.m_w4A30.m_active = true;
        g_widgetMgr.m_w4A30.m_0B = false;
        CHudSprite *spr = (CHudSprite *)g_feTexDict.Alloc(root, g_fe_554968 + 1);
        g_fe_554990 = spr;
        spr->SetPromptText(g_font, (const wchar_t *)text, &pos, &pivot, (const CVec4 *)g_feCameraTarget,
                           1, 0, 0, 35.0f, 0, FLT_MAX);
        g_fe_554994 = 0;
    }
done:
    g_widgetMgr.m_w49D0.Func_ED6C0();
}
