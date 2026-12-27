// Screen stand-ins for the small menu-flow state TUs (wave 3, W3A). Include from ONE file per
// harness case and select with the FLOWSCR_* macros. Shaped to the original conventions.
#ifndef HARNESS_FLOWSCREEN_STANDINS_H
#define HARNESS_FLOWSCREEN_STANDINS_H

#include "frontend/flow.h"
#include "common/conv.h"
#include "common/align.h"

static void (*volatile g_fsClob)();
static volatile int g_fsSink[8];

// Globals owned by other TUs, aliased to raw storage (no constructors or vtables).
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

#ifdef FLOWSCR_818F0
// 0x818F0 CB3MyBurnoutRewardsStatsPage::Show: this in EAX (kept in ESI), caller-pop, calls out.
bool CB3MyBurnoutRewardsStatsPage::Show()
{
    g_fsSink[0] = (int)this;
    g_fsClob();
    g_fsSink[1] = (int)this;
    g_fsSink[2] = (int)this + 1;
    return true;
}
#endif

#ifdef FLOWSCR_80290
// 0x80290 CB3MyBurnoutProgressPage::Show: this on the stack, ret 4.
bool CB3MyBurnoutProgressPage::Show()
{
    CONV_STACK_THIS();
    g_fsClob();
    g_fsSink[3] = m_selection;
    return true;
}
#endif

#ifdef FLOWSCR_7EB60
// 0x7EB60 CB3MyBurnoutProfileRenamePage::Show: this on the stack, ret 4.
bool CB3MyBurnoutProfileRenamePage::Show()
{
    CONV_STACK_THIS();
    ALIGN_NEED();       // the game's 0x7EB60/0x7EF80/0x7EE90 are aligned (push ecx pad): 0x68C50 realigns for them
    g_fsClob();
    g_fsSink[4] = (int)this;
    return true;
}
// 0x7EF80 / 0x7EE90: no arguments, caller-pop, call out.
void CB3MyBurnoutProfileRenamePage::OnKeyboardCancel() { ALIGN_NEED(); g_fsClob(); g_fsSink[5] = 1; }
void CB3MyBurnoutProfileRenamePage::OnKeyboardDone() { ALIGN_NEED(); g_fsClob(); g_fsSink[6] = 2; }
#endif

#endif
