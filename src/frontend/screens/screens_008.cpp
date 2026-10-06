// Front-end screens, results list helpers (config/tu_split.csv tu 191, 0x755E0-0x75E9A,
// .CRT$XCU segment 184: headers H1 H2 H3 H5 H4 H6). 0x755E0 builds the results table (not yet
// decompiled); 0x75950 is the operator= of a 0x50-byte text record
// (frontend/fetextrecord.h; callers in three TUs), 0x759F0 the table's layout (not yet decompiled).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/fetextrecord.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include <stdlib.h>
#include <stdio.h>

// One entry of the results table at 0x4686C0 (8 of 0x38 bytes).
struct CResultEntry
{
    bool        valid;                  // +0x00
    char        pad01[0x30 - 0x01];
    int         score;                  // +0x30
    const char *name;                   // +0x34
};

enum
{
    TEXT_PROMPT_BUTTON1 = 0x8B,
    TEXT_PROMPT_BUTTON2 = 0x13E,
    PROMPT_CUSTOM = 9,
};

// FUNCTION: 0x00075950 ??4CFeTextRecord@@
// Not inline: the three callers (0x759F0 here, 0x96FE0, 0xCF5F9) all call it.
CFeTextRecord &CFeTextRecord::operator=(const CFeTextRecord &o)
{
    m_00 = o.m_00;
    m_10 = o.m_10;
    m_14 = o.m_14;
    m_18 = o.m_18;
    m_1c = o.m_1c;
    m_20 = o.m_20;
    m_30 = o.m_30;
    m_34 = o.m_34;
    m_38 = o.m_38;
    m_3c = o.m_3c;
    m_40 = o.m_40;
    m_44 = o.m_44;
    m_text = o.m_text;
    m_4c = o.m_4c;
    return *this;
}

// FUNCTION: 0x000759b0
// qsort order: valid entries first, then by descending score.
int CompareResultEntries(const void *pa, const void *pb)
{
    const CResultEntry *a = (const CResultEntry *)pa;
    const CResultEntry *b = (const CResultEntry *)pb;
    if (!b->valid)
        return -1;
    if (!a->valid)
        return 1;
    if (a->score < b->score)
        return 1;
    if (a->score > b->score)
        return -1;
    return 0;
}

// FUNCTION: 0x00075db0  (NONMATCHING: the game builds an EBP frame (no alignment; wave3-frontend-2 rule 5) so messageId takes EBX; here EBP is free and messageId arrives on the stack into EBP, ret 0xC instead of 8)
// The message screen (g_screenMgr+0xF0C) used by the flow states for errors and confirmations.
bool C_vt_003ABDE4::Show(int titleId, int messageId, int prompt)
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(8, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[titleId]);
    if (prompt == PROMPT_CUSTOM)
        g_widgetMgr.m_w0E70.SetPromptTexts(prompt, g_textBank->strings[messageId],
                                            g_textBank->strings[TEXT_PROMPT_BUTTON1],
                                            g_textBank->strings[TEXT_PROMPT_BUTTON2], 0xE, false);
    else
        g_widgetMgr.m_w0E70.SetPrompt(prompt, g_textBank->strings[messageId], 0xF, false);
    return true;
}

// The results board's per-row cell tables (placeholder names): five cells of {draw, text size, record}
// per row at 0x46779C, their text buffers (35 characters) at 0x467B86 and the records at 0x56C850
// (row 0 is the header row, board row r uses record row r + 1).
struct SCellCb { void *draw; void *size; CFeTextRecord *rec; };
extern SCellCb g_fe_46779C[8][5];       // 0x0046779C
extern UTF16   g_fe_467B86[8][5][35];   // 0x00467B86
extern CFeTextRecord g_fe_56C850[9][5]; // 0x0056C850
extern CFeTextRecord g_fe_56D850;       // 0x0056D850 the text record template
extern CVec4 g_feCaptionColour;         // 0x00557A00
void DrawFeCellFitB();                  // 0x1C3750
void FeDrawCellText();                  // 0x1C4750
void DrawFeCellFitA();                  // 0x1C3A80
void FeDrawCellTextA();                 // 0x1C4850
void __stdcall LayoutResultCells(C_vt_003ABFC4 *screen);    // 0x759F0 (screen on the stack, ret 4)

// operator= of CFeTextRecord, inlined here (the game calls it out of line elsewhere).
static __forceinline void CopyTextRecord(CFeTextRecord *d, const CFeTextRecord *o)
{
    d->m_00 = o->m_00;
    d->m_10 = o->m_10;
    d->m_14 = o->m_14;
    d->m_18 = o->m_18;
    d->m_1c = o->m_1c;
    d->m_20 = o->m_20;
    d->m_30 = o->m_30;
    d->m_34 = o->m_34;
    d->m_38 = o->m_38;
    d->m_3c = o->m_3c;
    d->m_40 = o->m_40;
    d->m_44 = o->m_44;
    d->m_text = o->m_text;
    d->m_4c = o->m_4c;
}

// FUNCTION: 0x000755e0 ?Slot2@C_vt_003ABFC4@@ (NONMATCHING structure/callees match but the frame (0x44 vs ours 0x34, the game keeps this in ESI and the two 0.5/0 CVec2 locals in the frame), the template-copy schedule (game loads 0x56D864/0x56D860 first, then the CVec4s; ours movaps first, rec at a different base) and the inline wide-string copy loop differ; tried: CopyTextRecord inline helper + CVec2 locals, qsort/_snprintf/Utf8ToUnicode/IntToWStr pinned stand-ins; the record/callback/text tables (0x46779C, 0x467B86, 0x56C850) are placeholder externs)
// Adds a row to the results board, re-sorts it and rebuilds the first and third cell of every
// row (name or "Pending", and the score or the "no score" text) with the board's text styles.
void C_vt_003ABFC4::Slot2(int arg)
{
    ((COnlineScreen3ABF84 *)this)->ApplyDecrease(arg);
    qsort(g_onlineBoard, 8, 0x38, CompareResultEntries);
    if (g_fe_55490A) {
        g_widgetMgr.m_w49D0.Func_ED140();
        LayoutResultCells(this);
    }
    int count = RawAt<int>(g_fe_56D810, 8);
    for (int n = 1; n < count; n++) {
        const SOnlineBoardRow *row = &g_onlineBoard[n - 1];
        char name[36];
        if (row->m_used)
            _snprintf(name, 0x23, "%s", (const char *)RawAt<int>((void *)row, 0x34));
        else
            _snprintf(name, 0x23, "%s", "Pending");
        UTF16 *dst = g_fe_467B86[n - 1][0];
        Utf8ToUnicode(name, dst, 0x23);
        CFeTextRecord *rec = &g_fe_56C850[n][0];
        CVec2 size(0.0f, 0.5f);
        CopyTextRecord(rec, &g_fe_56D850);
        rec->m_20 = g_feColourSelected;
        rec->m_text = (const char *)dst;
        rec->m_30 = size.x;
        rec->m_34 = size.y;
        g_fe_56D850.m_text = (const char *)dst;
        g_fe_46779C[n - 1][0].draw = (void *)DrawFeCellFitB;
        g_fe_46779C[n - 1][0].size = (void *)FeDrawCellText;
        g_fe_46779C[n - 1][0].rec = rec;
    }
    for (int n = 1; n < count; n++) {
        const SOnlineBoardRow *row = &g_onlineBoard[n - 1];
        UTF16 *dst = g_fe_467B86[n - 1][2];
        if (row->m_used) {
            if (row->m_score >= 0) {
                IntToWStr(dst, row->m_score, 0, g_thousandSep);
            } else {
                const UTF16 *src = g_textBank->strings[0x2ec];
                UTF16 *end = dst + 0x22;
                UTF16 *d = dst;
                *d = *src;
                for (; d < end; d++, src++) {
                    if (*src == 0)
                        break;
                    d[1] = src[1];
                    if (d + 1 >= end) {
                        *end = 0;
                        break;
                    }
                }
            }
            CFeTextRecord *rec = &g_fe_56C850[n][2];
            CVec2 size(1.0f, 0.5f);
            CopyTextRecord(rec, &g_fe_56D850);
            rec->m_20 = g_feCaptionColour;
            rec->m_text = (const char *)dst;
            rec->m_30 = size.x;
            rec->m_34 = size.y;
            g_fe_56D850.m_text = (const char *)dst;
            g_fe_46779C[n - 1][2].draw = (void *)DrawFeCellFitA;
            g_fe_46779C[n - 1][2].size = (void *)FeDrawCellTextA;
            g_fe_46779C[n - 1][2].rec = rec;
        } else {
            g_fe_46779C[n - 1][2].draw = 0;
            g_fe_46779C[n - 1][2].size = 0;
            g_fe_46779C[n - 1][2].rec = 0;
        }
    }
    g_widgetMgr.m_w49D0.Func_ED6C0();
}
