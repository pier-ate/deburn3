// Harness driver for src/hud/timewidget.cpp (the race-time widget's small members).
#include "common/conv.h"
#include "common/pin.h"
#include "hud/timewidget.h"
#include "cg1/twod.h"
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
extern const float g_k388F08;
extern const float g_k3A2928 = 100.0f;      // (q37x: no longer defined in timewidget.cpp)

static void (*volatile g_fp)();
static volatile int g_sink;
const void *volatile g_esc008[4];

// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
static void __fastcall UtfSink008(int a, const char *b) { g_sink = (int)b + a; }
PIN_FUNC(UtfSink008);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_esc008[0] = dst;
    UtfSink008(0, src);
    g_sink = size;
}

// 0x243816 _snprintf (CRT; cdecl, outside LTCG).
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_esc008[1] = buf;
    g_esc008[2] = fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    g_fp();
    return 0;
}
PIN_FUNC(_snprintf);

// CB3HUDComponent's own slots (0x4E1B0, 0x4E2F0), only for the base vtable.
void CB3HUDComponent::UpdateTransition(float t, bool fadeIn, int a, int b) { g_sink = a + b; }
void CB3HUDComponent::StartTransition(bool on, int state, int prevState) { g_sink = state; }

// Stand-ins for globals owned by other TUs (the HUD's static widgets, the views' memory).
// (b7x) the widgets themselves (src/hud/hudmanager.cpp owns them), as plain blocks of the game's sizes
#define WIDGET(type, size, names) class type { char m[size]; }; type names
WIDGET(CB3HUDPos, 84, g_positionWidget0); CB3HUDPos g_positionWidget1;
WIDGET(CB3HUDLapTimer, 84, g_lapWidget0); CB3HUDLapTimer g_lapWidget1;
WIDGET(CB3HUDBoostBar, 1712, g_boostWidget0); CB3HUDBoostBar g_boostWidget1;
WIDGET(CB3HUDScore, 324, g_barWidget0); CB3HUDScore g_barWidget1;
WIDGET(CB3HUDSpeedo, 80, g_speedWidget0); CB3HUDSpeedo g_speedWidget1;
WIDGET(CB3HUDTakedowns, 156, g_awardsWidget0); CB3HUDTakedowns g_awardsWidget1;
WIDGET(CB3HUDCrashStyle, 96, g_crashBreaker0); CB3HUDCrashStyle g_crashBreaker1;
WIDGET(CB3HUDPrimaryMessage, 424, g_strikeWidget0); CB3HUDPrimaryMessage g_strikeWidget1;
WIDGET(CMessageWidget, 312, g_messageWidget0); CMessageWidget g_messageWidget1;
WIDGET(CB3HUDCrashTimer, 52, g_countdownWidget);
WIDGET(CB3HUDTimer, 72, g_timerWidget);
WIDGET(CB3HUDScoreList, 628, g_scoreListWidget);
WIDGET(CB3HUDEscapeDistance, 76, g_distanceWidget);
WIDGET(CBlankWidget, 88, g_blankWidget);
WIDGET(CLetterboxWidget, 60, g_letterbox);
WIDGET(CB3HUDLap, 52, g_buttonWidget);
WIDGET(CB3HUDCrashCombo, 48, g_popupBarWidget);
#define g_positionWidgetHdr0 IN_OBJECT(g_positionWidget0, 0, SHudWidgetHdr *)  // 0x003FD4A0
extern void *g_hudViewMem[2];
void *volatile g_hudEsc008[2] = { &g_positionWidgetHdr0};
CB3HUDManager g_hudObj;
void HudResetSigns() { g_fp(); }                 // 0x4DA90 (src/hud/hudsigns.cpp): no arguments, caller-pop

// 0x1C6660 InitSpriteView: totalSize=ECX, nodeCount=EDX, the rest on the stack (ret 0x10). Unpinned
// LTCG-custom (esc293): the pinned __fastcall sink homes totalSize=ECX, nodeCount=EDX on entry.
static void __fastcall ISVRegs(int totalSize, int nodeCount) { g_sink = totalSize * nodeCount; }
PIN_FUNC(ISVRegs);
void __stdcall InitSpriteView(int nodeCount, int totalSize, CSpriteView *view, int numPools, int layers, void *mem)
{
    CONV_STACK(view);
    CONV_STACK(numPools);
    CONV_STACK(layers);
    CONV_STACK(mem);
    ISVRegs(totalSize, nodeCount);
    g_esc008[3] = view;
    g_sink = numPools + layers + (int)mem;
}

struct SRaceTimeView;
void __stdcall UpdateRaceTimeView(SRaceTimeView *w);
CTimeWidget g_timeWidget;
volatile bool g_timeFlag;
// esc674: 0x51FE0 CTimeWidget::Update is reached only through the vtable. A direct `g_timeWidget.Update(t)` here
// gave it a direct call site, and LTCG then saved EDI at entry instead of around the idiv (26; MATCH in ltcgfull).
static CTimeWidget *volatile g_twp = &g_timeWidget;

extern "C" __declspec(dllexport) void HarnessEntry(float t, UTF16 *dst)
{
    FormatRaceTime(t, dst);             // 0x520E8 from 0x520D0
    g_twp->Update(t);                   // esc674: virtual dispatch, as the game (0x51FE0 has no direct call site)
    UpdateRaceTimeView((SRaceTimeView *)&g_timeWidget);      // 0x521F0 from 0x520D0
    g_hudObj.Construct();               // 0x526C0 from 0x1AA0E0             // 0x51FE0 is only reached through the vtable
    g_timeWidget.Init(0, 1, 1, true, g_timeFlag);    // 0x52FD6 from CB3HUDManager::PrepareNormalComponents
}
