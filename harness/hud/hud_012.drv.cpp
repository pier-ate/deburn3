// Harness driver for src/hud/hud_012.cpp.
#include "common/conv.h"
#include "common/pin.h"
#include "score/scoremessage.h"
#include "hud/barwidget.h"
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A7F34 = 10.0f;   // 0x003A7F34
#include "cg1/twod.h"
#include "common/align.h"

UTF16 g_minusSign;
CB3HUDManager g_hudManager;
float g_hudGridRight, g_hudGridLeft;
static void (*volatile g_hudFp)();
volatile int g_hudSink;
const void *volatile g_hudEsc[8];
void *volatile g_escTextBank = &g_textBank;     // esc521 test

// esc512: XMM0-7 clobbers at the end of the real IntToWStr cost 0x585B0 185 -> 190 here; esc514's `extern inline`
// IntToWStr (src, a COMDAT: clobber-all) leaves it at 185.
#include "common/leafclob.h"
#include "../../src/cg1/string/string_001.cpp"   // the real WStrFormat (arg4 in EBX)

// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
static void __fastcall UtfSink012(int a, const char *b) { g_hudSink = (int)b + a; }
PIN_FUNC(UtfSink012);
extern inline __declspec(noinline) void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_hudEsc[5] = dst;
    UtfSink012(0, src);
    g_hudSink = size;
    // esc514: a COMDAT (inline, kept out of line) like the game's; replaces esc512's CLOB_XMM_ALL().
}

// 0x243215 sprintf (CRT; cdecl, outside LTCG).
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    g_hudEsc[6] = buf;
    g_hudEsc[7] = fmt;
    g_hudFp();
    buf[0] = 0;
    return g_hudSink;
}
PIN_FUNC(sprintf);

// CB3HUDComponent's own slots (0x4E1B0, 0x4E2F0), only for the base vtable.
void CB3HUDComponent::UpdateTransition(float t, bool fadeIn, int a, int b) { g_hudSink = a + b; }
void CB3HUDComponent::Slot2(bool on, int state, int prevState) { g_hudSink = state; }

// StepBarWidget 0x57040 is the real function now (src/hud/hud_012.cpp); its stand-in callees and globals are in
// hud_012.step.cpp. CB3HUDScore::Update (0x58380) calls it.
CB3HUDScore g_barWidget;

CBarGauge g_barGauge;
CBarEntry g_barEntry;

extern "C" __declspec(dllexport) void HarnessEntry(const int *v, UTF16 *d, const UTF16 *f, const UTF16 **u, float dt)
{
    // 0x5735a: value=EAX, dst/fmt on the stack.
    FormatInt(v, d, f);
    // 0x5798d
    FormatIntUnit(v, d, f, u);
    g_barWidget.Update(dt);             // 0x58380 only through the vtable
    SetBarSlot(1, v[0], &g_barWidget);  // 0x584F0 from 0x54A1F (idx = 1, value)
    ALIGN_PROVIDER();                   // 0x57FA0 (the caller of 0x583B0) has an `and esp,-8` frame
    PlaceBarGauge(&g_barGauge, &g_barWidget);
    ShowBarEntry((const UTF16 *)d, &g_barEntry, &g_barWidget, (int)v[1], dt, v[2] != 0);   // 0x57DFB
}
