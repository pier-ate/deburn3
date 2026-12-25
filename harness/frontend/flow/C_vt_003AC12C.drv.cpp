// Harness driver for src/frontend/flow/C_vt_003AC12C.cpp.
#include "frontend/flow.h"
#include "frontend/online/onlinefe.h"
#include "audio/soundmgr.h"
#include "common/conv.h"
#include "common/pin.h"
#include "game/gameobj.h"
#include "game/savegame.h"
#include "core/textbank.h"
#include "net/netvoice.h"
#include "vehicle/netsnapshot.h"
#include "app/racetask.h"
#include "frontend/online/screens_C_vt_003ABF34.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

CB3Game g_game;
float    g_timeStep;
bool     g_fe_5A375A;
float    g_audioTime;
volatile float g_timeNow;
void *volatile g_escState[] = { &g_game, &g_fe_5A375A, &g_audioTime, g_screenMgrStorage };

static void (*volatile g_clob)();
static volatile int g_sink[8];

CTextBank *g_textBank;
SProfileRecord *g_profile;
CPad *g_racePad;
CPad *g_racePad2;
extern int g_gameMode;
signed char g_onlineActivePlayer;
CNetComms g_netComms;
void *volatile g_escB40[] = { &g_racePad, &g_racePad2, &g_gameMode, &g_onlineActivePlayer, &g_profile, &g_textBank, &g_netComms };
// 0x15530: this=EAX, name=ECX; clobbers like a call.
void CViewSlot::SetName(const UTF16 *name) { g_sink[0] = (int)this; g_sink[2] = (int)name; g_clob(); }
// EA's voice module (non-LTCG, cdecl; pointer arguments escape).
extern "C" int VoipControl(VoipRefT *v, int c, int val) { g_escB40[0] = v; g_sink[3] = c + val; g_clob(); return g_sink[4]; }
PIN_FUNC(VoipControl);
// 0x77DC0: the screen manager on the stack (ret 4).
bool __stdcall Func_77DC0(CScreenMgr *mgr) { CONV_STACK(mgr); g_sink[1] = (int)mgr; g_clob(); return true; }

C_vt_003AC12C g_state0C0;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state0C0;
    s->OnMessage(msg, 0, b, c);
}
