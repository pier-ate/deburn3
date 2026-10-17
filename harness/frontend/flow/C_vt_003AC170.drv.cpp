// Harness driver for src/frontend/flow/C_vt_003AC170.cpp.
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_C_vt_003ABE34.h"
#include "frontend/online/screens_xblserver.h"
#include "net/netsession_min.h"
#include "game/raceobj.h"
#include "common/conv.h"
#include "w4a_align.h"
#include "frontend/online/screens_C_vt_003AC08C.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
extern "C" char g_xnetLinkStorage[0x100];
char g_xnetLinkStorage[0x100];
#pragma comment(linker, "/alternatename:?g_xnetLink@@3VCXNetLink@@A=_g_xnetLinkStorage")
extern "C" int __cdecl _purecall() { return 0; }

CRaceObj g_race;
bool g_fe_57BD1C;
void *volatile g_flowEscape[] = { &g_race, &g_fe_57BD1C, &g_xnetLink, &g_netSession, &g_screenMgr, &g_menuFlow };

static void (*volatile g_clob)();
static volatile int g_sink[16];

// 0x75DB0: this and titleId on the stack, prompt=EAX, messageId=EBX (ret 8); calls out.
bool C_vt_003ABDE4::Show(int titleId, int messageId, int prompt)
{
    CONV_STACK(titleId);
    CONV_STACK_THIS();
    int x = g_sink[10], y = g_sink[11];
    g_sink[0] = prompt;
    g_clob();
    g_sink[1] = messageId;
    g_sink[13] = x;
    g_sink[14] = y;
    g_clob();
    g_sink[2] = messageId;
    g_sink[12] = x;
    g_sink[15] = y;
    g_clob();
    g_sink[3] = x;
    g_sink[4] = y;
    return true;
}

// 0xFE760: kind=EAX; clobbers only EAX.
int LobbyEventTextId(int kind) { return kind * 7 + 0x70; }

// 0xFE7D0: code=EAX, this on the stack (ret 4).
int CNetSession::ErrorTextId(int code)
{
    CONV_STACK_THIS();
    return code * 3 + 0x40e;
}

// 0xFC9F0: this=EDI (kept), calls out.
void CNetSession::Func_FC9F0()
{
    char *p = (char *)this;
    g_clob();
    for (int i = 0; i < 4; i++) {
        g_clob();
        g_sink[3] += p[i];
    }
    g_sink[4] = p[5];
}

// 0x95F10: this=EAX, calls out.
bool COnlineScreen3ABE44::Activate()
{
    g_sink[5] = (int)this;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}

// 0xB3020: this=ESI (kept), calls out.
bool COnlineScreen3ABE34::Activate()
{
    g_clob();
    g_sink[6] = m_390;
    g_clob();
    g_sink[7] = m_390 + 1;
    return true;
}

// 0xA52F0 / 0xA4900: everything on the stack.
bool __stdcall OnlineTermsShow(C_vt_003AC0C0 *screen, const char *name, const char *tag, bool flag)
{
    CONV_STACK(screen);
    CONV_STACK(name);
    CONV_STACK(tag);
    CONV_STACK(flag);
    W4A_NEEDS_ALIGNED();
    g_sink[8] = (int)screen + (int)name + (int)tag + flag;
    g_clob();
    return true;
}
// 0xB4770: screen on the stack, ret 4; calls out.
bool __stdcall FeStatsScreenStart(void *screen)
{
    CONV_STACK(screen);
    W4A_NEEDS_ALIGNED();
    g_sink[10] = (int)screen;
    g_clob();
    return true;
}
bool COnlineScreen3AC08C::Activate(int a, bool b)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    W4A_NEEDS_ALIGNED();    // esc158: 0xA4900 is aligned in the game (alignscan); keeps Mode6's EDI save at entry
    g_sink[9] = (int)this + a + b;
    g_clob();
    return true;
}

void FlowState170_Mode0(int result, C_vt_003AC170 *state);
void __stdcall FlowState170_Mode1(int result, C_vt_003AC170 *state);
void FlowState170_Mode2(int result, C_vt_003AC170 *state);
void FlowState170_Mode3(int result, C_vt_003AC170 *state);
void FlowState170_Mode4(int result);
void FlowState170_Mode5(int result);
void FlowState170_Mode6(int result, C_vt_003AC170 *state);
void FlowState170_Mode7(int result);

void COnlineScreen3ABE44::Slot0() {}
void COnlineScreen3ABE44::Slot1() {}
void COnlineScreen3ABE34::Slot0() {}
void COnlineScreen3ABE34::Slot1() {}

// 0x96120: this=EBX (kept), calls out, aligned frame.
bool COnlineScreen3ABE44::Activate2()
{
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[12] = (int)this;
    volatile int *p = &g_sink[13];
    for (int n = g_sink[14]; n; n--, p++) {
        g_clob();
        *p = n;
    }
    g_sink[15] = (int)this;
    g_sink[1] = (int)this;      // p590: `this + 1` wrote EBX, so the stand-in took this in EAX
    return true;
}
char g_fe_55FC44;
C_vt_003AC170 g_state630;
static CState *volatile g_stateP = &g_state630;

extern "C" __declspec(dllexport) void HarnessEntry(int sel, int b)
{
    C_vt_003AC170 *s = &g_state630;
    switch (sel) {
    case 8: g_stateP->OnMessage(b, 0, g_sink[0], g_sink[1]); break;
    case 0: FlowState170_Mode0(b, s); break;
    case 1: FlowState170_Mode1(b, s); break;
    case 2: FlowState170_Mode2(b, s); break;
    case 3: FlowState170_Mode3(b, s); break;
    case 4: FlowState170_Mode4(b); break;
    case 5: FlowState170_Mode5(b); break;
    case 6: FlowState170_Mode6(b, s); break;
    case 7: FlowState170_Mode7(b); break;
    }
}
// SetState/FindState stand-ins shared with flow_013.
#include "flow_013.state.cpp"
