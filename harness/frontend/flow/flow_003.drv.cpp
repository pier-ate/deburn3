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

#include "frontend/flowscreens.h"
#include "frontend/loadscreen.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "core/vec4.h"
#include "common/align.h"
bool g_fe_463CE5, g_fe_463D50, g_fe_463CE9, g_fe_463CE8, g_fe_464015, g_fe_4A1D44;
int g_fe_463C98;
bool g_vehicleUnlocked[ONL_NUM_VEHICLE_CLASSES];
bool g_profileCopyB[0x58 * 4 + 2];
char g_raceSetupPlayer;
SProfileRecord *g_profile;
CFrontEndRequest g_frontEndRequest;
CEventRequest g_eventRequest;
static void (*volatile g_clob)();
static void *volatile g_sink;
// 0x1BE60 ApplyProfile (record=EAX).
void ApplyProfile(SProfileRecord *record) { g_sink = record; g_clob(); }
// 0x5E8C0 CEventRequest::Start (this=EAX).
void CEventRequest::Start() { g_sink = this; g_clob(); }
// 0x64BD0 / 0x655A0 / 0x65BF0: the step machines (stack argument, ret 4; each realigns to 16).
void __stdcall FlowStepA(C_vt_003AC15C *s) { CONV_STACK(s); ALIGN_NEED(); CVec4 v; g_sink = &v; g_sink = s; g_clob(); }
void __stdcall FlowStepB(C_vt_003AC15C *s) { CONV_STACK(s); ALIGN_NEED(); CVec4 v; g_sink = &v; g_sink = s; g_clob(); g_sink = (void *)1; }
void __stdcall FlowStepC(C_vt_003AC15C *s) { CONV_STACK(s); ALIGN_NEED(); CVec4 v; g_sink = &v; g_sink = s; g_clob(); g_sink = (void *)2; }
C_vt_003AC15C g_state260;
void *volatile g_flowEscape[] = { &g_fe_463CE5, &g_fe_463D50, &g_fe_463CE9, &g_fe_463CE8, &g_fe_464015, &g_fe_4A1D44, &g_fe_463C98, &g_vehicleUnlocked, &g_profileCopyB, &g_frontEndRequest };

struct CFlowCtx2D { char pad00[0x2D]; bool m_2d; int m_2dPad; int m_2dPad2; };
void FlowPickNext();
void FlowRequestState(CFlowCtx2D *ctx);

extern "C" __declspec(dllexport) void HarnessEntry(CFlowCtx2D *ctx)
{
    FlowPickNext();
    FlowRequestState(ctx);
    CState *st = &g_state260;
    st->OnMessage((int)ctx->m_2dPad, 0, (int)ctx->m_2dPad2, 0);
}
