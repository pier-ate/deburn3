// Harness driver for src/frontend/flow/flow_019.cpp.
#include "frontend/online/lobbyflow.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "frontend/flowscreens.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "assets/idlist.h"
#include "camera/cartables.h"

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

// Stand-ins for 0x6DE50 ShowLobbyCar's callees.
static void *volatile g_scEsc[4];
bool g_fe_57C3CA, g_fe_5A3759, g_fe_5A375A;
int g_fe_463B20;
int g_fe_463B2C[16];
extern const int g_fe_38DF64[8]; const int g_fe_38DF64[8] = { 0 };
const int g_vehicleCategory[ONL_NUM_VEHICLE_CLASSES] = { 0 };
bool g_vehicleUnlocked[ONL_NUM_VEHICLE_CLASSES];
CIdList g_vehicleList;
// 0xFD660 CNetSession::IsGameOwner: this=ESI (kept), calls out.
bool CNetSession::IsGameOwner() { g_clob(); g_sink[6] = m_numPlayers; g_sink[7] = m_localPlayerId; return m_isHost; }
// 0x29B20 CNetSession::GetHostId: this=EAX.
int CNetSession::GetHostId() { g_sink[5] = (int)this; g_clob(); return g_sink[4]; }
// 0x1B7E70 CNetSession::FindPlayer: this=EDI, id=EBX (the real body).
CNetPlayer *CNetSession::FindPlayer(int id)
{
    if (id == m_localPlayerId)
        return 0;
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] && m_players[i]->id == id)
            return m_players[i];
    return 0;
}
// 0x158A60: cdecl, CgsID on the stack.
int FindCarIndex(CgsID id) { g_sink[2] = (int)id + (int)(id >> 32); g_clob(); return g_sink[3]; }
// 0x157440: this, cls and n on the stack (ret 0xC), returns EDX:EAX.
CgsID CIdList::GetNthOfClass(int cls, int n)
{
    CONV_STACK_THIS();
    CONV_STACK(cls);
    CONV_STACK(n);
    g_sink[4] = cls + n;
    g_clob();
    return ((CgsID)g_sink[5] << 32) | (unsigned)g_sink[6];
}
// 0x717B0: ten stack dwords, ret 0x28.
void __stdcall OpenCarShow(CCarShowView *screen, int shade, CgsID owner, int isTeam, int flag, int one,
                           CgsID car, int colour)
{
    g_scEsc[0] = screen;
    g_sink[1] = shade + isTeam + flag + one + colour + (int)owner + (int)car;
    g_clob();
}

void *volatile g_escape[] = { &g_screenMgrStorage, &g_netSessionStorage, &g_fe_463B70, &g_fe_463B74, g_tourRaceArgs, g_fe_463B2C, &g_fe_57C3CA, &g_fe_5A3759, &g_fe_5A375A };

CLobbyFlowState g_state;
C_vt_003AC144 g_state144;
extern "C" __declspec(dllexport) void HarnessEntry(int result)
{
    g_state.ApplyResult(result);
    LobbyFlowStartGame(result);
    g_state.JoinResult(result);
    g_state.ApplyHostResult(result);
    g_state.ShowLobbyCar();
    g_state144.OnMessage(result, 0, result + 1, result + 2);
}
