// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/saveprofile.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_PLAY
#define SS_CDDD0
#define SS_CDDD0_NEED
#include "screen_standins.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "game/savegame.h"
#include "frontend/online/boardinput.h"
#include "frontend/online/lobbypage.h"
#include "gamemodes/savestate.h"
#include "score/crashmessage.h"

void ProcessLoadPageCardEvent(CB3MyBurnoutProfileLoadPage *s, int key);
void ShowSaveMessage(CB3MyBurnoutProfileSavePage *s, int kind);
CSaveGame g_saveGame;           // 0x420C88
void *volatile g_escapeS19[] = { &g_saveJob.m_clustersNeeded, &g_saveJob.m_clustersFree, &g_saveDevice };
// 0x18790 StartLoad: no arguments, calls out.
void StartLoad() { g_ssSink[18]++; g_ssClob(); }
// 0x589E0: value=EAX, dst/fmt on the stack, caller-pop; calls out.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_ssSink[19] = *value + 1;
    g_ssClob();
    g_ssSink[7] = (int)dst + (int)fmt;
}
void ShowLoadSlotChoice();
void ShowSaveSlotChoice();
void FormatUnsigned(const unsigned *value, UTF16 *dst, const UTF16 *fmt);
void CancelNameEntry(CB3MyBurnoutProfileSavePage *s);
void ShowHintForKind(int kind);
void HideHintWidget();
bool PrepareProfileSavePage(CB3MyBurnoutProfileSavePage *s);
void StartPreSaveCheck();
// 0x189C0 ResetSaveFlows: no arguments, calls out.
void ResetSaveFlows() { g_ssSink[0]++; g_ssClob(); }

// 0xB9620 CB3BackgroundComponent::Open (this and mode on the stack, ret 8; aligned callee).
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ssClob();
    m_style = (char)mode;
    return true;
}
// 0xD0890 CB3ProfileMessageBoxComponent::Open: this=EBX, flag=CL, four arguments on the stack, ret 0x10.
bool CB3ProfileMessageBoxComponent::Open(bool flag, int a, const unsigned short *text, int b, bool c)
{
    ALIGN_NEED();
    CONV_STACK(a);
    CONV_STACK(text);
    CONV_STACK(b);
    CONV_STACK(c);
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

// 0xD1440 / 0xD5AD0 (Release slots, called directly: this=ECX) and the Slot0s of the widgets.
void CB3ProfileMessageBoxComponent::Release() { ((CSsPinned *)this)->Touch(); }
void CB3ProfileMessageBoxComponent::UpdateFrame(int arg) { g_ssClob(); }
// Leaf that never writes ECX (esc84 rule: callers reuse ECX after the call, 0x7FA94 `push ecx`).
// The real body clobbers EAX/EDX (a divide here), so callers keep their values in ESI (0x801D0).
void CB3PromptsComponent::Release() { g_ssSink[4] <<= (int)this; g_ssSink[5] = g_ssSink[6] / g_ssSink[7]; }
void CB3PromptsComponent::UpdateFrame(int arg) { g_ssClob(); }
// 0x18700 StartPreSaveCheck is the real one from src/game/savegame.cpp; stood in here: no arguments.
void StartPreSaveCheck() { g_ssSink[21]++; g_ssClob2(); }
// 0x18B30 RestartSave: no arguments, calls out.
void RestartSave() { g_ssSink[17]++; g_ssClob(); }
// 0x243215 sprintf (CRT; cdecl, outside LTCG).
static void *volatile g_ssCrtEsc[8];
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    g_ssCrtEsc[0] = buf;
    g_ssCrtEsc[1] = (void *)fmt;
    g_ssClob();
    buf[0] = 0;
    return g_ssSink[22];
}
PIN_FUNC(sprintf);
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
static void __fastcall Utf8SinkSs(int a, const char *b) { g_ssSink[23] = (int)b + a; }
PIN_FUNC(Utf8SinkSs);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_ssCrtEsc[2] = dst;
    Utf8SinkSs(0, src);
    g_ssClob();
    g_ssSink[24] = size;
}

// 0xD1660 CB3ProfileMessageBoxComponent::GetAnswer: this=EDI, two stack arguments, ret 8, result in EAX.
int CB3ProfileMessageBoxComponent::GetAnswer(int a, bool b)
{
    CONV_STACK(a);
    CONV_STACK(b);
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
// 0xCED80: this, a and b on the stack, flag=AL, ret 0xC.
void CB3OnScreenKeyboardComponent::SetupKeys(unsigned char flag, bool a, bool b)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    g_ssSink[25] = flag;
    g_ssClob();
    g_ssSink[26] = a + b;
}
// 0xD0060: this on the stack, text=ECX, flag on the stack, ret 8.
struct CPinText019 { void Touch(); };
void CPinText019::Touch() { g_ssSink[27] = (int)this; g_ssClob(); }
typedef void (CPinText019::*PFN_Touch019)();
PFN_Touch019 volatile g_pinTouch019 = &CPinText019::Touch;
void CB3OnScreenKeyboardComponent::SetText(const UTF16 *text, bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(flag);
    g_ssSink[28] = *text;
    ((CPinText019 *)text)->Touch();
    g_ssSink[29] = flag;
}
// 0xCD7F0: this=ECX, kept; calls out.
bool CB3OnScreenKeyboardComponent::Prepare() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); g_ssSink[30] = 1; return true; }
SProfileRecord *g_profile;
CSaveJob g_saveJob;
void *volatile g_drvEscape[] = { &g_frontEndShared.m_strings.m_next, &g_profile, &g_options, &g_widgetMgr.m_onScreenKeyboard.Raw<const unsigned short *>(0x30D4) };
void ConfirmNameEntry(CB3MyBurnoutProfileSavePage *s);
// 0x21CE0 CSaveJob::StartSlot: this=EDX, slot=EAX, name and resetProfile on the stack, ret 8.
static void __fastcall SsSinkEdx(int dummy, int b) { g_ssSink[16] = b + dummy; g_ssClob2(); }
PIN_FUNC(SsSinkEdx);
void CSaveJob::StartSlot(int slot, const unsigned short *name, int resetProfile)
{
    CONV_STACK(name);
    CONV_STACK(resetProfile);
    g_ssSink[13] = slot;
    SsSinkEdx(0, (int)this);
    g_ssSink[14] = (int)name + resetProfile;
}
// 0x141440 CSfxPlayer::PlaySelect (this=EAX, tail-called).
void CSfxPlayer::PlaySelect() { g_ssSink[15] = (int)this; g_ssClob(); }
void CB3MyBurnoutProfileRenamePage::Release() { g_ssClob(); }
CB3MyBurnoutProfileRenamePage g_screen9C;
void CB3MyBurnoutProfileSavePage::Release() {}
CB3MyBurnoutProfileSavePage g_screenF54;
void CB3BootMemoryCardPage::Update() { g_ssClob(); }
CB3BootMemoryCardPage g_screen;
CB3MyBurnoutProfilePage g_screen5C;
void CB3MyBurnoutProfilePage::Release() {}
__declspec(noinline) void CallP9C()
{
    ALIGN_PROVIDER();                       // 0x68C50: realign8 + pad
    g_screen9C.OnKeyboardDone();
    g_screen9C.OnKeyboardCancel();
    g_screen9C.Show();                      // 0x68CB8
}
__declspec(noinline) void CallConfirm()
{
    ConfirmNameEntry((CB3MyBurnoutProfileSavePage *)g_ssSink[5]);       // 0x68f37: mov esi,0x55AB74
    PrepareProfileSavePage((CB3MyBurnoutProfileSavePage *)g_ssSink[5]);          // 0x68fa2
}
__declspec(noinline) void CallP118()
{
    ShowLoadSlotChoice();
    ShowSaveSlotChoice();
    FormatUnsigned((const unsigned *)g_ssSink[0], (UTF16 *)g_ssSink[1], (const UTF16 *)g_ssSink[2]);
    CancelNameEntry((CB3MyBurnoutProfileSavePage *)g_ssSink[3]);
    ShowHintForKind(g_ssSink[4]);
    CallP9C();
}
void ProcessSavePageCardEvent(CB3MyBurnoutProfileSavePage *s, int key);
__declspec(noinline) void CallKeys()
{
    ProcessLoadPageCardEvent((CB3MyBurnoutProfileLoadPage *)g_ssSink[5], g_ssSink[6]);        // 0x68a2d: mov ecx,0x31; mov esi,0x55AB68
    ShowSaveMessage((CB3MyBurnoutProfileSavePage *)g_ssSink[5], g_ssSink[6]);  // 0x68dcf: mov edi,1; mov esi,0x55AB74
    ProcessSavePageCardEvent((CB3MyBurnoutProfileSavePage *)g_ssSink[5], g_ssSink[6]);    // 0x68e11: mov eax,0x30; mov ecx,0x55AB74
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Update();
    s->Release();
    CScreen *f = &g_screenF54;
    f->Update();
    f->Release();
    g_screen5C.Activate();
    g_screen5C.CB3MyBurnoutProfilePage::Update();
    ALIGN_UNTRUSTED_CALL(CallP118());      // 0x69141: push 0x55AB60
    ALIGN_UNTRUSTED_CALL(CallConfirm());
    ALIGN_UNTRUSTED_CALL(CallKeys());
    HideHintWidget();
}
