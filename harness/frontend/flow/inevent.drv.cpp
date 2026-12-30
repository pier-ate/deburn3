// Harness driver for src/frontend/flow/inevent.cpp.
#include "frontend/flow.h"
#include "game/racers.h"
#include "audio/soundmgr.h"
#include "input/options.h"
#include "game/savegame.h"
#include "common/conv.h"
#include "common/align.h"
#include "w4a_align.h"
#include "game/input.h"
#include "game/b3game.h"
#include "frontend/raceresults.h"
#include "frontend/online/onlinefe.h"
#include "frontend/screenmgr.h"
#include "gamemodes/offlinemodes.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "vehicle/snapshotbuffer.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" char g_soundMgrStorage[0x6B68];
char g_soundMgrStorage[0x6B68];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[8];

CB3Game g_game;
void *volatile g_escape[] = { &g_game, &g_raceState, &g_options, &g_soundMgrStorage };

// Callees of FlowPauseMenuResult (0x674A0).
// 0x1B57A0 CInput::SetRumblePaused: on=AL, this=EDI.
// esc359: the real body's shape (src/cg1/input/pad.cpp: compare/store at entry, a pad loop with calls)
void CInput::SetRumblePaused(bool on)
{
    if (on != rumblePaused) {
        rumblePaused = on;
        for (int i = 0; i < kNumPads; i++) {
            if (active[i]) {
                g_sink[1] = (int)active[i] + rumblePaused;
                g_clob();
            }
        }
    }
}
// 0x18E050 CRacer::Retire: this=EAX, reason on the stack (ret 4).
void CRacer::Retire(int reason) { CONV_STACK(reason); g_sink[3] = (int)this; g_clob(); g_sink[4] = reason; }
// 0x61E40 CFrontEndRequest::CacheSessionFlags: this=ESI.
void CFrontEndRequest::CacheSessionFlags() { g_clob(); g_sink[5] = m_newTargetGroups[0]; g_sink[6] = m_newTargetGroups[1]; }
// 0x828F0: this=EBX, one stack arg (ret 4). 0x82FC0: this=EAX (ECX read), one stack arg (ret 4).
// esc504: the game body keeps ESI/EDI for its own pointers (push esi/edi, EBX = this never written); two locals
// live across the calls take ESI/EDI here too, so this lands in EBX (the one-local form gave this=ESI).
// esc513: W4A_NEEDS_ALIGNED() (escaping CVec2 + the shared aligned leaf) instead of ALIGN_NEED() gives
// FlowPauseMenuResult 0x674A0 its provider `and esp,-8` frame (145 -> 87); ALIGN_NEED() in both stand-ins did not.
bool CB3MyBurnoutSettingsAudioPage::Prepare(bool x)
{
    W4A_NEEDS_ALIGNED();
    CONV_STACK(x);
    int a = g_sink[1];
    int b = g_sink[2];
    g_clob();
    g_sink[7] = (int)this + x + a;
    g_clob();
    g_sink[0] = (int)this + b;
    g_sink[3] = a + b;
    return true;
}
// esc359: 0x82FC0 reads this after the call (the game keeps EAX's this in EDI); the audit's ECX is a `push ecx` reserve.
// (this read again after the call: 180 -> 174 with the other three; the game's opening current-screen test +
// CFrontEndShared::Reset(EAX) call was neutral (still ESI, 174), not kept)
// esc513: this=ESI here, EAX in the game (it copies EAX to EDI at once): a call-first body, a CVec4 local
// (escaping or not), a local across the calls and W4A_NEEDS_ALIGNED() all kept ESI. Last 15 of 0x674A0.
// esc515: the game's body ends with `mov edi,0x5509AC; call 0xD3AF0` (Refresh, this=EDI), so EDI is written and
// this arrives in EAX (R3: a callee-saved param arrives directly only if the function never writes it).
struct FoThing { int x; };
FoThing g_foThing;
static __declspec(noinline) void FoEdiCallee(FoThing *t) { int v = g_sink[5]; g_clob(); t->x = v; g_clob(); t->x += v; }
bool CB3MyBurnoutSettingsControllerPage::Prepare(bool x)
{
    ALIGN_NEED();
    CONV_STACK(x);
    g_sink[7] = m_mode + x;
    g_clob();
    g_sink[6] = m_mode;
    FoEdiCallee(&g_foThing);
    return true;                        // esc531: the game's 0x82FC0 returns true (mov al,1 at 0x83258)
}
// 0x26C20 CB3OfflineSingleCrashLogic::EndEvent: this=ECX (esc359: the game's opening store `m_stageFinished = 1` with AL busy, this dead after it).
void CB3OfflineSingleCrashLogic::EndEvent() { m_stageFinished = true; g_sink[0] = 1; g_clob(); }
extern "C" char g_sessionStorage[0x200];
char g_sessionStorage[0x200];
CFrontEndRequest g_frontEndRequest;
// 0x85F70: this=EBX, two stack args (ret 8).
bool CB3PausePage::Activate(bool a, bool instant)
{
    CONV_STACK(a);
    CONV_STACK(instant);
    int x = g_sink[1] + 1;
    int y = g_sink[1] + 2;
    g_clob();
    g_sink[2] = x + a;
    g_sink[3] = y + instant;
    g_clob();
    g_sink[4] = x + y;
    g_sink[5] = (int)this;
    g_sink[6] = (int)this + x;
    return true;
}
// 0x20860: this=EDI.
void CGameOptions::ApplySound()
{
    int x = g_sink[0];
    g_sink[5] = sfxVolume + x;
    g_clob();
    g_sink[6] = musicVolume + x;
    g_clob();
    g_sink[7] = djOn + x;
    g_sink[1] = x * 3;
    g_sink[2] = x * 5;
}

CB3GameState g_state030;

// Other SetState callers, as in the game (270 sites, various owners and args: arg stays in EDI).
extern "C" __declspec(dllexport) void OtherCaller1(CStateMachine *sm, int arg)
{
    sm->SetState(kMenuStateMyBurnout, arg);
}
extern "C" __declspec(dllexport) void OtherCaller2(CStateMachine **psm)
{
    psm[1]->SetState(kMenuStateMainMenu, 1);
    psm[2]->SetState(kMenuStateMyBurnoutVideos, 0);
}

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b)
{
    CState *s = &g_state030;
    s->OnMessage(msg, 0, b, 0);
}
