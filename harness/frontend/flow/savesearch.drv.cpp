// Harness driver for src/frontend/flow/savesearch.cpp.
#include "frontend/flow.h"
#include "frontend/flowscreens.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "common/conv.h"
#include "w4a_align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" char g_saveFlowStorage[0x18];
char g_saveFlowStorage[0x18];
#pragma comment(linker, "/alternatename:?g_memCardMaster@@3VCStateMachine@@A=_g_saveFlowStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[8];

// 0x70BF0: this=ESI (kept across calls), no stack arguments.
bool CB3BootMemoryCardPage::Show()
{
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[1] = m_message;
    g_clob();
    g_sink[2] = m_answer;
    return true;
}
// 0x70E60: this=ECX, id on the stack, ret 4.
void CB3BootMemoryCardPage::Notify(int id)
{
    CONV_STACK(id);
    W4A_NEEDS_ALIGNED();
    g_sink[3] = (int)this;
    g_clob();
    g_sink[4] = id;
}
// 0x70ED0: this on the stack, ret 4.
void CB3BootMemoryCardPage::Start()
{
    CONV_STACK_THIS();
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[5] = m_message;
}
// 0x189C0: no arguments.
void ResetSaveFlows() { g_clob(); g_sink[6] = 1; g_clob(); }

CB3BootMemoryCardState g_state4F0;
CB3BootMemoryCardPage *volatile g_otherPopup;      // a second `this`, so the stand-ins keep it as a parameter

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state4F0;
    s->OnMessage(msg, 0, b, c);
    CB3BootMemoryCardPage *p = g_otherPopup;
    p->Show();
    p->Notify(b);
    p->Start();
}
