// Harness driver for src/hud/hud_008.cpp (the race-time widget's small members).
#include "common/conv.h"
#include "common/pin.h"
#include "hud/timewidget.h"
#include "cg1/twod.h"
#include "core/rdataconst.h"
extern const float g_k388E90 = 112.0f;
extern const float g_k388F08 = 22.0f;
extern const float g_k3A2928 = 100.0f;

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
void CB3HUDComponent::Slot2(bool on, int state, int prevState) { g_sink = state; }

// Stand-ins for globals owned by other TUs (the HUD's static widgets, the views' memory).
SHudWidgetHdr g_hudWidget3FD4A0;
SHudWidgetHdr g_hudWidget3FD4F8;
SHudWidgetHdr g_hudWidget3FD550;
SHudWidgetHdr g_hudWidget3FDC00;
SHudWidgetHdr g_hudWidget3FDD48;
SHudWidgetHdr g_hudWidget3FDD98;
SHudWidgetHdr g_hudWidget3FDE70;
SHudWidgetHdr g_hudWidget3FDF10;
SHudWidgetHdr g_hudWidget3FDF70;
SHudWidgetHdr g_hudWidget3FDFA8;
SHudWidgetHdr g_hudWidget3FDFF0;
SHudWidgetHdr g_hudWidget3FE268;
SHudWidgetHdr g_hudWidget3FE410;
SHudWidgetHdr g_hudWidget3FE460;
SHudWidgetHdr g_hudWidget3FE4B8;
SHudWidgetHdr g_hudWidget3FE5F0;
SHudWidgetHdr g_hudWidget3FE648;
SHudWidgetHdr g_hudWidget3FE6A0;
SHudWidgetHdr g_hudWidget3FED50;
SHudWidgetHdr g_hudWidget3FEE98;
SHudWidgetHdr g_hudWidget3FEEE8;
SHudWidgetHdr g_hudWidget3FEF88;
SHudWidgetHdr g_hudWidget3FEFE8;
SHudWidgetHdr g_hudWidget3FF190;
SHudWidgetHdr g_hudWidget3FF2C8;
SHudWidgetHdr g_hudWidget3FF338;
SHudWidgetHdr g_hudWidget3FF304;
void *g_hudViewMem[2];
void *volatile g_hudEsc008[2] = { &g_hudWidget3FD4A0};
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
