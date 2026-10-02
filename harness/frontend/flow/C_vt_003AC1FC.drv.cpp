// Harness driver for src/frontend/flow/C_vt_003AC1FC.cpp.
#include "frontend/flow.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" int __cdecl _purecall() { return 0; }

CRaceObj g_race;                        // feLocalPlayer/fe2E1E4 (were g_fe_4D537C/4D5384)

C_vt_003AC1FC g_state1F8;

extern "C" __declspec(dllexport) void HarnessEntry(int msg)
{
    CState *s = &g_state1F8;
    s->OnMessage(msg, 0, 0, 0);
}
