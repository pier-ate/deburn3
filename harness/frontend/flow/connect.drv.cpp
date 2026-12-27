// Harness driver for src/frontend/flow/connect.cpp.
#define OWN_g_xnetLink            // (b6x) config/inobject_keep.txt
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_xblserver.h"
#include "cg1/xnetlink.h"
#include "net/netsession_min.h"
#include "game/raceobj.h"
#include "common/conv.h"
#include "w4a_align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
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

CB3Game g_game;
void *volatile g_flowEscape[] = { &g_game, &g_inLobbyGame, &g_xnetLink, &g_netSession, &g_screenMgr, &g_menuFlow };

static void (*volatile g_clob)();
static volatile int g_sink[16];

// 0x75DB0: this and titleId on the stack, prompt=EAX, messageId=EBX (ret 8); calls out.
bool CB3ErrorPage::Show(int titleId, int messageId, int prompt)
{
    CONV_STACK(titleId);
    CONV_STACK_THIS();
    int x = g_sink[10], y = g_sink[11];
    g_sink[0] = prompt;
    W4A_NEEDS_ALIGNED();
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

// 0x1B6220: this=ECX (the real one is virtual slot 0 of CXNetLink).
void CXNetLink::Disconnect()
{
    g_sink[5] = (int)this;
    g_clob();
}

CB3OnlineOpenConnectionState g_state610;

void __stdcall FlowState17C_6EC60(int result, CB3OnlineOpenConnectionState *state);
void FlowState17C_ShowEventPrompt(CB3OnlineOpenConnectionState *state);
static __declspec(noinline) void ExtraCallerA(int b)
{
    g_sink[7] = b;
    FlowState17C_ShowEventPrompt(&g_state610);
    g_sink[8] = b + 1;
}
static __declspec(noinline) void ExtraCallerB(int b)
{
    g_sink[9] = b;
    FlowState17C_ShowEventPrompt(&g_state610);
    g_sink[6] = b + 2;
}
void ConnectEventPromptResult(int result);
void FlowState17C_6ECC0(int result, CB3OnlineOpenConnectionState *state);

extern "C" __declspec(dllexport) void HarnessEntry(int sel, int b)
{
    CB3OnlineOpenConnectionState *s = &g_state610;
    switch (sel) {
    case 0: FlowState17C_6EC60(b, s); break;
    case 1: ConnectEventPromptResult(b); break;
    case 2: ExtraCallerA(b); break;
    case 3: ExtraCallerB(b); break;
    case 4: FlowState17C_6ECC0(b, s); break;
    case 5: s->OnMessage(b, 0, sel, b); break;
    }
}
#include "noticechoice.state.cpp"
