// Harness driver for src/frontend/screens/messagescreen.cpp (0x72600 CB3ConfirmPage::Show).
#define SS_GLOBALS
#define SS_FADE
#define SS_R7B
#define SS_REFRESH
#define SS_ALLOC
#define SS_D4700
#define SS_PROMPTTEXTS
#define SS_PLAY
#define SS_POLL
#define SS_CA090
#define SS_CA090_HELPEBX                // esc142: keeps SetHelp's this=EAX, help=EBX
#include "screen_standins.h"
#include "frontend/flowviews.h"
#include "frontend/fetitle.h"
#include "core/textbank.h"
#include "core/inobject.h"
#include "frontend/helpbar.h"
#include "frontend/raceresults.h"

CPromptButtons g_promptButtons[16];
int            g_buttonTextIds[10];
static volatile float s_krBarTitleOutY[1]; extern const float krBarTitleOutY = s_krBarTitleOutY[0]; static volatile float s_krBarTitleSlidePixels[1]; extern const float krBarTitleSlidePixels = s_krBarTitleSlidePixels[0];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): krBarTitleSlidePixels, krBarTitleOutY
// esc312: re-escaped g_frontEndShared.m_screen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_s004Esc[] = { /* esc284: g_promptButtons unescaped (game W0 A0) */ &g_frontEndShared.m_startFlag,
                               &g_frontEndShared.m_timer, &g_frontEndShared.m_phase, &g_frontEndShared.m_spritePool.m_rootNode, &g_frontEndShared.m_screen };
static CVec4 *volatile g_s004V16;

static CVec4 *volatile g_s004Align16;
// 0xB9C30 / 0xBA100 CB3BackgroundComponent::Start / Update (this=ESI); Start holds a 16-aligned local.
void CB3BackgroundComponent::Start(int mode)
{
    CONV_STACK(mode);
    CVec4 v16; g_s004Align16 = &v16;
    g_ssClob();
    m_style = (char)mode;
    m_fade = 1.0f;
}
void CB3BackgroundComponent::LayPattern()
{
    SS_NEED();
    g_ssClob();
    m_fade += m_fadeTime;
    m_fadeTime = 2.0f;
}
// 0xC7F10: this=EAX, pivot=ECX, anchor=EDX (caller-pop), realigns.
// esc431 tried titlescreen.drv.cpp's esc421 leaf form (conv SAME there; this opaque-call form comes out
// this=EAX, pivot=ESI, anchor=EDI): 0x72600 27 -> 27, reverted. esc601: leaf form kept (conv SAME) with the
// caller passing anchor=&box.z, pivot=&box.x (the game's EDX/ECX): 27 -> 25.
void CFeTitleSprite::SetupFull(const CVec2 *anchor, const CVec2 *pivot)
{
    SS_NEED();
    CVec2 size(g_ssF[0], g_ssF[1]);
    invSize = CVec2(1.0f / size.x, 1.0f / size.y);
    pos = *anchor - *pivot * size;
    this->size = size;
    draw = 0;
}

extern "C" __declspec(dllexport) bool HarnessEntry(int a, int b)
{
    return g_screenMgr.m_confirm.Show(a, b);
}

// ---- the driver of C_vt_003ABEDC.cpp until q2x (tools/filemerge.py) ----
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
void *volatile g_edcEsc[] = { &g_singleHelp, &g_textBank };   // esc284: g_promptButtons unescaped (game W0 A0)

// 0xCCC90 (this=ECX).
void CB3MessageBoxComponent::DoRelease() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); g_ssSink[5] = 1; }
// 0xCAD90 CB3HelpBarComponent::Release (this=ECX, calls out).
void CB3HelpBarComponent::Release() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); g_ssSink[6] = 1; }
// 0x63A80 FeStartScreenForward: fade=EAX, result=ECX, flag=DL; calls out.
void FeStartScreenForward(CFrontEndShared *fade, int result, bool flag)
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

void CB3ConfirmPage::Release() { g_ssClob(); }
CB3ConfirmPage g_screen;

extern "C" __declspec(dllexport) void HarnessEntry_C_vt_003ABEDC()
{
    // esc394: a real virtual call (the game reaches Update only through the vtable), so Update is not
    // entered aligned from HarnessEntry_C_vt_003ABEDC and keeps its own `and esp,-8` frame for SetHelp (R7).
    CScreen *volatile s = &g_screen;
    s->Update();
}
