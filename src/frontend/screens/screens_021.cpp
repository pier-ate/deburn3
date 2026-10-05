// Front-end screens TU (config/tu_split.csv tu 223, 0x817D0-0x828F0): the goal list screen
// C_vt_003ABEB4 and its text helpers, and the goal group screen C_vt_003AC004.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "gamemodes/racestats.h"
extern int g_language;               // 0x0045B9BC (audio/musicplayerdata.h pulls in <xtl.h>)
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "cg1/wstring.h"
#include "score/scoremessage.h"
#include "frontend/fescreen.h"
extern int g_feArrowsEnabled;           // 0x004A1D70 (widgets_009)

// FUNCTION: 0x000817d0
void FormatCountText(UTF16 *dst, int value)
{
    FormatInt(&value, dst, g_textBank->strings[0x3B4]);
}

// FUNCTION: 0x00081800 FormatDistanceText (NONMATCHING: frame slot and everything else match, but the store of the L" " local is hoisted to the entry here while the game stores it inside the lang 3..5 branch; sinking the stores (decl/init in the branch, decl at top + assign in branch, init before IntToWStr) makes LTCG overlay the local on the dead metres slot and drop `push ecx`; tried: 7 shapes)
// Writes a distance in metres as "<number> <unit>": feet for languages 0 and 1, metres otherwise.
void FormatDistanceText(UTF16 *dst, float metres)
{
    UTF16 space[2] = { 0x20, 0 };
    int lang = g_language;
    int textId;
    if (lang == 0 || lang == 1) {
        metres *= 3.28084f;
        textId = 0x7D7;
    } else {
        textId = 0x7D6;
    }
    const UTF16 *unit = g_textBank->strings[textId];
    UTF16 *p = dst;
    if (metres < 0.0f) {
        metres = 0.0f - metres;
        *p++ = g_minusSign;
    }
    int n = (int)metres;
    if (n < 0) {
        n = -n;
        *p++ = g_minusSign;
    }
    IntToWStr(p, n, 0, g_thousandSep);
    if (lang >= 3 && lang <= 5)
        WStrCat(dst, space);
    WStrCpy(dst + WStrLen(dst), unit);
}

// FUNCTION: 0x000818f0
// Shows the goal list screen: becomes the current screen and builds the widgets.
bool C_vt_003ABEB4::Show()
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x103, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0A98.SetText(14, g_textBank->strings[0x1B5]);
    *(int *)&m_data[0x71C] = 0;
    Func_82010();
    return true;
}

// FUNCTION: 0x000819a0 ?Slot0@C_vt_003ABEB4@@
// Per-frame input of the goal list: back leaves, up/down scroll the list (25 = last first row) and
// the two arrows dim at either end. SetArrows' two end cases are inlined here.
void C_vt_003ABEB4::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    if (g_race.input.MenuBack(0)) {
        g_fe_557A68 = 3;
        g_feScreenPhase = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        PlayFeStartSound();
        return;
    }
    int *top = (int *)&m_data[0x71C];
    if (g_race.input.MenuUp(0)) {
        if (*top > 0) {
            --*top;
            RefreshGoalTexts(this);
            g_sfx.Func_141400();
        }
    } else if (g_race.input.MenuDown(0)) {
        if (*top < 25) {
            ++*top;
            RefreshGoalTexts(this);
            g_sfx.Func_141400();
        }
    }
    int pos = *top;
    if (pos > 0) {
        if (pos < 25) {
            g_widgetMgr.m_w49D0.SetArrows(0);
        } else {
            CVec4 on;
            on.x = 1.0f; on.y = 1.0f; on.z = 1.0f; on.w = 1.0f;
            CVec4 dim;
            dim.x = 1.0f; dim.y = 1.0f; dim.z = 1.0f; dim.w = 0.5f;
            if (g_feArrowsEnabled) {
                g_widgetMgr.m_w49D0.m_arrow0->colour = on;
                g_widgetMgr.m_w49D0.m_arrow1->colour = dim;
            }
        }
    } else if (pos < 25) {
        CVec4 on;
        on.x = 1.0f; on.y = 1.0f; on.z = 1.0f; on.w = 1.0f;
        CVec4 dim;
        dim.x = 1.0f; dim.y = 1.0f; dim.z = 1.0f; dim.w = 0.5f;
        if (g_feArrowsEnabled) {
            g_widgetMgr.m_w49D0.m_arrow0->colour = dim;
            g_widgetMgr.m_w49D0.m_arrow1->colour = on;
        }
    }
}

// FUNCTION: 0x00082290
// Fills the five visible rows: the goal's name (m_data+0x2BC + 0x58 * row) and its description.
void __stdcall RefreshGoalTexts(C_vt_003ABEB4 *screen)
{
    CVec4   aligned;                    // dead: reproduces the game's `and esp,-16` frame
    char   *base  = (char *)screen;
    int     row   = 0;
    UTF16  *name  = (UTF16 *)(base + 4);
    UTF16  *desc  = (UTF16 *)(base + 0x2C0);
    for (; row < 5; row++, name += 30, desc += 44) {
        int goal = *(int *)(base + 0x720) + row;
        if (goal < 0 || goal >= 30) {
            *desc = 0;
            *name = 0;
        } else {
            const UTF16 *text = g_textBank->strings[g_goalNameIds[goal]];
            if (text) {
                WStrCpy(desc, text);
            } else {
                desc[0] = '?';
                desc[1] = 0;
            }
            FormatGoalText(goal, 1, name);
        }
    }
}

// FUNCTION: 0x000828c0
bool C_vt_003AC004::AllGoalsMet()
{
    for (int i = 0; i < 5; i++) {
        if (!g_savedGoalMet[*(int *)&m_data[0] * 5 + i])
            return false;
    }
    return true;
}
