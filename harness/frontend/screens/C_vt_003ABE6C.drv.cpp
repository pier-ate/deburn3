// Harness driver for src/frontend/screens/C_vt_003ABE6C.cpp.
// HARNESS-ORDER: drv-first
#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_PLAY
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "screen_standins.h"
#include "core/vec4.h"
#include "p23_standins.h"
#include "frontend/loadscreen.h"
#include "frontend/screens_026.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "gamemodes/modec.h"
#include "gamemodes/modes007.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"

volatile float g_timeNow;
float g_audioTime;
CSnapSession *g_session;
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
CFrontEndRequest g_frontEndRequest;
CRaceState g_raceState;
SBlock200 g_block73B8A0;
float g_73B8AC;
bool g_fe_463D4D, g_fe_463D51, g_fe_5A3759;
// esc329: re-escaped g_feFlag_55927D (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_be6cEscape[] = { &g_audioTime, &g_session, &g_frontEndRequest, &g_raceState, &g_block73B8A0,
                                  &g_fe_463D4D, &g_fe_463D51, &g_fe_5A3759, &g_feCurrentScreen, &g_feFlag_55927F, &g_feScreenPhase, &g_feScreenTimer, &g_netSession, &g_feFlag_55927D };

void C_vt_003ABE6C::Slot1() {}
C_vt_003ABE6C g_screen;

// The mode object at g_session+0x1B8: only slot 37 (+0x94) is called here.
#define MODE_SLOT(n) void CModeIface::Slot##n() { g_ssClob(); }
MODE_SLOT(00) MODE_SLOT(01) MODE_SLOT(02) MODE_SLOT(03) MODE_SLOT(04) MODE_SLOT(05) MODE_SLOT(06)
MODE_SLOT(07) MODE_SLOT(08) MODE_SLOT(09) MODE_SLOT(10) MODE_SLOT(11) MODE_SLOT(12) MODE_SLOT(13)
MODE_SLOT(14) MODE_SLOT(15) MODE_SLOT(16) MODE_SLOT(17) MODE_SLOT(18) MODE_SLOT(19) MODE_SLOT(20)
MODE_SLOT(21) MODE_SLOT(22) MODE_SLOT(23) MODE_SLOT(24) MODE_SLOT(25) MODE_SLOT(26) MODE_SLOT(27)
MODE_SLOT(28) MODE_SLOT(30) MODE_SLOT(31) MODE_SLOT(32) MODE_SLOT(33) MODE_SLOT(34) MODE_SLOT(35)
MODE_SLOT(36)
void CModeIface::OnSlot29(CRacer *) { g_ssClob(); }
int CModeIface::Slot37() { g_ssClob(); return g_ssSink[0]; }
// Slots 38+ were added to CModeIface by p43_hot (2ab2942); this driver instantiates the vtable, so define them.
MODE_SLOT(38) MODE_SLOT(39) MODE_SLOT(40) MODE_SLOT(41) MODE_SLOT(42) MODE_SLOT(43) MODE_SLOT(44)
MODE_SLOT(45) MODE_SLOT(46) MODE_SLOT(47) MODE_SLOT(48) MODE_SLOT(49) MODE_SLOT(50b) MODE_SLOT(51b)
MODE_SLOT(52) MODE_SLOT(53) MODE_SLOT(54) MODE_SLOT(55) MODE_SLOT(56) MODE_SLOT(57) MODE_SLOT(58)
void CModeIface::Slot59(int) { g_ssClob(); }
static CModeIface g_modeObj;
static char g_sessionStorage[0x200];

// 0x2B4C0 (float key, int id on the stack, ret 8) and 0x61FC0 (request on the stack, ret 4).
int __stdcall Func_2B4C0(float key, int id)
{
    CONV_STACK(key);
    CONV_STACK(id);
    g_ssClob();
    return (int)key + id;
}
void __stdcall Func_61FC0(const void *request)
{
    CONV_STACK(request);
    g_ssClob();
    g_ssSink[1] = (int)request;
}
// 0xC8F10 FeTitleSetStyle (both on the stack, ret 8, returns true).
bool __stdcall FeTitleSetStyle(CB3HeadingComponent *widget, int style)
{
    CONV_STACK(widget);
    CONV_STACK(style);
    SS_NEED();
    g_ssClob();
    g_ssSink[2] = style + (int)widget;
    return true;
}
// 0xE5390 (this=EAX): calls out.
bool CB3PostEventComponent::Func_E5390() { g_ssSink[3] = (int)this; g_ssClob(); return true; }
// 0xC4170 (this=ESI): holds a 16-aligned object (the game's frame is `and esp,-16`).
static CVec4 *volatile g_be6cAligned;
bool C_vt_003AB4B0::Func_C4170()
{
    CVec4 v; v.x = 1.0f;
    g_be6cAligned = &v;
    g_ssClob();
    m_time = 0.0f;
    g_ssClob();
    g_ssSink[4] = (int)m_spriteA + (int)this;
    return true;
}

// esc30: the provider frame lives in its own helper so the ALIGN_UNTRUSTED_CALL below is not an aligned edge (esc29).
static __declspec(noinline) void ProviderActivate()
{
    ALIGN_PROVIDER();
    g_screenMgr.m_s0D10.Activate();         // 0x6731E / 0x6AB1F (mov esi,0x55A0A0)
}
// h17d: LTCG's alignment walk goes from the roots in link order and the first visitor of a provider-capable function
// decides its frame (ltcg-matching.md "esc698"). In the game that is OnMessage 0x672C0, a root that is not aligned:
// Func_76110 is reached unaligned and realigns (`and esp,-16`), Activate still gets its aligned entry from the
// second caller. Hence this root before HarnessEntry, and the driver linked first.
extern "C" __declspec(dllexport) void OnMessageActivate()
{
    g_ssSink[9] = g_screenMgr.m_s0D10.Activate();
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_session = (CSnapSession *)g_sessionStorage;
    *(CModeIface **)(g_sessionStorage + 0x1B8) = &g_modeObj;
    ProviderActivate();
    ALIGN_UNTRUSTED_CALL(((CScreen *)&g_screen)->Slot0());
}

// 0xB9C30 (this=ESI, mode on the stack, ret 4) and 0xBA100 (this=ESI): Start holds a 16-aligned object.
void CB3BackgroundComponent::Start(int mode)
{
    CONV_STACK(mode);
    CVec4 v; v.x = 2.0f;
    g_be6cAligned = &v;
    g_ssClob();
    m_style = (char)mode;
    m_fade = 1.0f;
}
void CB3BackgroundComponent::Update()
{
    SS_NEED();
    g_ssClob();
    m_fade += m_fadeTime;
    m_fadeTime = 2.0f;
}
