// Button-prompt bar helper (config/tu_split.csv tu 304, 0xCBDE0-0xCBE3B, .CRT$XCU segment 289:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"

// FUNCTION: 0x000cbde0
// Callers 0x75E8D, 0x7765D, 0x88466, 0x8AB3E, 0x8AC3E, 0x934BA, 0xB3BFA (all on g_widgetMgr+0xE70).
void C_vt_003AB5A0::SetPrompt(int prompt, const unsigned short *text, int style, bool flag)
{
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[prompt].first <= 9)
        button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].first]];
    if (g_promptButtons[prompt].second <= 9)
        button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[prompt].second]];
    SetPromptTexts(prompt, text, button1, button2, style, flag);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
int g_buttonTextIds[15] = { 425, 426, 429, 286, 427, 428, 3984, 3984, 3984, 3984, 0, 0, 0, 0, 0 }; // 0x003EBC5C (b6x: 15; g_promptButtons holds 0-14, 15 = none)
// ==== end of data ====
