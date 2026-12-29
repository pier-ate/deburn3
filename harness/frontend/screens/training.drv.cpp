// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/training.cpp.
#define SS_GLOBALS
#define SS_R7B
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_F0EA0
#define SS_PLAY
#include "core/inobject.h"
#include "screen_standins.h"
#include "frontend/helpbar.h"
#include "cg1/wstring.h"
#include "frontend/menudesc.h"
#include "frontend/voptionsselect.h"
#include "common/inttowstr_comdat.h"
#include "../../../src/input/menuinput.cpp"

float g_fe_56C238; 
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
void *volatile g_drvEscape[] = { &g_singleHelp, &g_fe_56C238, &g_frontEndShared.m_screen, &g_frontEndShared.m_loading, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_timer, &g_frontEndShared.m_phase, &g_textBank };
volatile int g_drvSink;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    // Caller 0x69B35 (CB3MyBurnoutTrainingState::OnMessage): this = &g_screenMgr.m_myBurnoutTraining in EAX.
    g_screenMgr.m_myBurnoutTraining.Activate();
}

// ---- the driver of from multiplayeroptions.cpp (tools/filemerge.py --move) ----
UTF16 g_minusSign;
CTextBank *volatile *const g_ssTextEscape = (CTextBank *volatile *)&g_textBank;

// 0xCBDC0 CFeListPos::Next (this in EAX, leaf): the real body.
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}

static volatile float s_krItemTextCentreX[9]; extern const float krItemTextCentreX[9] = { s_krItemTextCentreX[0], s_krItemTextCentreX[1], s_krItemTextCentreX[2], s_krItemTextCentreX[3], s_krItemTextCentreX[4], s_krItemTextCentreX[5], s_krItemTextCentreX[6], s_krItemTextCentreX[7], s_krItemTextCentreX[8] };
void *volatile g_escape024[] = { (void *)krItemTextCentreX };
// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
bool CB3VOptionsSelectComponent::OpenList(const SMenuHeader *header, float centreX, const COption *body)
{
    CONV_STACK(body);
    g_ssSink[6] = (int)header;
    g_ssSink[11] = header->numRows;
    g_ssF[0] = centreX;
    XmmBusy1();
    g_ssF[1] = centreX;
    g_ssSink[7] = (int)body + (int)this;
    g_ssClob();
    g_ssSink[8] = (int)this;
    return true;
}
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void CB3VOptionsSelectComponent::SetItem(int item, int on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    g_ssF[2] = scale;
    XmmBusy5();
    g_ssF[3] = scale;
    g_ssSink[9] = item + on;
    g_ssClob();
}
// 0xF0D30: this=ESI, on=AL, item=EDI (both kept across calls).
void CB3VOptionsSelectComponent::SetItemEnabled(int item, bool on)
{
    char *p = (char *)this;
    g_ssSink[10] = on;
    g_ssClob();
    g_ssSink[12] = p[1] + p[2];
    g_ssClob();
    g_ssSink[13] = p[3] + item;
    g_ssClob();
    g_ssSink[14] = p[4] + item;
}
// 0xF0910 Release (slot 1, called directly): this=ECX.
void CB3VOptionsSelectComponent::Release() { ((CSsPinned *)this)->Touch(); }
bool CPad::IsComboHeld() { return g_ssSink[20] != 0; }

// 0xD5DA0 (this=ESI, three stack args, ret 0xC).
void CB3PromptsComponent::SetPrompts(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK(ab);
    CONV_STACK(c);
    g_ssSink[0] = a + b + c;
    g_ssClob();
    g_ssSink[1] = ((volatile int *)this)[1];
    g_ssSink[2] = ((volatile int *)this)[2];
}
// 0x141400 (this=EAX).
void CSfxPlayer::PlayVertical() { m_inGame = false; g_ssClob(); }
void CB3PartyCrashSetupPage::Release() { g_ssClob(); }
void CB3MyBurnoutTrainingPage::Release() { g_ssClob2(); }

CB3PartyCrashSetupPage g_s0E0;
CB3MyBurnoutTrainingPage g_sFE4;

// esc160: the game's caller 0x6B380 realigns (`and esp,-8`) and pads for Activate: a provider like it.
__declspec(noinline) bool ActivateFromProvider()
{
    ALIGN_PROVIDER();
    return g_s0E0.Activate();
}

extern "C" __declspec(dllexport) bool HarnessEntry_screens_024_85590(int n)
{
    CScreen *s = &g_s0E0;
    CScreen *t = &g_sFE4;
    if (n == 0) {
        s->Update();
        return false;
    }
    if (n == 1)
        return ActivateFromProvider();
    if (n == 2) {
        g_s0E0.UpdateMenu();
        return false;
    }
    if (n == 3) {
        g_s0E0.UpdateScroll();
        return false;
    }
    t->Update();
    return false;
}
