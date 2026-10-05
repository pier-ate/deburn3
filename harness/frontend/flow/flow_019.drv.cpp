// Harness driver for src/frontend/flow/flow_019.cpp.
#include "frontend/online/lobbyflow.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[8];

CgsID g_tourEvent, g_tourTrack;
int   g_fe_463B00;
int   g_fe_463B70, g_fe_463B74;
int   g_tourRaceArgs[4];

// 0x9C360: this and four ints on the stack (ret 0x14); holds an 8-aligned object in the original.
void COnlineScreen3ABE7C::Func_9C360(int a, int b, int c, int d)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    CONV_STACK(d);
    ALIGN_NEED();
    g_sink[2] = (int)this + a + b + c + d;
    g_clob();
}
// 0x9E880: this in ESI.
void COnlineScreen3ABE7C::Func_9E880()
{
    ALIGN_NEED();
    g_sink[3] = (int)this;
    g_clob();
    g_sink[4] = (int)this;
    g_sink[5] = *(int *)((char *)this + 4);
}
// 0x9EA00: this=EAX.
void COnlineScreen3ABE7C::HideDialog()
{
    ALIGN_NEED();
    g_sink[6] = (int)this;
    g_clob();
}

// 0x1BC710 / 0x1BC640: this=ECX, out on the stack (ret 4); fill the record.
void CLobbyClient::GetGameInfo(SLobbyGameInfo *out)
{
    CONV_STACK(out);
    out->m_name = (const char *)this;
    out->m_trackLo = 1;
    g_clob();
}
int CLobbyClient::GetGameParams(SLobbyGameParams *out)
{
    CONV_STACK(out);
    out->m_userId = (int)this;
    __asm { xor ecx, ecx
            xor edx, edx }
    return 0;
}
typedef void (CLobbyClient::*PFN_GetInfo)(SLobbyGameInfo *);
typedef int (CLobbyClient::*PFN_GetParams)(SLobbyGameParams *);
PIN_METHOD(CLobbyClient, GetGameInfo, PFN_GetInfo);
PIN_METHOD(CLobbyClient, GetGameParams, PFN_GetParams);
// 0x9EA20: this=EAX, arg on the stack (ret 4).
void COnlineScreen3ABF34::Open(int arg)
{
    CONV_STACK(arg);
    g_sink[0] = (int)this;
    g_clob();
    g_sink[1] = arg;
}
void COnlineScreen3ABF34::Slot0() {}
void COnlineScreen3ABF34::Slot1() {}

#include "flow_013.state.cpp"

void *volatile g_escape[] = { &g_screenMgrStorage, &g_netSessionStorage, &g_fe_463B70, &g_fe_463B74, g_tourRaceArgs };

CLobbyFlowState g_state;
C_vt_003AC144 g_state144;
extern "C" __declspec(dllexport) void HarnessEntry(int result)
{
    g_state.ApplyResult(result);
    LobbyFlowStartGame(result);
    g_state.JoinResult(result);
    g_state.ApplyHostResult(result);
    g_state144.OnMessage(result, 0, result + 1, result + 2);
}
