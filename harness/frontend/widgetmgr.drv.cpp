// Harness driver for src/frontend/widgetmgr.cpp.
#include "frontend/widgetmgr.h"

// CRT stand-in (the harness links /NODEFAULTLIB).
extern "C" int __cdecl _purecall() { return 0; }

// Stand-ins for the widget virtuals (each lives in its own src/frontend/widgets/ TU).
#define WIDGET_STUBS(C) void C::Slot0(int arg) {} void C::Release() {}
WIDGET_STUBS(C_vt_003AB478)
WIDGET_STUBS(CB3EventSummaryComponent)
WIDGET_STUBS(C_vt_003AB488)
WIDGET_STUBS(CB3HeadingComponent)
WIDGET_STUBS(C_vt_003AB498)
WIDGET_STUBS(C_vt_003AB4A0)
WIDGET_STUBS(CB3TableComponent)
WIDGET_STUBS(C_vt_003AB4B0)
WIDGET_STUBS(C_vt_003AB4B8)
WIDGET_STUBS(CB3HelpBarComponent)
WIDGET_STUBS(CB3VOptionsSelectComponent)
WIDGET_STUBS(CB3SatNavComponent)
WIDGET_STUBS(C_vt_003AB4D8)
WIDGET_STUBS(CB3CarouselComponent)
WIDGET_STUBS(CB3CarViewComponent)
WIDGET_STUBS(CB3BackgroundComponent)
WIDGET_STUBS(C_vt_003AB4F8)
WIDGET_STUBS(CB3PostEventComponent)
WIDGET_STUBS(C_vt_003AB508)
WIDGET_STUBS(C_vt_003AB510)
WIDGET_STUBS(C_vt_003AB518)
WIDGET_STUBS(C_vt_003AB520)
WIDGET_STUBS(C_vt_003AB528)
WIDGET_STUBS(CB3GlobeComponent)
WIDGET_STUBS(CB3MessageBoxComponent)
WIDGET_STUBS(CB3ChatDisplayComponent)
WIDGET_STUBS(C_vt_003AB548)
WIDGET_STUBS(C_vt_003AB550)
WIDGET_STUBS(CB3VSelectComponent)
WIDGET_STUBS(CB3BuddyDisplayComponent)
WIDGET_STUBS(C_vt_003AB568)
WIDGET_STUBS(C_vt_003AB570)
WIDGET_STUBS(C_vt_003AB578)
WIDGET_STUBS(C_vt_003AB580)
WIDGET_STUBS(CB3ScrollVSelectComponent)
WIDGET_STUBS(C_vt_003AB590)
WIDGET_STUBS(C_vt_003AB598)
WIDGET_STUBS(C_vt_003AB5A0)
WIDGET_STUBS(CB3OnScreenKeyboardComponent)
WIDGET_STUBS(C_vt_003AB5B0)
WIDGET_STUBS(CB3ConnectionAnimationComponent)
WIDGET_STUBS(C_vt_003AB5C0)
WIDGET_STUBS(C_vt_003AB5C8)
WIDGET_STUBS(CB3PromptsComponent)
WIDGET_STUBS(C_vt_003AB5D8)

void C_vt_003A9AEC::Reset() {}
void C_vt_003A9AEC::ClearFlag() { m_flag = false; }
void C_vt_003A9AEC::Slot2() {}
void C_vt_003A9AEC::Slot3() {}
void C_vt_003A9AEC::Slot4(float dt) {}
void C_vt_003A9AEC::SetItems(void *items, int count) { m_items = items; m_count = count; }

// The game constructs g_widgetMgr from its .CRT$XCU initialiser (0x269510: mov eax,0x54FF30; jmp 0x603A0).
extern "C" __declspec(dllexport) void *HarnessEntry()
{
    return &g_widgetMgr;
}
