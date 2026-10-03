// Harness driver for src/frontend/flow/flow_003.cpp.
#include "frontend/flow.h"
#include "frontend/screens_026.h"
#include "common/conv.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" int __cdecl _purecall() { return 0; }

CRaceObj g_race;
bool g_fe_463D48, g_fe_463D4B;
bool g_fe_463D4D, g_fe_463D4E, g_fe_463D4F, g_fe_463D51;
void *volatile g_escape[] = { &g_fe_463D48, &g_fe_463D4B };

struct CFlowCtx2D;
void FlowPickNext();
void FlowRequestState(CFlowCtx2D *ctx);

extern "C" __declspec(dllexport) void HarnessEntry(CFlowCtx2D *ctx)
{
    FlowPickNext();
    FlowRequestState(ctx);
}
