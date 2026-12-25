// Harness driver for src/frontend/screens/C_vt_003ABEDC.cpp (0x72810 Slot0).
#define SS_GLOBALS
#define SS_R7B
#define SS_PLAY
#define SS_POLL
#define SS_CA090
#define SS_CA090_HELPEBX                // esc142: keeps SetHelp's this=EAX, help=EBX
#define SS_PROMPTTEXTS
#include "core/inobject.h"
#include "screen_standins.h"
#include "frontend/p17_fe.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/loadscreen.h"
#include "core/textbank.h"

CPromptButtons g_promptButtons[16];
int            g_buttonTextIds[10];
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
void *volatile g_edcEsc[] = { &g_fe_46889C, &g_textBank };   // esc284: g_promptButtons unescaped (game W0 A0)

// 0xCCC90 (this=ECX).
void C_vt_003AB5A0::Func_CCC90() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); g_ssSink[5] = 1; }
// 0xCAD90 CB3HelpBarComponent::Release (this=ECX, calls out).
void CB3HelpBarComponent::Release() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); g_ssSink[6] = 1; }
// 0x63A80 FeStartScreenForward: fade=EAX, result=ECX, flag=DL; calls out.
void FeStartScreenForward(CFeFade *fade, int result, bool flag)
{
    g_ssSink[22] = (int)fade;
    g_ssSink[23] = result;
    g_ssSink[24] = flag;
    g_ssClob();
}
// 0x17810 MenuBack: this=EDX.
static void __fastcall MenuSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
bool CInput::MenuBack(char player) { ALIGN_NEED(); g_ssSink[16] = player; MenuSink(6, (int)this); return g_ssSink[17] != 0; }

void C_vt_003ABEDC::Slot1() { g_ssClob(); }
C_vt_003ABEDC g_screen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    // esc394: a real virtual call (the game reaches Slot0 only through the vtable), so Slot0 is not
    // entered aligned from HarnessEntry and keeps its own `and esp,-8` frame for SetHelp (R7).
    CScreen *volatile s = &g_screen;
    s->Slot0();
}
