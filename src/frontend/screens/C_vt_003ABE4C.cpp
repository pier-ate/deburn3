// Front-end screen C_vt_003ABE4C (config/tu_split.csv tu 174, 0x6FCF0-0x70B40, .CRT$XCU segment 167:
// headers H1 H2 H3 H5 H4 H6 H7). Not yet decompiled here: Slot0/Slot1 and 0x709E0.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "game/savegame.h"
#include "core/textbank.h"

// The screen's +0xC member: this screen's slice of the shared text heap (0x100 characters).
// MERGE ITEM: name it in the class (unsigned short *m_text).
static inline unsigned short *&TextSlice(C_vt_003ABE4C *s) { return *(unsigned short **)((char *)s + 0xC); }

// FUNCTION: 0x0006fcf0 (NONMATCHING only register allocation of the SetText text arg: the game sets EAX=0xE and the flag in AL before the branch and picks the string into EDX, here the string takes EAX and the flag CL; tried: ternary, if/else, hoisted strings, flag local, slice local)
bool C_vt_003ABE4C::Activate()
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
    // g_options.pad3F is a flag (SGameOptions::pad3F, MERGE ITEM: name it flag3F).
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text;
    if (g_options.pad3F)
        text = strings[0x19C];
    else
        text = strings[0x193];
    g_widgetMgr.m_w0A98.SetText(0xE, text);
    g_widgetMgr.m_w0A7C.Refresh();
    unsigned short *slice = g_feTextHeap;
    g_feTextHeap += 0x100;
    TextSlice(this) = slice;
    Func_709E0();
    return true;
}
