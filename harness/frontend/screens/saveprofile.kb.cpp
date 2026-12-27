// Stand-ins for CB3MyBurnoutProfileSavePage::Slot0 (0x7F1E0) beyond saveprofile.menu.cpp: the save-flow helpers and
// widget calls it makes.
#include "frontend/online/lobbypage.h"
#include "frontend/onscreenkeyboard.h"
#include "frontend/loadscreen.h"
#include "game/raceobj.h"
#include "cg1/savedevice.h"
#include "audio/sfxplayer.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_kbClob)();
static volatile int g_kbSink[40];

// 0xD0120: this=ECX, value=EAX; calls out.
void CB3OnScreenKeyboardComponent::SetAllowableCharacters(int value) { g_kbSink[10] = value; g_kbSink[11] = (int)this; g_kbClob(); }
// 0x141480 CSfxPlayer::Func_141480 (this=EAX).
void CSfxPlayer::Func_141480() { g_kbSink[29] = (int)this; g_kbClob(); }
// 0x18AC0 CheckSaveFlow: no arguments, calls out.
void CheckSaveFlow() { g_kbSink[30]++; g_kbClob(); }
// 0x1B44F0 CSaveDevice::SelectUnit: this=ECX, index=EAX; calls out.
void CSaveDevice::SelectUnit(int index) { g_kbSink[31] = index; g_kbSink[32] = (int)this; g_kbClob(); }
// 0x63B00 FeStartScreenBack: fade=EAX, result=ECX, flag=DL; calls out.
void FeStartScreenBack(CFeFade *fade, int result, bool flag)
{
    g_kbSink[33] = (int)fade;
    g_kbSink[34] = result;
    g_kbSink[35] = flag;
    g_kbClob();
}
// 0x63A80 FeStartScreenForward: fade=EAX, result=ECX, flag=DL; calls out.
void FeStartScreenForward(CFeFade *fade, int result, bool flag)
{
    g_kbSink[36] = (int)fade;
    g_kbSink[37] = result;
    g_kbSink[38] = flag;
    g_kbClob();
}
// 0xD0860 CB3ProfileMessageBoxComponent::Func_D0860: this=EBX, textId=EDX, four arguments on the stack, ret 0x10.
// esc420: the game's real body (a wrapper that forwards this=EBX to Func_D0890 with the text looked up);
// the opaque stand-in had this=EAX/textId=ECX.
static void __fastcall D0860Regs(int a, int b) { g_kbSink[39] = a + b; }
PIN_FUNC(D0860Regs);
void CB3ProfileMessageBoxComponent::Func_D0860(int textId, int a, int b, bool flag, bool c)
{
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(flag);
    CONV_STACK(c);
    D0860Regs(0, textId);                    // t10: textId = EDX (second argument of a pinned __fastcall), the game's
    Func_D0890(flag, a, g_textBank->strings[textId], b, c);
}
