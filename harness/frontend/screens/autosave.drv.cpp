// Harness driver for src/frontend/screens/autosave.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#define SS_R7B
#define SS_GLOBALS
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_PLAY                         // Release's BeginScreenExit jingle (channel=EAX, the rest on the stack)
#include "core/inobject.h"
#include "screen_standins.h"
#include "../flow/w4a_align.h"
#include "frontend/online/boardinput.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "cg1/statemachine.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
void *volatile g_p19Escape[] = { &g_options, &g_frontEndShared.m_strings.m_next, &g_singleHelp, &g_textBank };
// Release's data (the game writes them elsewhere).
#define g_saveFromStart IN_OBJECT(g_game, 0x2d09d, char *)  // 0x004D423D
// esc312: re-escaped g_saveFromStart, g_onlineMenus (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_slot1Escape[] = { &g_timeStep, &g_saveFromStart, &g_onlineMenus };

// Every callee of the original is an aligned (NEED) callee.
void CFrontEndShared::Reset() { ALIGN_NEED(); char *data = (char *)this; data[0] = 0; data[1] = 0; g_ssClob(); }
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ssClob();
    m_style = (char)mode;
}
// 0xCA090 SetHelp: this=EAX, help=EBX, width=XMM0, list and b on the stack.
bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b)
{
    ALIGN_NEED();
    CONV_STACK(list);
    CONV_STACK(b);
    g_ssF[11] = width;
    g_ssSink[2] = (int)this + m_layer;
    int x = g_ssSink[12] + 1;
    int y = g_ssSink[12] + 2;
    g_ssClob();
    g_ssSink[13] = x + (int)list + b;
    g_ssSink[14] = y + (int)help->text;
    g_ssClob();
    g_ssSink[15] = x + y + (int)help;
    return true;
}
void CB3HelpBarComponent::Release() { ALIGN_NEED(); g_ssSink[6] = 2; ((CSsPinned *)this)->Touch(); }
void CB3HelpBarComponent::UpdateFrame(int arg) { g_ssSink[4] = arg; }
void CB3ProfileMessageBoxComponent::Release() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); }
void CB3ProfileMessageBoxComponent::UpdateFrame(int arg) {}
void CB3PromptsComponent::Release() { ALIGN_NEED(); g_ssSink[4] = 1; ((CSsPinned *)this)->Touch(); }
void CB3PromptsComponent::UpdateFrame(int arg) {}
// 0xD0890 Open: this=EBX, flag=CL, four arguments on the stack, ret 0x10.
bool CB3ProfileMessageBoxComponent::Open(bool flag, int a, const unsigned short *text, int b, bool c)
{
    CONV_STACK(a);
    CONV_STACK(text);
    CONV_STACK(b);
    CONV_STACK(c);
    W4A_NEEDS_ALIGNED();
    int p = g_ssSink[8];
    int q = g_ssSink[9];
    m_active = true;
    m_0B = false;
    g_ssSink[1] = (int)flag;
    g_ssClob();
    g_ssSink[2] = a + (int)text + b + c + p + q;
    g_ssClob();
    g_ssSink[10] = p * q + (int)this;
    g_ssSink[11] = p + q;
    g_ssSink[12] = p - q;
    return true;
}
// 0xC9F10 SetHelpOne: this on the stack, text=EAX, b=CL, width=XMM0, ret 4.
void CB3HelpBarComponent::SetHelpOne(const unsigned short *text, bool b, float width)
{
    CONV_STACK_THIS();
    g_ssSink[25] = (int)text;
    g_ssSink[26] = g_ssSink[27] << b;  // b in ECX (game: CL, a bool param)
    g_ssF[5] = width;
    g_ssClob();
}
// 0xD1660 CB3ProfileMessageBoxComponent::GetAnswer: this=EDI, two stack arguments, ret 8, result in EAX (same shape as the sibling units' stand-in).
int CB3ProfileMessageBoxComponent::GetAnswer(int a, bool b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    int w = g_ssSink[20];
    g_ssClob();
    g_ssSink[17] = (int)this;
    g_ssSink[21] = w;
    g_ssClob();
    g_ssSink[19] = (int)this + a;
    g_ssSink[22] = w + 1;
    g_ssSink[23] = w + 2;
    return g_ssSink[18] + b;
}
void StartPreSaveCheck() { g_ssSink[21]++; g_ssClob2(); }

void CB3AutoSavePage::Release() {}
CB3AutoSavePage g_screen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ALIGN_PROVIDER();               // the caller (0x64580) has an `and esp,-8` frame
    g_screen.Activate();            // 0x64894: this=ESI
    ((CScreen *)&g_screen)->Update();   // vtable slot 0(p564: the real body)
}
extern "C" __declspec(dllexport) void HarnessEntry2()
{
    ALIGN_PROVIDER();
    g_screen.Restart();          // 0x6FD8B: this=EAX
}

void EnterAutoSaveState(int state);
volatile int g_stateArg;
extern "C" __declspec(dllexport) void HarnessEntry3()
{
    ALIGN_PROVIDER();
    EnterAutoSaveState(g_stateArg);       // 0x70182: esi = state
}

// OnSaveEvent (0x70400): this=ESI, key=ECX; the save-confirm flow's callees.
CSaveJob g_saveJob;
extern "C" char g_saveFlowStorage[0x100];
char g_saveFlowStorage[0x100];
#pragma comment(linker, "/alternatename:?g_memCardMaster@@3VCStateMachine@@A=_g_saveFlowStorage")
extern "C" char g_saveFlowMasterStorage[0x100];
char g_saveFlowMasterStorage[0x100];
#pragma comment(linker, "/alternatename:?g_memCardSlave@@3VCStateMachine@@A=_g_saveFlowMasterStorage")
void *volatile g_p70400Escape[] = { &g_saveJob, &g_saveDevice, g_saveFlowStorage, g_saveFlowMasterStorage };
// 0x21CE0 CSaveJob::StartSlot: this=EDX, slot=EAX, name and resetProfile on the stack, ret 8.
static void __fastcall SsSinkEdx70(int dummy, int b) { g_ssSink[16] = b + dummy; g_ssClob2(); }
PIN_FUNC(SsSinkEdx70);
void CSaveJob::StartSlot(int slot, const unsigned short *name, int resetProfile)
{
    CONV_STACK(name);
    CONV_STACK(resetProfile);
    g_ssSink[13] = slot;
    SsSinkEdx70(0, (int)this);
    g_ssSink[14] = (int)name + resetProfile;
}
// 0x146E0 CStateMachine::SetState: this and id on the stack, arg=EDI, ret 0xC.
void CStateMachine::SetState(CgsID id, int arg)
{
    CONV_STACK_THIS();
    CONV_STACK(id);
    for (int i = 0; i < 3; i++) {
        g_ssClob();
        g_ssSink[18] += i;
    }
    g_ssSink[17] = arg;
    g_ssClob();
    g_ssSink[17] ^= arg;
}
volatile int g_key70;
extern "C" __declspec(dllexport) void HarnessEntry4()
{
    ALIGN_PROVIDER();               // the caller (0x64580) has an `and esp,-8` frame
    g_screen.OnSaveEvent(g_key70);
}
