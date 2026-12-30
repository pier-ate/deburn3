// Harness driver for src/frontend/widgetmgr.cpp.
#include "frontend/widgetmgr.h"

// CRT stand-in (the harness links /NODEFAULTLIB).
extern "C" int __cdecl _purecall() { return 0; }

// Stand-ins for the widget virtuals (each lives in its own src/frontend/widgets/ TU). The empty ones (0x249B0, 0x20CD0) are in the source (p5x).
#define WIDGET_SLOT0(C)   void C::UpdateFrame(int arg) {}
#define WIDGET_RELEASE(C) void C::Release() {}
#define WIDGET_STUBS(C) WIDGET_SLOT0(C) WIDGET_RELEASE(C)
WIDGET_STUBS(CB3AwardTextComponent)
WIDGET_STUBS(CB3EventSummaryComponent)
WIDGET_STUBS(CB3AftermathComponent)
WIDGET_STUBS(CB3HeadingComponent)
WIDGET_RELEASE(CB3PageTextComponent)
WIDGET_STUBS(CB3PromptBarComponent)
WIDGET_RELEASE(CB3TableComponent)
WIDGET_STUBS(CB3EventFinishedComponent)
WIDGET_SLOT0(CB3ControllerRemovedComponent)
WIDGET_STUBS(CB3HelpBarComponent)
WIDGET_STUBS(CB3VOptionsSelectComponent)
WIDGET_STUBS(CB3SatNavComponent)
WIDGET_RELEASE(CB3PassCodeComponent)
WIDGET_STUBS(CB3CarouselComponent)
WIDGET_STUBS(CB3CarViewComponent)
WIDGET_STUBS(CB3BackgroundComponent)
WIDGET_STUBS(CB3ItemNameComponent)
WIDGET_STUBS(CB3PostEventComponent)
WIDGET_RELEASE(CB3BuddyReadMailComponent)
WIDGET_STUBS(CB3TitleScreenComponent)
WIDGET_STUBS(CB3CreditsComponent)
WIDGET_STUBS(CB3TabbedDisplayComponent)
WIDGET_RELEASE(CB3VListComponent)
WIDGET_STUBS(CB3GlobeComponent)
WIDGET_STUBS(CB3ProfileMessageBoxComponent)
WIDGET_RELEASE(CB3ChatDisplayComponent)
WIDGET_RELEASE(CB3TipComponent)
WIDGET_RELEASE(CB3TextComponent)
WIDGET_STUBS(CB3VSelectComponent)
WIDGET_STUBS(CB3BuddyDisplayComponent)
WIDGET_RELEASE(CB3HSelectComponent)
WIDGET_RELEASE(CB3RewardImageComponent)
WIDGET_STUBS(CB3CarStatsComponent)
WIDGET_RELEASE(CB3MultiplayerWinsComponent)
WIDGET_STUBS(CB3ScrollVSelectComponent)
WIDGET_STUBS(CB3TableSelectComponent)
WIDGET_STUBS(CB3ReplaySymbolComponent)
WIDGET_STUBS(CB3MessageBoxComponent)
WIDGET_STUBS(CB3OnScreenKeyboardComponent)
WIDGET_RELEASE(CB3ImageRowComponent)
WIDGET_STUBS(CB3ConnectionAnimationComponent)
WIDGET_STUBS(CB3LoadingBarComponent)
WIDGET_RELEASE(CB3ProgressComponent)
WIDGET_STUBS(CB3PromptsComponent)
WIDGET_STUBS(CB3ScrollBarComponent)

void CGtCamera::Construct() {}
void CGtCamera::Destruct() { m_active = false; }
bool CGtCamera::Prepare() { return true; }
void CGtCamera::Release() {}
void CGtCamera::Update(float dt) {}
void CGtCamera::SetBehaviours(CGtCameraBehaviourDef *behaviours, int count) { m_behaviours = behaviours; m_numBehaviours = count; }

// The game constructs g_widgetMgr from its .CRT$XCU initialiser (0x269510: mov eax,0x54FF30; jmp 0x603A0).
extern "C" __declspec(dllexport) void *HarnessEntry_widgetmgr()
{
    return &g_widgetMgr;
}
