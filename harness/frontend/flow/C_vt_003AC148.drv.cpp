// Harness driver for src/frontend/flow/C_vt_003AC148.cpp.
#include "frontend/flow.h"
#include "game/racers.h"
#include "audio/soundmgr.h"
#include "input/options.h"
#include "game/savegame.h"
#include "common/conv.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" char g_soundMgrStorage[0x6B68];
char g_soundMgrStorage[0x6B68];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[8];

CRaceObj g_race;
CRaceState g_raceState;
SGameOptions g_options;
void *volatile g_escape[] = { &g_race, &g_raceState, &g_options, &g_soundMgrStorage };

// 0x674A0 (not decompiled): self=EAX, code=ECX (read first).
void FlowOptionsResult(C_vt_003AC148 *self, int code)
{
    g_sink[1] = (int)self;
    g_sink[0] = code;
    g_clob();
}
// 0x85F70: this=EBX, two stack args (ret 8).
void C_vt_003ABEEC::Activate(bool a, bool instant)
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
}
// 0x20860: this=EDI.
void CGameOptions::ApplySound()
{
    int x = g_sink[0];
    g_sink[5] = musicVolume + x;
    g_clob();
    g_sink[6] = sfxVolume + x;
    g_clob();
    g_sink[7] = stereo + x;
    g_sink[1] = x * 3;
    g_sink[2] = x * 5;
}

C_vt_003AC148 g_state030;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b)
{
    CState *s = &g_state030;
    s->OnMessage(msg, 0, b, 0);
}
