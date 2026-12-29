// Harness driver for src/frontend/flow/resulttitle.cpp.
#include "frontend/flowviews.h"
#include "frontend/raceresults.h"
#include "common/conv.h"
#include "w4a_align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[16];

CB3Game g_game;
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
CFrontEndRequest g_frontEndRequest;
void *volatile g_escape[] = { &g_game, &g_frontEndRequest };

// 0x17310: this=EAX, returns al.
bool CB3Game::IsCrashMode() { g_sink[0] = (int)this; g_clob(); return g_sink[1] != 0; }
// 0x76010: this=ESI.
bool CB3EventFinishedPage::Activate()
{
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[2] = (int)this;
    g_clob();
    g_sink[3] += (int)this;
    return true;
}

CB3EventFinishedState g_state210;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b)
{
    CState *s = &g_state210;
    s->OnMessage(msg, 0, b, 0);
}
