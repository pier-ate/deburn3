// Harness driver for src/frontend/screens/crashselect.cpp.
#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
#include "core/inobject.h"
#include "frontend/crasheventpick.h"
#include "frontend/randomunlock.h"
#include "assets/progressiondata.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "core/conv.h"
#define SS_GLOBALS
#define SS_PLAY
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "screen_standins.h"
#include "frontend/carpictures.h"
#include "cg1/unicode.h"
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "frontend/barsprites.h"
#include "frontend/scrollbar.h"
#include "frontend/fesprite.h"

#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[4])  // 0x00559F8C
#define g_gameMode IN_OBJECT(g_eventRequest, 0x4, int *)  // 0x00463AF4, 0x00463AFC
#define g_twoPlayerMode IN_OBJECT(g_eventRequest, 0xc, int *)    // 0x00463AFC
// esc312: re-escaped g_gameMode, g_twoPlayerMode, g_frontEndShared.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escapeStart[] = { g_fe_559F8C, &g_gameMode, &g_twoPlayerMode, &g_frontEndShared.m_strings.m_next };

// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack, caller-pop.
static volatile int g_sbU8Sink;
static UTF16 *volatile g_sbU8Dst;
static void __fastcall SbUtf8Sink(int a, const char *src) { g_sbU8Sink += *src + a; }
PIN_FUNC(SbUtf8Sink);
// esc416: cg1/string/utf8_real.h here changed no score (0x73CE0 1476): kept. w49u: still none at 571
// (the real leaf, and PIN_FUNC(sprintf) as in screens/saveprofile's driver: the caller still merges the pops).
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    // i3s: the callee needs an aligned entry: Start then pops sprintf's arguments before this call, as the game (127 -> 116)
    double align_need_ = 0.0; (void)align_need_;
    CONV_STACK(size);
    g_sbU8Dst = dst;
    SbUtf8Sink(1, src);
    g_ssClob();
    g_sbU8Sink += size;
}
#include "common/leafclob.h"
// (a helper: an __asm block in the stand-in itself, or a store through a pointer, drops its this=EAX convention to a plain thiscall)
static __declspec(noinline) void SbClobE3140()
{
    CLOB_XMM0(); CLOB_XMM1(); CLOB_XMM2(); CLOB_XMM3(); CLOB_ECX(); CLOB_EDX();
}
// esc483: Setup 0xE2D80 is expanded in Start (src copy); its one call left is 0xE3140 LayoutLabel
// (this=EAX, row on the stack, ret 4).
void CB3ScrollVSelectComponent::LayoutLabel(int row)
{
    CONV_STACK(row);
    g_ssSink[3] = row + (int)this;
    // w61b: the game's body writes only XMM0-3 + EAX/ECX/EDX (xmmclobber.py), so the caller keeps its XMM4-7 values
    // across the row loop (the opaque g_ssClob() clobbered all eight).
    SbClobE3140();
}
static volatile float s_krScrollListMenuExtentX[1]; extern const float krScrollListMenuExtentX = s_krScrollListMenuExtentX[0]; static volatile float s_krMenuLeftBarMidY[1]; extern const float krMenuLeftBarMidY = s_krMenuLeftBarMidY[0]; static volatile float s_krScrollBarClearance[1]; extern const float krScrollBarClearance = s_krScrollBarClearance[0]; static volatile float s_krLeftRowX[1]; extern const float krLeftRowX = s_krLeftRowX[0]; static volatile float s_krVSelectScrollArrowOffset[1]; extern const float krVSelectScrollArrowOffset = s_krVSelectScrollArrowOffset[0]; static volatile float s_krLeftMenuArrowPositionX[1]; extern const float krLeftMenuArrowPositionX = s_krLeftMenuArrowPositionX[0]; static volatile float s_krRowPitch[1]; extern const float krRowPitch = s_krRowPitch[0];
CVec2     g_barTipSize;                 // 0x00409880
CFeUVRect g_iconRects[16];              // 0x00557700
// 0xFB900 DrawFeBar / 0x1C1A60 Draw2DImage: only their addresses are stored.
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { *(volatile int *)&g_barHeight = (int)spr; }
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { s_krScrollListMenuExtentX[0] = (float)(int)ctx; }
void *volatile g_escapeEBC[] = { &g_feSharedIconTextures, &g_frontEndShared.m_spritePool.m_layers, &g_frontEndShared, &g_frontEndShared.m_dimmed };
UTF16         g_minusSign = '-';
UTF16        *g_texts[2];

// 0x1B2EF0 IntToWStr stand-in: dst=EAX, value=ECX, minDigits/separator on the stack, cdecl; a leaf.
#include "common/inttowstr_comdat.h"
#include "frontend/fescreen.h"

UTF16 *__fastcall FormatCrashEventText(int unused, int index);

const CgsID g_crashEventIds[kNumCrashEventIds] = { 1, 2, 3 };    // 0x0039D870

// 0x8D630 PickRandomCrashEvent: no arguments, u64 in EDX:EAX (tail-jumped from 0x74640).
static unsigned volatile g_pickSeed;
CgsID PickRandomCrashEvent()
{
    CgsID id = g_pickSeed;
    return id;
}

SCrashEventPick g_picker;                  // 0x0055C694
CgsID g_out[2];

// 0x17790 CInput::MenuAccept: this=ESI (kept), player=AL; 0x17810 MenuBack / 0x17850 MenuUp / 0x17890 MenuDown: this=EDX.
bool CInput::MenuAccept(char player)
{
    g_ssSink[10] = player;
    g_ssClob();
    acceptPad = (char)g_ssSink[11];
    g_ssSink[13] = (int)this + (int)pads[1].index;
    return g_ssSink[12] != 0;
}
static void __fastcall MenuSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
bool CInput::MenuBack(char player) { g_ssSink[16] = player; MenuSink(6, (int)this); return g_ssSink[17] != 0; }
bool CInput::MenuUp(char player) { g_ssSink[16] = player; MenuSink(2, (int)this); return g_ssSink[18] != 0; }
bool CInput::MenuDown(char player) { g_ssSink[16] = player; MenuSink(3, (int)this); return g_ssSink[19] != 0; }

// 0xCBDC0 CFeListPos::Next (this=EAX, leaf): the real body.
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}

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

CB3CrashJunctionSelectPage g_screen;
void CB3CrashJunctionSelectPage::Release() { g_ssClob(); }

extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    CScreen *scr = &g_screen;
    scr->Update();
    // 0x6A11C / 0x6B3EC / 0x6B469 / 0x6B557 / 0x6C8F5: the screen at 0x55C694 in ECX, flag in AL.
    g_screen.Start(which == 0, g_ssSink[4], g_ssSink[5], g_ssSink[6]);
    // 0x69EBE / 0x6B423 / 0x6C4C3: the screen at 0x55C694 in EAX.
    g_out[which] = GetPickedCrashEvent(&g_picker);
    g_texts[which] = FormatCrashEventText(0, which - 1);   // 0x73D82 (index=EDX)
}
// esc483: the game's other Start sites (0x6A11C: flag 1 with -1, 0, 0; 0x6B3EC / 0x6B469: flag 0) from
// plain exports.
extern "C" __declspec(dllexport) void HarnessEntry2()
{
    g_screen.Start(true, -1, 0, 0);
}
extern "C" __declspec(dllexport) void HarnessEntry3(int a)
{
    g_screen.Start(false, a, g_ssSink[5], g_ssSink[6]);
}

// ---- the driver of screens_007.cpp until q2x (tools/filemerge.py) ----
void FeExitScreen();
void FeExitScreenWhenIdle();
extern "C" __declspec(dllexport) void HarnessEntry_screens_007(char *mode)
{
    // 0x2628C / 0x2A5C2: called from game-mode code, then a flag is set on the mode.
    if (!mode[0x54]) {
        FeExitScreen();
        mode[0x54] = 1;
    }
}
