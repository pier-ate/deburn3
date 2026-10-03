// Front-end screen C_vt_003AC03C (g_screenMgr+0x1090) (config/tu_split.csv tu 221, 0x81090-0x813B0,
// .CRT$XCU segment 210: headers H1 H2 H3 H5 H4 H6). Not yet decompiled: Slot0/Slot1 (0x81140...).
// The "extras" mode screen: m_mode (+4) picks the title (three strings) and the lobby list shown.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/felobby.h"
#include "core/textbank.h"
#include "core/conv.h"

// This screen's +4 member (the private m_data of C_vt_003AC03C starts there).
// MERGE ITEM: name it in the class (int m_mode).
static inline int &Mode(C_vt_003AC03C *s) { return *(int *)((char *)s + 4); }

// 0xD6160 / 0xD61E0 (C_vt_003AB570.cpp, not decompiled): the text for list entry `index` in `mode`.
// index=EAX, mode=ECX; the second also takes the widget on the stack (ret 4).
const unsigned short *ModeTextOn(int index, int mode);
const unsigned short * __stdcall ModeTextOff(int index, int mode, C_vt_003AB570 *widget);

// FUNCTION: 0x00081090
bool C_vt_003AC03C::Show(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    Func_812A0(mode);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x103, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0D08.Func_C9F50();
    g_widgetMgr.m_w61C0.Func_BD180(0, 1, Mode(this), 1);
    Func_81320(0);
    return true;
}

// FUNCTION: 0x000812a0
void C_vt_003AC03C::Func_812A0(int mode)
{
    Mode(this) = mode;
    switch (mode) {
    case 2:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[1753]);    // +0x1B64
        break;
    case 1:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[1752]);    // +0x1B60
        break;
    case 0:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[1751]);    // +0x1B5C
        break;
    }
}

// FUNCTION: 0x00081320
void C_vt_003AC03C::Func_81320(int index)
{
    unsigned char flag;
    if (g_feLobby.m_234 == 4 && (g_feLobby.m_state == 3 || g_feLobby.m_state == 4))
        flag = g_feLobby.m_entries[index + 20].flag;
    else
        flag = g_feLobby.m_entries[index].flag;
    const unsigned short *text;
    if (flag) {
        g_widgetMgr.m_w5D20.Func_D6320(0, index, 0, Mode(this));
        text = ModeTextOn(index, Mode(this));
    } else {
        g_widgetMgr.m_w5D20.Func_D6320(0, index, 1, Mode(this));
        text = ModeTextOff(index, Mode(this), &g_widgetMgr.m_w5D20);
    }
    g_widgetMgr.m_w0D08.SetText(text, 1, 0, 80.0f);
}
