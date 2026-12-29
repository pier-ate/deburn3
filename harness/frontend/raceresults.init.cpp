// Stand-ins for the widget Init callees of b3_frontend_loadscreen (unresolved in the harness link). Each records its
// `this` so the body reads it; the original's callees take `this` in EAX (CB3CarViewComponent in ESI, EventSummary in ECX).
#include "frontend/widgetmgr.h"
#include "frontend/satnav.h"
#include "frontend/carview.h"

extern "C" int g_standinInitSink;
extern "C" { int g_standinInitSink; }

// Each body differs (its own offset): identical bodies get folded by /OPT:ICF, and every call then lands on one symbol.
// Like the real ones, each registers its widget (CFeWidget::Register inlined), so it uses ECX/EDX as the game's do.
#include "frontend/feheap.h"
#define STANDIN_INIT(off) \
    g_standinInitSink = (int)this + off; \
    *(int *)((char *)this + 4) = (int)g_frontEndShared.m_widgets; \
    *(short *)((char *)this + 8) = (short)g_frontEndShared.m_nextLayer; \
    g_frontEndShared.m_nextLayer += 5; \
    g_frontEndShared.m_widgets = (CFeWidget *)this
void CB3BackgroundComponent::Init() { STANDIN_INIT(0x478); }
void CB3SatNavComponent::Init() { STANDIN_INIT(0x070); }
// 0x60c0's Init takes `this` in ESI in the original: it keeps it across its own calls.
void (*g_standinInitCall)();
void *volatile g_standinInitEsc = &g_standinInitCall;
void CB3CarViewComponent::Init() { g_standinInitCall(); STANDIN_INIT(0x0c0); g_standinInitCall(); g_standinInitSink = (int)this; }
void CB3CarouselComponent::Init() { STANDIN_INIT(0x1c0); }
void CB3TabbedDisplayComponent::Init() { STANDIN_INIT(0x520); }
void CB3VSelectComponent::Init() { STANDIN_INIT(0x0c4); }
void CB3ScrollVSelectComponent::Init() { STANDIN_INIT(0x08c); }
void CB3VOptionsSelectComponent::Init() { STANDIN_INIT(0x09c); }
void CB3ConnectionAnimationComponent::Init() { STANDIN_INIT(0xb00); }
// 0x5ad0's Init keeps the standard __thiscall (this=ECX) in the original: its address is taken elsewhere.
void CB3EventSummaryComponent::Init() { STANDIN_INIT(0xad0); }
void (CB3EventSummaryComponent::*volatile g_standinEsInit)() = &CB3EventSummaryComponent::Init;
void CB3CarStatsComponent::Init() { STANDIN_INIT(0x578); }
void CB3PostEventComponent::Init() { STANDIN_INIT(0x620); }
void CB3PromptsComponent::Init() { STANDIN_INIT(0xd80); }
void CB3ControllerRemovedComponent::Init() { STANDIN_INIT(0x4b8); }
