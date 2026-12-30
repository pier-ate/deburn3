// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/newprofile.cpp.
#define SS_GLOBALS
#define SS_CDDD0
#define SS_FADE
#define SS_R7B
#define SS_SETTEXT
#define SS_REFRESH
#define SS_PLAY
#define SS_D4700
#define SS_D5AD0
#include "core/inobject.h"
#include "screen_standins.h"

// 0xD4700 CB3PromptsComponent::Prepare: this and the flags on the stack, c=EDX, ret 0xC. The game's
// stores EDX at once ([ebx+0x18]), so this one reads it first, then keeps it in EDX through a pinned
// __fastcall's second argument (ddc's stand-in, esc260).
static void __fastcall S017SinkFast(int a, int b) { g_ssSink[8] = a + b; g_ssClob2(); }
PIN_FUNC(S017SinkFast);
#include "frontend/newprofile.h"
#include "frontend/online/gameoptions.h"
#include "game/savegame.h"
#include "core/textbank.h"
#include "frontend/online/boardinput.h"
#include "score/crashmessage.h"
#include "gamemodes/savestate.h"
#include "game/memoryblock.h"
#include "frontend/menuflow.h"

// Globals and calls owned by other TUs.
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
SProfileRecord *g_profile;
struct SRecordHead { char data[0x162]; };
#define g_recordsShown IN_OBJECT(g_profileCopyB, 0, SRecordHead *)  // 0x0044D4B8
// esc312: re-escaped g_profile (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_s017Escape[] = { &g_recordsShown, &g_frontEndShared.m_strings.m_next, &g_profile };

// For 0x7DBD0 ProcessNewProfileCardEvent.
void *volatile g_s017Escape2[] = { &g_saveJob.m_clustersNeeded, &g_saveJob.m_clustersFree, &g_saveDevice, &g_options };
// 0x589E0: value=EAX, dst/fmt on the stack, caller-pop; calls out.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_ssSink[19] = *value + 1;
    g_ssClob();
    g_ssSink[7] = (int)dst + (int)fmt;
}
void ShowSaveSlotChoice() { g_ssSink[27]++; g_ssClob(); }
void StartPreSaveCheck() { g_ssSink[21]++; g_ssClob(); }
void RestartSave() { g_ssSink[28]++; g_ssClob(); }
void HideHintWidget() { g_ssSink[24]++; g_ssClob(); }
// 0x189C0 ResetSaveFlows: no arguments, calls out.
void ResetSaveFlows() { g_ssSink[0]++; g_ssClob(); }
// 0x1BE60 ApplyProfile: record=EAX (profile/profile stand-in shape).
static SProfileRecord *volatile g_s017Rec;
void ApplyProfile(SProfileRecord *record)
{
    g_s017Rec = record;
    g_ssClob();
}

// 0xD1440 CB3ProfileMessageBoxComponent::Release (virtual slot 1, called directly: this=ECX).
void CB3ProfileMessageBoxComponent::Release()
{
    g_ssSink[3] = (int)this;
    g_ssClob();
    m_active = false;
}
void CB3ProfileMessageBoxComponent::UpdateFrame(int arg) {}
void CB3PromptsComponent::UpdateFrame(int arg) {}
// 0xD0890 CB3ProfileMessageBoxComponent::Open: this=EBX, flag=CL, four arguments on the stack, ret 0x10.
bool CB3ProfileMessageBoxComponent::Open(bool flag, int a, const unsigned short *text, int b, bool c)
{
    CONV_STACK(a);
    CONV_STACK(text);
    CONV_STACK(b);
    CONV_STACK(c);
    ALIGN_NEED();                       // the game's has an aligned frame (and esp,-16; args via EBP)
    int p = g_ssSink[8];               // two longer-lived locals take ESI and EDI, leaving EBX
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

CB3MyBurnoutProfileCreateNewPage g_s1810keep;
CB3ProfileMessageBoxComponent g_w538keep;
CB3PromptsComponent g_w5D0keep;
void CB3OnScreenKeyboardComponent::UpdateFrame(int arg) {}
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
// 0x18790 StartLoad: no arguments, calls out.
void StartLoad() { g_ssSink[26]++; g_ssClob(); }

// ---- m19: CB3MyBurnoutProfileLoadPage::Update 0x7E230 ----
CSaveJob g_saveJob;
// 0xD1660 CB3ProfileMessageBoxComponent::GetAnswer: this=EDI, two stack arguments, ret 8, result in EAX.
int CB3ProfileMessageBoxComponent::GetAnswer(int a, bool b)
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
// 0x141440 CSfxPlayer::PlaySelect: this=EAX, calls out.
void CSfxPlayer::PlaySelect() { ALIGN_NEED(); g_ssSink[13] = m_inGame; g_ssClob(); }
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
#include "frontend/openprofile.h"
typedef void (CB3MyBurnoutProfileLoadPage::*TSlot0_0B0)();
PIN_METHOD(CB3MyBurnoutProfileLoadPage, Update, TSlot0_0B0);

static __declspec(noinline) bool DeleteStart()
{
    ALIGN_PROVIDER();
    return PrepareProfileLoadPage(&g_screenMgr.m_myBurnoutProfileLoad);       // mov esi,0x55AB68
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screenMgr.m_myBurnoutProfileCreateNew;
    s->Release();
    g_screenMgr.m_myBurnoutProfileLoad.Update();                    // 0x7E230 (vtable slot 0; address pinned below)
    FeProfileNameEntered(&g_screenMgr.m_myBurnoutProfileCreateNew);     // mov esi,0x55ABA0
    FeProfileNameCancel(&g_screenMgr.m_myBurnoutProfileCreateNew);     // mov eax,0x55ABA0
    DeleteStart();
    FeProfileMenuSetup(g_ssSink[30], &g_screenMgr.m_myBurnoutProfileCreateNew);    // mov edi,mode; mov esi,0x55ABA0
    // CB3MyBurnoutProfileCreateNewState::OnMessage's 14 call sites, each with a constant key (mov eax,key; mov ecx,0x55ABA0).
    CB3MyBurnoutProfileCreateNewPage *screen = &g_screenMgr.m_myBurnoutProfileCreateNew;
    switch (g_ssSink[31]) {
    case 0x30: ProcessNewProfileCardEvent(screen, 0x30); return;
    case 0x2E: ProcessNewProfileCardEvent(screen, 0x2E); return;
    case 0x32: ProcessNewProfileCardEvent(screen, 0x32); return;
    case 0x35: ProcessNewProfileCardEvent(screen, 0x35); return;
    case 0x34: ProcessNewProfileCardEvent(screen, 0x34); return;
    case 0x36: ProcessNewProfileCardEvent(screen, 0x36); return;
    case 0x37: ProcessNewProfileCardEvent(screen, 0x37); return;
    case 0x38: ProcessNewProfileCardEvent(screen, 0x38); return;
    case 0x39: ProcessNewProfileCardEvent(screen, 0x39); return;
    case 0x3C: ProcessNewProfileCardEvent(screen, 0x3C); return;
    case 0x3B: ProcessNewProfileCardEvent(screen, 0x3B); return;
    case 0x2F: ProcessNewProfileCardEvent(screen, 0x2F); return;
    case 0x3A: ProcessNewProfileCardEvent(screen, 0x3A); return;
    case 0x33: ProcessNewProfileCardEvent(screen, 0x33); return;
    }
}

// ---- the driver of openprofile.cpp until q2x (tools/filemerge.py) ----
void *volatile g_s016Escape[] = { &g_profile, &g_frontEndShared.m_strings.m_next };
// 0x1B5C0 ResetProfile: record=EBX, calls out.
static SProfileRecord *volatile g_s016Rec;
// 0xCED80: this, a and b on the stack, flag=AL, ret 0xC.
void CB3OnScreenKeyboardComponent::SetupKeys(unsigned char flag, bool a, bool b)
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
// 0xCD7F0: this=ECX, kept; calls out.
bool CB3OnScreenKeyboardComponent::Prepare() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); g_ssSink[18] = 1; return true; }

extern "C" __declspec(dllexport) bool HarnessEntry_screens_016()
{
    ALIGN_PROVIDER();
    CScreen *s = &g_screenMgr.m_myBurnoutProfileCreateNew;
    s->Release();
    return FeProfileScreenStart(&g_screenMgr.m_myBurnoutProfileCreateNew);      // mov esi,0x55ABA0
}
