// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/resulttitle.cpp.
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
#include "frontend/raceresults.h"
#include "frontend/posteventpage.h"
#include "frontend/online/lobbypage.h"
#include "gamemodes/onlinemodeglobals.h"
#include "gamemodes/offlinemodes.h"
#include "net/netsession.h"
#include "vehicle/snapshotbuffer.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"

extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
CFrontEndRequest g_frontEndRequest;
// esc329: re-escaped g_frontEndShared.m_loading (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_be6cEscape[] = { &g_audioTime, &g_session, &g_frontEndRequest, &g_raceState, &g_localFinishedScore,
                                  &g_onlineStage, &g_frontEndShared.m_screen, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_phase, &g_frontEndShared.m_timer, &g_netSession, &g_frontEndShared.m_loading };

void CB3EventFinishedPage::Release() {}
CB3EventFinishedPage g_screen;

// The mode object at g_session+0x1B8 (CB3StageLogic): storage only, its calls are virtual.
static char g_modeObj[0x20];
static char g_sessionStorage[0x200];

// 0x2B4C0 (float key, int id on the stack, ret 8) and 0x61FC0 (request on the stack, ret 4).
int __stdcall PlaceByFinishTime(float key, int id)
{
    CONV_STACK(key);
    CONV_STACK(id);
    g_ssClob();
    return (int)key + id;
}
void __stdcall OnRaceFinished(const void *request)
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
bool CB3PostEventComponent::PrepareRaceStats() { g_ssSink[3] = (int)this; g_ssClob(); return true; }
// 0xC4170 (this=ESI): holds a 16-aligned object (the game's frame is `and esp,-16`).
static CVec4 *volatile g_be6cAligned;
bool CB3EventFinishedComponent::Prepare()
{
    CVec4 v; v.x = 1.0f;
    g_be6cAligned = &v;
    g_ssClob();
    m_time = 0.0f;
    g_ssClob();
    g_ssSink[4] = (int)m_headingText + (int)this;
    return true;
}

// esc30: the provider frame lives in its own helper so the ALIGN_UNTRUSTED_CALL below is not an aligned edge (esc29).
static __declspec(noinline) void ProviderActivate()
{
    ALIGN_PROVIDER();
    g_screenMgr.m_eventFinished.Activate();         // 0x6731E / 0x6AB1F (mov esi,0x55A0A0)
}
// h17d: LTCG's alignment walk goes from the roots in link order and the first visitor of a provider-capable function
// decides its frame (ltcg-matching.md "esc698"). In the game that is OnMessage 0x672C0, a root that is not aligned:
// ShowResult is reached unaligned and realigns (`and esp,-16`), Activate still gets its aligned entry from the
// second caller. Hence this root before HarnessEntry, and the driver linked first.
extern "C" __declspec(dllexport) void OnMessageActivate()
{
    g_ssSink[9] = g_screenMgr.m_eventFinished.Activate();
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_session = (CStageBase *)g_sessionStorage;
    ((CStageBase *)g_sessionStorage)->mode =(CB3StageLogic *)g_modeObj;
    ProviderActivate();
    ALIGN_UNTRUSTED_CALL(((CScreen *)&g_screen)->Update());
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
void CB3BackgroundComponent::LayPattern()
{
    SS_NEED();
    g_ssClob();
    m_fade += m_fadeTime;
    m_fadeTime = 2.0f;
}
