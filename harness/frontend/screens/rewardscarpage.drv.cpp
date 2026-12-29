// Harness driver for src/frontend/screens/rewardscarpage.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_PLAY
#include "core/inobject.h"
#include "screen_standins.h"
#include "frontend/carpictures.h"
#include "frontend/helpbar.h"
#include "camera/cartables.h"
#include "frontend/carousel.h"
#include "frontend/carview.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
const int g_carEarnedTextIds[NUM_CARS] = { 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
    32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60,
    61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77 };
void *volatile g_p19Escape[] = { &g_carousel, &g_singleHelp, &g_textBank };

// 0xBEA70: this=ECX, slot=EAX, returns EDX:EAX.
unsigned __int64 CB3CarouselComponent::SlotCar(int slot)
{
    ALIGN_NEED();
    g_ssSink[0] = slot;
    g_ssSink[5] <<= (int)this;
    g_ssClob();
    return ((unsigned __int64)g_ssSink[1] << 32) | (unsigned)g_ssSink[6];
}
// 0x158A60: cdecl, CgsID on the stack.
int FindCarIndex(CgsID id) { ALIGN_NEED(); g_ssSink[2] = (int)id + (int)(id >> 32); g_ssClob(); return g_ssSink[3]; }
// 0xCA090 SetHelp: this=EAX, help=EBX (two longer-lived locals take ESI/EDI), width=XMM0, list and b on the stack.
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
// 0xCAD90 (virtual slot 1, called directly): this=ECX.
void CB3HelpBarComponent::Release() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); }
void CB3HelpBarComponent::UpdateFrame(int arg) { g_ssSink[4] = arg; }

// 0x17810.. (this=EDX, player=AL, returns AL): pinned __fastcall sink gives EDX.
static void __fastcall MenuSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
bool CInput::MenuBack(char player) { g_ssSink[16] = player; MenuSink(6, (int)this); return g_ssSink[17] != 0; }
bool CInput::MenuUp(char player) { g_ssSink[16] = player; MenuSink(2, (int)this); return g_ssSink[18] != 0; }
bool CInput::MenuDown(char player) { g_ssSink[16] = player; MenuSink(3, (int)this); return g_ssSink[19] != 0; }
bool CInput::MenuLeft(char player) { g_ssSink[16] = player; MenuSink(0, (int)this); return g_ssSink[21] != 0; }
bool CInput::MenuRight(char player) { g_ssSink[16] = player; MenuSink(1, (int)this); return g_ssSink[22] != 0; }
// 0xBDED0.. (this=EAX): leaves.
bool CB3CarouselComponent::CanStepForward() { ALIGN_NEED(); g_ssSink[23] = (int)this; g_ssClob(); return g_ssSink[24] != 0; }
bool CB3CarouselComponent::CanPageBack() { ALIGN_NEED(); g_ssSink[25] = (int)this; g_ssClob(); return g_ssSink[26] != 0; }
bool CB3CarouselComponent::CanPageForward() { ALIGN_NEED(); g_ssSink[27] = (int)this; g_ssClob(); return g_ssSink[28] != 0; }
void CB3CarouselComponent::BeginStepBack() { ALIGN_NEED(); g_ssSink[1] = (int)this; g_ssClob(); }
void CB3CarouselComponent::BeginStepForward() { ALIGN_NEED(); g_ssSink[2] = (int)this; g_ssClob(); }
void CB3CarouselComponent::BeginPageBack() { ALIGN_NEED(); g_ssSink[3] = (int)this; g_ssClob(); }
void CB3CarouselComponent::BeginPageForward() { ALIGN_NEED(); g_ssSink[4] = (int)this; g_ssClob(); }
// 0xBEAE0 IsUnlocked: this=EAX, index=EDX.
static void __fastcall EfSink(int a, int b) { g_ssSink[29] = a + b; g_ssClob(); }
PIN_FUNC(EfSink);
unsigned char CB3CarouselComponent::IsUnlocked(int index) { ALIGN_NEED(); g_ssSink[31] = (int)this; EfSink(0, index); return (unsigned char)g_ssSink[30]; }
// 0xBEB10 SlotColour: this=ECX, slot=EAX.
int CB3CarouselComponent::SlotColour(int slot) { ALIGN_NEED(); g_ssSink[7] = slot; g_ssSink[8] <<= (int)this; g_ssClob(); return g_ssSink[9]; }
// 0xC0020 SetSelection: this=EAX, three stack args, ret 0xC.
void CB3CarViewComponent::SetSelection(CgsID id, int c) { CONV_STACK(id); CONV_STACK(c); ALIGN_NEED(); g_ssSink[10] = (int)this; g_ssClob(); g_ssSink[11] = (int)id + c; }
// 0x141400 (this=EAX).
void CSfxPlayer::PlayVertical() { m_inGame = false; g_ssClob(); }
void CB3MyBurnoutRewardsCarPage::Release() {}
CB3MyBurnoutRewardsCarPage g_screen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ALIGN_PROVIDER();               // the caller (0x80DE0) has an `and esp,-8` frame
    CScreen *vs = &g_screen;
    vs->Update();                    // virtual: no direct callers
}
