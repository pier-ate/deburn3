// Harness driver for src/frontend/flow/pausewait.cpp.
#include "frontend/flow.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" int __cdecl _purecall() { return 0; }

CB3Game g_game;                        // feLocalPlayer/resumeRequest (were g_fe_4D537C/4D5384)

CB3EventState g_state1F8;

extern "C" __declspec(dllexport) void HarnessEntry(int msg)
{
    CState *s = &g_state1F8;
    s->OnMessage(msg, 0, 0, 0);
}
