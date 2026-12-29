// Harness driver for src/frontend/flow/cheatmenu.cpp.
#include "frontend/flow.h"
#include "common/conv.h"
#include "core/rdataconst.h"
extern const float g_k3A7F34 = 10.0f;

static void (*volatile g_clob)();
static volatile int g_sink[8];

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

CB3Game g_game;
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
void *volatile g_escape[] = { &g_game, &g_frontEndShared };

// 0x63670 CFrontEndShared::Reset: this=EAX, calls out.
void CFrontEndShared::Reset() { char *d = (char *)this; d[0] = 0; d[1] = 0; g_clob(); }

// 0x769F0 CB3InGameCheatPage::Activate: this=EAX, calls out.
bool CB3InGameCheatPage::Activate()
{
    g_sink[0] = (int)this;
    g_clob();
    return true;
}

// 0x774B0 CB3LanguageSelectPage::Activate: this=EBX (kept), calls out.
bool CB3LanguageSelectPage::Activate()
{
    int a = g_sink[3] + 1;              // ESI/EDI hold two locals across the calls
    int b = g_sink[3] + 2;
    g_clob();
    g_sink[4] = a;
    g_sink[5] = b;
    g_clob();
    g_sink[6] = a + b;
    g_sink[1] = (int)this;
    m_chosen = false;
    return true;
}

// 0x778D0 CB3LoadingScreenPage::Activate: this on the stack, ret 4.
bool CB3LoadingScreenPage::Activate()
{
    CONV_STACK_THIS();
    g_clob();
    g_sink[2] = (int)this;
    return true;
}

CB3InGameCheatState g_stateA8;
CB3LanguageSelectState g_state548;
CB3LoadingState g_state18;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_stateA8;
    s->OnMessage(msg, 0, b, c);
    s = &g_state548;
    s->OnMessage(msg, 0, b, c);
    s = &g_state18;
    s->OnMessage(msg, 0, b, c);
}
