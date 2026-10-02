// Front-end screens, results list helpers (config/tu_split.csv tu 191, 0x755E0-0x75E9A,
// .CRT$XCU segment 184: headers H1 H2 H3 H5 H4 H6). 0x755E0 builds the results table (not yet
// decompiled); 0x75950 is the operator= of a 0x50-byte text record
// (frontend/fetextrecord.h; callers in three TUs), 0x759F0 the table's layout (not yet decompiled).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/fetextrecord.h"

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
