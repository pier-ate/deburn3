// Harness driver for src/frontend/screens/screens_016.cpp.
#define SS_GLOBALS
#define SS_FADE
#define SS_R7B
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_D5AD0
#define SS_CDDD0
#include "screen_standins.h"
#include "frontend/screens_016.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "game/savegame.h"
#include "core/textbank.h"

SProfileRecord *g_profile;
unsigned short *g_feTextHeap;
void *volatile g_s016Escape[] = { &g_profile, &g_feTextHeap };

// 0xB9620 CB3BackgroundComponent::Open: this and mode on the stack, ret 8 (realigns).
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ssClob();
    m_style = (char)mode;
    return true;
}
// 0x1B5C0 ResetProfile: record=EBX, calls out.
static SProfileRecord *volatile g_s016Rec;
bool ResetProfile(SProfileRecord *record)
{
    int p = g_ssSink[21];               // two longer-lived locals take ESI and EDI, leaving EBX
    int q = g_ssSink[22];
    g_ssClob();
    g_ssSink[19] = (int)record->name[0] + p + q;
    g_ssClob();
    g_ssSink[20] = (int)record->name[1] + q + p * q;
    g_ssSink[23] = p - q;
    g_ssSink[24] = p + q + p * q;
    return true;
}
// 0xD1440 CB3MessageBoxComponent::Release (virtual slot 1, called directly: this=ECX).
void CB3MessageBoxComponent::Release()
{
    g_ssSink[3] = (int)this;
    g_ssClob();
    m_active = false;
}
void CB3MessageBoxComponent::Slot0(int arg) {}
void CB3PromptsComponent::Slot0(int arg) {}
// 0xD0890 CB3MessageBoxComponent::Func_D0890: this=EBX, flag=CL, four arguments on the stack, ret 0x10.
bool CB3MessageBoxComponent::Func_D0890(bool flag, int a, const unsigned short *text, int b, bool c)
{
    CONV_STACK(a);
    CONV_STACK(text);
    CONV_STACK(b);
    CONV_STACK(c);
    ALIGN_NEED();
    int p = g_ssSink[8];
    int q = g_ssSink[9];
    m_active = true;
    m_0B = false;
    g_ssSink[1] = 1 << flag;
    g_ssClob();
    g_ssSink[2] = a + (int)text + b + c + p + q;
    g_ssClob();
    g_ssSink[10] = p * q + (int)this;
    g_ssSink[11] = p + q;
    g_ssSink[12] = p - q;
    return true;
}
// 0xCED80: this, a and b on the stack, flag=AL, ret 0xC.
void CB3OnScreenKeyboardComponent::Func_CED80B(unsigned char flag, bool a, bool b)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    g_ssSink[13] = flag;
    g_ssClob();
    g_ssSink[14] = a + b;
}
// 0xD0060: this on the stack, text=ECX, flag on the stack, ret 8.
struct CPinText016 { void Touch(); };
void CPinText016::Touch() { g_ssSink[15] = (int)this; g_ssClob(); }
typedef void (CPinText016::*PFN_Touch016)();
PFN_Touch016 volatile g_pinTouch016 = &CPinText016::Touch;
void CB3OnScreenKeyboardComponent::SetText(const UTF16 *text, bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(flag);
    g_ssSink[16] = *text;
    ((CPinText016 *)text)->Touch();
    g_ssSink[17] = flag;
}
// 0xCD7F0: this=ECX, kept; calls out.
bool CB3OnScreenKeyboardComponent::Func_CD7F0() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); g_ssSink[18] = 1; return true; }
void CB3OnScreenKeyboardComponent::Slot0(int arg) {}
void CB3OnScreenKeyboardComponent::Release() {}
void C_vt_003ABEF4::Slot0() { g_ssClob(); }
void C_vt_003ABEF4::Slot1() {}
C_vt_003ABEF4 g_s1810keep;
CB3MessageBoxComponent g_w538keep;
CB3PromptsComponent g_w5D0keep;

extern "C" __declspec(dllexport) bool HarnessEntry()
{
    ALIGN_PROVIDER();
    CScreen *s = &g_screenMgr.m_s1810;
    s->Slot1();
    return FeProfileScreenStart(&g_screenMgr.m_s1810);      // mov esi,0x55ABA0
}
