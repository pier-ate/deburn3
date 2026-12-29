// Harness driver for src/frontend/widgets/recordlist.cpp.
#define SS_GLOBALS
#define SS_PLAY
#define SS_ALIGNED_CALLEE
extern const float g_k3A1A00 = 120.0f;      // 0x003A1A00 (q37x: race/placement.cpp has it, no longer recordlist.cpp)
#include "../screens/screen_standins.h"
#include "recordlist.febar.inc"       // w52b: 0xB52A0 CFeBarSprite::Setup, the real body, linked before the TU
// CFeSpritePool::Alloc 0x1C6850, Free 0x1C68C0 and SetupGradientRect 0x1C5F40: recordlist.r2d6.cpp (j1x: the real batch2d.cpp).
#include "frontend/fetextfit.h"
#include "frontend/febar.h"
#include "cg1/fenode.h"
#include "frontend/barsprites.h"
#include "render/eatrax.h"
#include "common/pin.h"
#include "../../../src/cg1/valuedb/cgsid.cpp"            // 0x1AECC0 CgsIDToString (buf=EDI)
#include "track/texdict.h"
#include "frontend/fedraw.h"
#include "frontend/fesprite.h"
#include "render/graphicsmgr.h"

CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
// g_feTextLimit: defined in src/frontend/widgets/recordlist.cpp (tools/datadefs.py)
// g_feTextLimitNarrow: defined in src/frontend/widgets/recordlist.cpp (tools/datadefs.py)
int g_feSelectSink;
void *volatile g_wEscape[] = { &g_frontEndShared.m_spritePool.m_rootNode, &g_graphicsManager.m_font,&g_frontEndShared.m_black };
CB3TabbedDisplayComponent g_w520Keep;     // keeps the vtable (Release keeps this=ECX)
// Globals of 0xEA220 CB3TabbedDisplayComponent::UpdateFrame (the goal list's per-frame update) and its callee.
#include "audio/sfxplayer.h"

#include "gamemodes/racestats.h"
#include "frontend/fetitle.h"
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_571B78, g_fe_571B7C, g_fe_571BAC, g_fe_571ADC, g_fe_571B00, g_fe_571B60, g_fe_571B20
// esc312: re-escaped g_frontEndShared.m_progress (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_upEscape[] = { g_medalTextures, &g_frontEndShared.m_phase, &g_frontEndShared.m_progress };
// 0x142480 CSfxPlayer::PlayTickBox: this=EAX, calls out.
void CSfxPlayer::PlayTickBox() { g_ssSink[21] = (int)this; g_ssClob(); }
// 0x1C1740 CGt2dFrame::FreeChildren: the real sprites.cpp, out of line as in the link; the level the game
// expands into 0xEA640 is written out in FreeRootNodeInline, i5x.
typedef void (CGt2dFrame::*PFN_FreeKids7)();
PIN_METHOD(CGt2dFrame, FreeChildren, PFN_FreeKids7);
void CB3TableComponent::UpdateFrame(int arg) {}
void CB3TableComponent::Release() {}
// 0xED140 is also vtable slot 1 (Release): it keeps the declared thiscall.
typedef void (CB3TableComponent::*PFN_ED140)();
PIN_METHOD(CB3TableComponent, DoRelease, PFN_ED140);

// Stand-ins for the callees of 0xEAA10 CB3TabbedDisplayComponent::Select (now defined in src).

// 0x00571BD0 (f42i: one CVec2, was two floats)
CVec2 g_fe_4084B0(256.0f, 40.0f);       // 0x004084B0 (f42i: the .data pair, was one float)
void *volatile g_selEscape[] = { &g_frontEndShared.m_white, &g_frontEndShared.m_colour30, &g_frontEndShared.m_selected };
void FeDrawListBar(CFeSpriteDef *spr, void *ctx) { g_ssSink[20] = (int)spr + (int)ctx; }
// 0xEAC60 BuildPage is now real source (src/frontend/widgets/recordlist.cpp); its callees and data follow.
#include "assets/progressiondata.h"
#include "assets/events.h"
#include "frontend/fetext.h"
#include "game/savegame.h"
static volatile int g_lsSink[8];
static volatile float g_lsF;
SGameProgress g_progress;
extern const int g_takedownTargetTextIds[20];
UTF16 g_defaultRecordName[5] = { '#', '@', '|', '^', 0 };
extern UTF16 g_feRowNames[][9];
extern const int g_takedownTargetTextIds[];

UTF16 g_thousandSep = ',';
UTF16 g_minusSign = '-';
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_571BE4
void *volatile g_lsEscape[] = { &g_progress, g_feRowNames, &g_frontEndShared.m_panelA, &g_frontEndShared.m_panelB };
// 0x157720 / 0x158640 (cdecl, CgsID by value on the stack).
int FindCrashEventIndex(CgsID id) { g_lsSink[0] = (int)id + (int)(id >> 32); g_ssClob(); return g_lsSink[1]; }   // w49t: both halves (game stack[+4,+8])
int FindTrackIndex(CgsID id) { g_lsSink[2] = (int)id + (int)(id >> 32); g_ssClob(); return g_lsSink[3]; }
// 0x63FD0 (seconds=XMM0, out on the stack), 0x640B0 (out=EAX, metres on the stack).
void FormatTime(UTF16 *out, float seconds) { CONV_STACK(out); g_lsSink[4] = (int)out; g_lsF = seconds; g_ssClob(); }
void FormatDistance(UTF16 *out, float metres) { CONV_STACK(metres); g_lsSink[5] = (int)out; g_lsF = metres; g_ssClob(); }
// 0xB52A0 CFeBarSprite::Setup (this=ESI, outer=EDI, five on the stack, ret 0x14; callee of DrawListConnectorLines 0xEC2E0): w52b
// the real matched body (recordlist.febar.cpp) replaces the stand-in, which left ESI/EDI untouched, so the caller kept
// `edi = 0x5579D0` across the calls where the game reloads it before every one.
void *volatile g_flEscape[] = { &g_frontEndShared.m_panelWide };

// HudFontTextWidth 0x1C0F50, SetupAnchoredRect 0x1C32C0, FeGridLinePos 0x1C3380, FeGridLineSize 0x1C34A0 and the image
// and text draws: recordlist.r2d5.cpp (j1x: the real sprites.cpp).

// esc512: XMM0-7 clobbers at the end of the real IntToWStr cost 0xEAC60 437 -> 478 here; esc514's `extern inline`
// IntToWStr (src, a COMDAT: clobber-all) leaves it at 437.
#include "../../../src/cg1/string/wstring.cpp"
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_ssSink[11] = (int)spr; }
#include "../../../src/frontend/render/panelexsprite.cpp"

static unsigned short g_table[40][9];
static const unsigned short g_text[] = { 'a', 'b', 0 };

// The two original callers (0x9CE2B, 0xA9F32) hold CVec2 locals: aligned frames.
__declspec(noinline) void BoxCaller1(int flag)
{
    SS_ALIGNED_FRAME();
    CVec2 anchor(g_ssF[0], g_ssF[1]);
    CVec2 pivot(g_ssF[2], g_ssF[3]);
    CVec2 size(g_ssF[4], g_ssF[5]);
    g_widgetMgr.m_table.Prepare(true, &anchor, &pivot, &size, (const CFeGrid *)&g_table, flag != 0);
}
__declspec(noinline) void BoxCaller2(int flag)
{
    SS_ALIGNED_FRAME();
    CVec2 anchor(g_ssF[6], g_ssF[7]);
    CVec2 pivot(g_ssF[8], g_ssF[9]);
    CVec2 size(g_ssF[10], g_ssF[11]);
    g_widgetMgr.m_table.Prepare(true, &anchor, &pivot, &size, (const CFeGrid *)&g_text, flag != 0);
}

// The original callers (0x9FC20, 0xABD70, 0xB08A0) pass four pointers on the stack.
static CVec2 g_ecaA, g_ecaB, g_ecaC;
__declspec(noinline) void EcaCaller()
{
    SS_ALIGNED_FRAME();
    g_widgetMgr.m_table.PrepareSplitBackground(&g_ecaA, &g_ecaB, &g_ecaC, (const CFeGrid *)&g_table);
}

// 0xECE60: the original caller (0xAE800) holds CVec2 locals (aligned frame), list in EAX.
// DrawSplitBar 0x48430 (address only) and g_hudGridTop / Right: recordlist.splitbar.cpp (the real hudbar.cpp)
static CFeSpriteDef *g_eceSprites[8];
static CFeGrid *volatile g_eceList = (CFeGrid *)g_table;
__declspec(noinline) void EceCaller(int a, int b)
{
    SS_ALIGNED_FRAME();
    CVec2 anchor(g_ssF[0], 256.0f);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 size(g_ssF[2], 272.0f);
    g_widgetMgr.m_table.OpenHeadingAndBars(g_eceList, &anchor, &pivot, &size, a, g_eceSprites);
}

// 0x2DDF0 CTexDict::Find: recordlist.texdict.cpp (the real texdict.cpp).
void *volatile g_iconBoxEscape[] = { &g_feTextures };
// DrawFeIconBox (0xED280) is a draw callback: five stack arguments, reached through a pointer.
static void (*volatile g_iconBoxFn)(const CVec2 *, const CVec2 *, int, int, CFeIconBox *) = DrawFeIconBox;
static CVec2 g_iconPos, g_iconSize;
static CFeIconBox *g_iconBox;
static char g_iconXf[0x40];
static __declspec(noinline) void CallIconBox()
{
    g_iconBoxFn(&g_iconPos, &g_iconSize, 0, (int)g_iconXf, g_iconBox);
}

// 0xECB60 (p449_mix): callers hold CVec2 locals (aligned frame); a=EAX (0: no arrows), size=ECX.
extern int g_feArrowsEnabled;                                    // 0x4A1D70
static CFeSpriteDef *g_ecbSprites[8];
__declspec(noinline) void EcbCaller(int a, int flag)
{
    SS_ALIGNED_FRAME();
    CVec2 size(g_ssF[0], 256.0f);
    CVec2 anchor(g_ssF[1], 128.0f);
    CVec2 pivot(0.0f, 0.0f);
    g_widgetMgr.m_table.PrepareRowBackgrounds(&anchor, &size, a, &pivot, flag != 0, g_eceList, g_ecbSprites);
}

__declspec(noinline) void EcbCaller2(int a, int flag)
{
    SS_ALIGNED_FRAME();
    CVec2 size(g_ssF[2], 200.0f);
    CVec2 anchor(g_ssF[3], 64.0f);
    CVec2 pivot(0.5f, 0.5f);
    g_widgetMgr.m_table.PrepareRowBackgrounds(&anchor, &size, a + 1, &pivot, flag == 0, g_eceList, g_ecbSprites);
}

// Globals of 0xEBE20 (the goal-selector row builder).

CVec2 g_fe_4084C0, g_fe_4084C8;
// w49ad: the pitch 0x571BA4 is escaped: the game reads it from memory in 0xEBE20's loop (`mulss xmm0,[0x571ba4]`)
// while `left` (0x571B24, a local declared in the loop body) stays hoisted in XMM7; escaping 0x571B24 instead
// (esc404) reversed the two (224 -> 141 with the in-loop locals).
// i7t: not escaped any more: with the loop as it is written now 0xEBE20 is 45 with the escape and 31 without it, which
// is its score in the whole-program link too.
// 0xEB5E0

static const unsigned short *g_ebeTexts[5];
// 0xEAC60 calls it as (page=ECX, w, 5, texts) with the text array in its own frame.
static __declspec(noinline) void EbeCaller(int page)
{
    BuildTargetList(page, &g_widgetMgr.m_tabbedDisplay, 5, g_ebeTexts);
}

// 0xEAC60 calls 0xEB5E0 as (titles=EAX, 3=EDX, w, 5, four local arrays, 0) with the arrays in its frame.
extern const CgsID g_carIds[67] = { 1 };    // 0x39FC90
void __stdcall BuildRecordTable(int count, CB3TabbedDisplayComponent *w, int rows, const unsigned short *const *cellA,
                          const unsigned short *const *cellB, const int *carIdx, const int *frames,
                          const unsigned short *const *texts, const unsigned short *const *titles);
static __declspec(noinline) void Eb5CallerA(int row)
{
    const unsigned short *titles[3] = { g_ebeTexts[0], g_ebeTexts[1], g_ebeTexts[2] };
    const unsigned short *cellA[5] = { g_ebeTexts[0], g_ebeTexts[1], g_ebeTexts[2], g_ebeTexts[3], g_ebeTexts[4] };
    const unsigned short *cellB[5] = { g_ebeTexts[4], g_ebeTexts[3], g_ebeTexts[2], g_ebeTexts[1], g_ebeTexts[0] };
    int carIdx[5] = { row, row + 1, row + 2, row + 3, row + 4 };
    int frames[5] = { row - 1, row - 2, row - 3, row - 4, row - 5 };
    BuildRecordTable(3, &g_widgetMgr.m_tabbedDisplay, 5, cellA, cellB, carIdx, frames, 0, titles);
}

// Release 0xEA640 has four game sites, all `mov ecx, 0x555A88` (0x80831, 0x80AA4, 0x80AEA, jmp 0x80BBE):
// a second driver site, the tail-jump one (esc156).
__declspec(noinline) void ReleaseTailSite()
{
    g_widgetMgr.m_tabbedDisplay.CB3TabbedDisplayComponent::Release();
}

extern "C" __declspec(dllexport) void HarnessEntry(int row, int flag)
{
    Eb5CallerA(row);
    EbeCaller(row);
    EcbCaller(row, flag);
    EcbCaller2(flag, row);
    g_widgetMgr.m_tabbedDisplay.Init();
    g_widgetMgr.m_tabbedDisplay.Setup(row, flag, row + 1, flag - 1, row & 1, flag + 7);
    g_widgetMgr.m_tabbedDisplay.SelectPrev();
    g_widgetMgr.m_tabbedDisplay.SelectNext();
    { static CB3TabbedDisplayComponent *volatile s_vp = &g_widgetMgr.m_tabbedDisplay; s_vp->UpdateFrame(flag); }   // esc675: virtual slot 0 (the game has no direct caller)
    g_widgetMgr.m_tabbedDisplay.CB3TabbedDisplayComponent::Release();    // 0x80831: mov ecx, g_widgetMgr+0x5b58
    ReleaseTailSite();
    g_ssSink[8] = (int)FeFitText(g_table, row, 0, g_text);
    g_ssSink[9] = (int)FeFitText(g_table, row, 1, g_text);
    g_widgetMgr.m_table.DoRelease();       // 0x7561b: mov ecx, g_widgetMgr+0x49d0
    BoxCaller1(flag);
    BoxCaller2(flag);
    EcaCaller();
    EceCaller(row, flag);
    CallIconBox();
}
