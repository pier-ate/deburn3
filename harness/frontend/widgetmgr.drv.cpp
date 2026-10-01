// Harness driver for src/frontend/widgetmgr.cpp.
#include "frontend/widgetmgr.h"

// CRT stand-in (the harness links /NODEFAULTLIB).
extern "C" int __cdecl _purecall() { return 0; }

// Stand-ins for the widget virtuals (each lives in its own src/frontend/widgets/ TU).
#define WIDGET_STUBS(C) int C::Slot0(int arg) { return arg; } void C::Release() {}
WIDGET_STUBS(C_vt_003AB478)
WIDGET_STUBS(C_vt_003AB480)
WIDGET_STUBS(C_vt_003AB488)
WIDGET_STUBS(C_vt_003AB490)
WIDGET_STUBS(C_vt_003AB498)
WIDGET_STUBS(C_vt_003AB4A0)
WIDGET_STUBS(C_vt_003AB4A8)
WIDGET_STUBS(C_vt_003AB4B0)
WIDGET_STUBS(C_vt_003AB4B8)
WIDGET_STUBS(C_vt_003AB4C0)
WIDGET_STUBS(C_vt_003AB4C8)
WIDGET_STUBS(C_vt_003AB4D0)
WIDGET_STUBS(C_vt_003AB4D8)
WIDGET_STUBS(C_vt_003AB4E0)
WIDGET_STUBS(C_vt_003AB4E8)
WIDGET_STUBS(C_vt_003AB4F0)
WIDGET_STUBS(C_vt_003AB4F8)
WIDGET_STUBS(C_vt_003AB500)
WIDGET_STUBS(C_vt_003AB508)
WIDGET_STUBS(C_vt_003AB510)
WIDGET_STUBS(C_vt_003AB518)
WIDGET_STUBS(C_vt_003AB520)
WIDGET_STUBS(C_vt_003AB528)
WIDGET_STUBS(C_vt_003AB530)
WIDGET_STUBS(C_vt_003AB538)
WIDGET_STUBS(C_vt_003AB540)
WIDGET_STUBS(C_vt_003AB548)
WIDGET_STUBS(C_vt_003AB550)
WIDGET_STUBS(C_vt_003AB558)
WIDGET_STUBS(C_vt_003AB560)
WIDGET_STUBS(C_vt_003AB568)
WIDGET_STUBS(C_vt_003AB570)
WIDGET_STUBS(C_vt_003AB578)
WIDGET_STUBS(C_vt_003AB580)
WIDGET_STUBS(C_vt_003AB588)
WIDGET_STUBS(C_vt_003AB590)
WIDGET_STUBS(C_vt_003AB598)
WIDGET_STUBS(C_vt_003AB5A0)
WIDGET_STUBS(C_vt_003AB5A8)
WIDGET_STUBS(C_vt_003AB5B0)
WIDGET_STUBS(C_vt_003AB5B8)
WIDGET_STUBS(C_vt_003AB5C0)
WIDGET_STUBS(C_vt_003AB5C8)
WIDGET_STUBS(C_vt_003AB5D0)
WIDGET_STUBS(C_vt_003AB5D8)

void C_vt_003A9AEC::Reset() {}
void C_vt_003A9AEC::ClearFlag() { m_flag = false; }
void C_vt_003A9AEC::Slot2() {}
void C_vt_003A9AEC::Slot3() {}
void C_vt_003A9AEC::Slot4() {}
void C_vt_003A9AEC::SetItems(void *items, int count) { m_items = items; m_count = count; }

// The game constructs g_widgetMgr from its .CRT$XCU initialiser (0x269510: mov eax,0x54FF30; jmp 0x603A0).
extern "C" __declspec(dllexport) void *HarnessEntry()
{
    return &g_widgetMgr;
}
