// Harness driver for src/frontend/screens/savesearch.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "screen_standins.h"
#include "frontend/flowviews.h"
#include "frontend/screenmgr.h"
#include "frontend/online/lobbypage.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "../flow/w4a_align.h"
#include "common/align.h"

unsigned short *g_postEventScratch[2];
void *volatile g_escapeP[] = { &g_feFade.m_strings.m_next, &g_postEventScratch };

// 0x1B4520: this in ECX, root in EAX.
int CSaveDevice::CountSaves(const char *root)
{
    g_ssSink[20] = (int)root << (int)this;
    g_ssClob();
    return g_ssSink[20];
}
// 0x18810: no arguments.
void StartBootCheck() { g_ssClob(); g_ssSink[21] = 1; }
// 0x189C0: no arguments.
void ResetSaveFlows() { g_ssClob(); g_ssSink[22] = 1; g_ssClob(); }
CSaveJob g_saveJob;             // 0x44CAA8
void *volatile g_escapeS[] = { &g_saveJob.m_clustersNeeded, &g_saveJob.m_clustersFree };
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
// 0xD1660 CB3ProfileMessageBoxComponent::GetAnswer: this=EDI, two stack arguments, ret 8, result in EAX.
int CB3ProfileMessageBoxComponent::GetAnswer(int a, bool b)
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
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    g_ssSink[0] = (int)bank;            // bank=EAX: read before the aligned-object call (esc36)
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
// 0xD1440 CB3ProfileMessageBoxComponent::Release (virtual slot 1, called directly: this=ECX).
void CB3ProfileMessageBoxComponent::Release() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); }
// 0xD5AD0 CB3PromptsComponent::Release (this=ECX).
void CB3PromptsComponent::Release() { ALIGN_NEED(); g_ssSink[4] = 1; ((CSsPinned *)this)->Touch(); }
void CB3ProfileMessageBoxComponent::UpdateFrame(int arg) {}
void CB3PromptsComponent::UpdateFrame(int arg) {}
// 0xD0890 CB3ProfileMessageBoxComponent::Open: this=EBX, flag=CL, four arguments on the stack, ret 0x10.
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
    g_ssSink[1] = 1 << flag;
    g_ssClob();
    g_ssSink[2] = a + (int)text + b + c + p + q;
    g_ssClob();
    g_ssSink[10] = p * q + (int)this;
    g_ssSink[11] = p + q;
    g_ssSink[12] = p - q;
    return true;
}

CB3BootMemoryCardPage *volatile g_otherPopup;

void CB3BootMemoryCardPage::Release() { ResetSaveFlows(); }   // 0x7F9C0 (screens/saveprofile) stand-in
static CB3BootMemoryCardPage s_ac0e8;           // emits the vtable (Update reached only through it)
CB3BootMemoryCardPage *volatile g_ac0e8 = &s_ac0e8;
extern "C" __declspec(dllexport) void HarnessEntry(int id)
{
    CB3BootMemoryCardPage *p = g_otherPopup;
    p->Show();
    p->Notify(id);
    p->Start();
    // esc36: reached through the vtable in the game; an indirect call keeps this=ECX (a direct call
    // re-homes it in ESI), from a non-aligned context so the target realigns itself.
    g_ac0e8->Update();
    ((CSfxPlayer *)g_escapeP[0])->Play((void *)1, kSoundFeStart, 1.0f, 1.0f, false, 0.0f);   // other objects/banks exist (keeps bank=EAX)
}
