// Front-end screens C_vt_003ABE5C, C_vt_003ABF54 and C_vt_003AC09C (config/tu_split.csv tu 216,
// 0x7E660-0x80290, .CRT$XCU segment 200..207: headers H1 H2 H3 H5 H4 H6). The TU also holds the
// folded Slot1 of C_vt_003AC0E8 (0x7F9C0), whose own methods are at 0x70BF0.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "game/savegame.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"

// FUNCTION: 0x0007f9c0
// Slot 1 of C_vt_003AC0E8 (vtable 0x3AC0E8): just resets the save flows (a tail jump).
void C_vt_003AC0E8::Slot1()
{
    ResetSaveFlows();
}

// FUNCTION: 0x0007e960
// Opens the screen with the message box widget and the title text.
bool C_vt_003ABE5C::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w68F0.Func_D0890(false, 5, 0, 0, 0);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x1B0]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}
