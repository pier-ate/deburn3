// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/screens_017.cpp.
#define SS_GLOBALS
#define SS_CDDD0
#define SS_D4700
#define SS_FADE
#define SS_R7B
#define SS_SETTEXT
#define SS_REFRESH
#define SS_PLAY
#include "screen_standins.h"
#include "frontend/screens_017.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "game/savegame.h"
#include "core/textbank.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "score/scoremessage.h"
#include "gamemodes/savestate.h"
#include "game/locks.h"
#include "frontend/menuflow.h"

// Globals and calls owned by other TUs.
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
SProfileRecord *g_profile;
unsigned short *g_feTextHeap;
bool g_vehicleUnlocked[ONL_NUM_VEHICLE_CLASSES];
struct SRecordHead { char data[0x162]; };
SRecordHead g_recordsShown;
void *volatile g_s017Escape[] = { &g_profile, &g_vehicleUnlocked, &g_recordsShown, &g_feTextHeap };

// For 0x7DBD0 FeProfileMenuKey.
CSaveDevice g_saveDevice;
int g_saveSpaceNeeded;          // 0x44CB14
int g_saveSpaceFree;            // 0x44CB18
SGameOptions g_options;
void *volatile g_s017Escape2[] = { &g_saveSpaceNeeded, &g_saveSpaceFree, &g_saveDevice, &g_options };
// 0x589E0: value=EAX, dst/fmt on the stack, caller-pop; calls out.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_ssSink[19] = *value + 1;
    g_ssClob();
    g_ssSink[7] = (int)dst + (int)fmt;
}
void ShowPrompt6Off() { g_ssSink[27]++; g_ssClob(); }
void StartLoad() { g_ssSink[21]++; g_ssClob(); }
void SwitchSaveFlow() { g_ssSink[28]++; g_ssClob(); }
void HideHintWidget() { g_ssSink[24]++; g_ssClob(); }
// 0x189C0 ResetSaveFlows: no arguments, calls out.
void ResetSaveFlows() { g_ssSink[0]++; g_ssClob(); }
// 0x1BE60 ApplyProfile: record=EAX (profile_001 stand-in shape).
static SProfileRecord *volatile g_s017Rec;
void ApplyProfile(SProfileRecord *record)
{
    g_s017Rec = record;
    g_ssClob();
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
// 0xD5AD0 CB3PromptsComponent::Release (virtual slot 1, called directly: this=ECX).
void CB3PromptsComponent::Release()
{
    g_ssSink[4] = (int)this;
    g_ssClob();
    m_active = false;
}
// 0xD0890 CB3MessageBoxComponent::Func_D0890: this=EBX, flag=CL, four arguments on the stack, ret 0x10.
void CB3MessageBoxComponent::Func_D0890(bool flag, int a, const unsigned short *text, int b, int c)
{
    CONV_STACK(a);
    CONV_STACK(text);
    CONV_STACK(b);
    CONV_STACK(c);
    int p = g_ssSink[8];                // two longer-lived locals take ESI and EDI, leaving EBX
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
}

C_vt_003ABEF4 g_s1810keep;
CB3MessageBoxComponent g_w538keep;
CB3PromptsComponent g_w5D0keep;
void CB3OnScreenKeyboardComponent::Slot0(int arg) {}
void CB3OnScreenKeyboardComponent::Release() {}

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
// 0x18790 StartDelete: no arguments, calls out.
void StartDelete() { g_ssSink[26]++; g_ssClob(); }

// ---- m19: C_vt_003AC0B0::Slot0 0x7E230 ----
CSaveJob g_saveJob;
// 0xD1660 CB3MessageBoxComponent::Func_D1660: this=EDI, two stack arguments, ret 8, result in EAX.
int CB3MessageBoxComponent::Func_D1660(int a, bool b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();                       // 0x7E230 realigns as a provider of >= 4 W (R7b)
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
// 0x141440 CSfxPlayer::Func_141440: this=EAX, calls out.
void CSfxPlayer::Func_141440() { ALIGN_NEED(); g_ssSink[13] = m_enabled; g_ssClob(); }
// 0x18910 LoadGame: slot=ESI, loaded on the stack, ret 4.
void __stdcall LoadGame(int slot, int *loaded)
{
    CONV_STACK(loaded);
    ALIGN_NEED();
    g_ssClob();
    g_ssSink[14] = slot;
    g_ssClob();
    *loaded = slot;
}

#include "common/pin.h"
typedef void (C_vt_003AC0B0::*TSlot0_0B0)();
PIN_METHOD(C_vt_003AC0B0, Slot0, TSlot0_0B0);

static __declspec(noinline) bool DeleteStart()
{
    ALIGN_PROVIDER();
    return FeDeleteScreenStart(&g_screenMgr.m_s17D8);       // mov esi,0x55AB68
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screenMgr.m_s1810;
    s->Slot1();
    g_screenMgr.m_s17D8.Slot0();                    // 0x7E230 (vtable slot 0; address pinned below)
    FeProfileNameEntered(&g_screenMgr.m_s1810);     // mov esi,0x55ABA0
    FeProfileNameConfirm(&g_screenMgr.m_s1810);     // mov eax,0x55ABA0
    DeleteStart();
    FeProfileMenuSetup(g_ssSink[30], &g_screenMgr.m_s1810);    // mov edi,mode; mov esi,0x55ABA0
    FeProfileMenuKey(&g_screenMgr.m_s1810, g_ssSink[31]);     // mov eax,key; mov ecx,0x55ABA0
}
