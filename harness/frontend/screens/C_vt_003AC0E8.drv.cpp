// Harness driver for src/frontend/screens/C_vt_003AC0E8.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "screen_standins.h"
#include "frontend/p17_fe.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "../flow/w4a_align.h"
#include "common/align.h"

unsigned short *g_feTextHeap;
unsigned short *g_fe_467730[2];
CSaveDevice g_saveDevice;
void *volatile g_escapeP[] = { &g_feTextHeap, &g_fe_467730 };

// 0x1B4520: this in ECX, root in EAX.
int CSaveDevice::CountSaves(const char *root)
{
    g_ssSink[20] = (int)root << (int)this;
    g_ssClob();
    return g_ssSink[20];
}
// 0x18810: no arguments.
void StopSaveFlow() { g_ssClob(); g_ssSink[21] = 1; }
// 0x189C0: no arguments.
void ResetSaveFlows() { g_ssClob(); g_ssSink[22] = 1; g_ssClob(); }
extern int g_saveSpaceNeeded;          // 0x44CB14
int g_saveSpaceFree;            // 0x44CB18
void *volatile g_escapeS[] = { &g_saveSpaceNeeded, &g_saveSpaceFree };
COnlinePlayerInput g_onlinePlayers[4];
void *volatile g_escapeP2[] = { &g_onlinePlayers };
static void *volatile g_acPtr[4];
// 0x1CFF88 XLaunchNewImageA: __stdcall, ret 8.
DWORD WINAPI XLaunchNewImageA(LPCSTR path, PLAUNCH_DATA data)
{
    W4A_NEEDS_ALIGNED();
    g_acPtr[0] = (void *)path; g_acPtr[1] = data; ((char *)data)[0] = ((char *)data)[1];
    g_ssClob();
    return 0;
}
PIN_FUNC(XLaunchNewImageA);
// 0xD1660 CB3MessageBoxComponent::Func_D1660: this=EDI, two stack arguments, ret 8, result in EAX.
int CB3MessageBoxComponent::Func_D1660(int a, bool b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    W4A_NEEDS_ALIGNED();
    int w = g_ssSink[26];
    g_ssClob();
    g_ssSink[27] = (int)this;
    g_ssSink[28] = w;
    g_ssClob();
    g_ssSink[29] = (int)this + a;
    g_ssSink[30] = w + 1;
    g_ssSink[31] = w + 2;
    return g_ssSink[25] + b;
}
// 0x141010 CSfxPlayer::Play: channel=EAX, five stack arguments, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    g_ssSink[0] = channel;              // channel=EAX: read before the aligned-object call (esc36)
    W4A_NEEDS_ALIGNED();
    g_ssClob2();
    g_ssSink[1] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
// 0x589E0 FormatInt: value=EAX, dst/fmt on the stack, caller-pop; calls out.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    g_ssSink[24] = *value;
    g_ssClob();
    g_ssSink[25] = (int)dst + (int)fmt;
}
// 0xD1440 CB3MessageBoxComponent::Release (virtual slot 1, called directly: this=ECX).
void CB3MessageBoxComponent::Release() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); }
// 0xD5AD0 CB3PromptsComponent::Release (this=ECX).
void CB3PromptsComponent::Release() { ALIGN_NEED(); g_ssSink[4] = 1; ((CSsPinned *)this)->Touch(); }
void CB3MessageBoxComponent::Slot0(int arg) {}
void CB3PromptsComponent::Slot0(int arg) {}
// 0xD0890 CB3MessageBoxComponent::Func_D0890: this=EBX, flag=CL, four arguments on the stack, ret 0x10.
bool CB3MessageBoxComponent::Func_D0890(bool flag, int a, const unsigned short *text, int b, bool c)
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
    g_ssSink[1] = 1 << flag;
    g_ssClob();
    g_ssSink[2] = a + (int)text + b + c + p + q;
    g_ssClob();
    g_ssSink[10] = p * q + (int)this;
    g_ssSink[11] = p + q;
    g_ssSink[12] = p - q;
    return true;
}

CPopupView *volatile g_otherPopup;

void C_vt_003AC0E8::Slot1() { ResetSaveFlows(); }   // 0x7F9C0 (screens_019) stand-in
static C_vt_003AC0E8 s_ac0e8;           // emits the vtable (Slot0 reached only through it)
C_vt_003AC0E8 *volatile g_ac0e8 = &s_ac0e8;
extern "C" __declspec(dllexport) void HarnessEntry(int id)
{
    CPopupViewEx *p = (CPopupViewEx *)g_otherPopup;
    p->Show();
    p->Notify(id);
    p->Start();
    // esc36: reached through the vtable in the game; an indirect call keeps this=ECX (a direct call
    // re-homes it in ESI), from a non-aligned context so the target realigns itself.
    g_ac0e8->Slot0();
    ((CSfxPlayer *)g_escapeP[0])->Play(1, kSoundFeStart, 1.0f, 1.0f, false, 0.0f);   // other objects/channels exist (keeps channel=EAX)
}
