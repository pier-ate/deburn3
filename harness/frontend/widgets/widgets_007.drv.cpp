// Harness driver for src/frontend/widgets/widgets_007.cpp.
#define SS_GLOBALS
#define SS_PLAY
#define SS_ALIGNED_CALLEE
#include "../screens/screen_standins.h"
#include "widgets_007.febar.inc"      // w52b: 0xB52A0 CFeBarSprite::Setup, the real body, linked before the TU
// CFeTexDict::Alloc 0x1C6850, Free 0x1C68C0 and SetupGradientRect 0x1C5F40: widgets_007.r2d6.cpp (j1x: the real render2d_006.cpp).
#include "frontend/fetextfit.h"
#include "frontend/febar.h"
#include "cg1/fenode.h"
#include "net/fesprites.h"
#include "render/eatrax.h"
#include "common/pin.h"
#include "../../../src/cg1/valuedb/valuedb_001.cpp"      // 0x1AECC0 CgsIDToString (buf=EDI)
#include "track/texdict.h"
#include "frontend/fedraw.h"
#include "frontend/fesprite.h"

CFont *g_font;
CVec4 g_feListColour;
// g_feTextLimit: defined in src/frontend/widgets/widgets_007.cpp (tools/datadefs.py)
// g_feTextLimitNarrow: defined in src/frontend/widgets/widgets_007.cpp (tools/datadefs.py)
int g_feSelectSink;
void *volatile g_wEscape[] = { &g_feTexDict.m_textureId, &g_font, &g_feTextLimit, &g_feTextLimitNarrow, &g_feListColour };
C_vt_003AB520 g_w520Keep;     // keeps the vtable (Release keeps this=ECX)
// Globals of 0xEA220 C_vt_003AB520::Slot0 (the goal list's per-frame update) and its callee.
#include "audio/sfxplayer.h"
float g_fe_557A60;
extern float g_fe_571BAC;  extern float g_fe_571B7C;  extern float g_fe_571B78;  extern float g_fe_571B60;  extern float g_fe_571B20;  extern float g_fe_571B00;  extern float g_fe_571ADC;
#include "gamemodes/racestats.h"
#include "frontend/fetitle.h"
bool g_savedGoalMet[kNumGoals];
CTexture *g_feArrowTexture[32];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_571B78, g_fe_571B7C, g_fe_571BAC, g_fe_571ADC, g_fe_571B00, g_fe_571B60, g_fe_571B20
// esc312: re-escaped g_fe_557A60 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_upEscape[] = { g_savedGoalMet, g_feTexture46468C, &g_feScreenPhase, &g_fe_557A60 };
// 0x142480 CSfxPlayer::Func_142480: this=EAX, calls out.
void CSfxPlayer::Func_142480() { g_ssSink[21] = (int)this; g_ssClob(); }
// 0x1C1740 CGt2dFrame::FreeChildren: the real render2d_005.cpp, out of line as in the link; the level the game
// expands into 0xEA640 is written out in FreeRootNodeInline, i5x.
typedef void (CGt2dFrame::*PFN_FreeKids7)();
PIN_METHOD(CGt2dFrame, FreeChildren, PFN_FreeKids7);
void CB3TableComponent::Slot0(int arg) {}
void CB3TableComponent::Release() {}
// 0xED140 is also vtable slot 1 (Release): it keeps the declared thiscall.
typedef void (CB3TableComponent::*PFN_ED140)();
PIN_METHOD(CB3TableComponent, Func_ED140, PFN_ED140);

// Stand-ins for the callees of 0xEAA10 C_vt_003AB520::Select (now defined in src).
char g_feCameraTarget[16];
CVec4 g_fe_5578B0, g_feColourSelected;
extern float g_fe_571B44;  extern float g_fe_571AEC;  extern float g_fe_571AD4;
extern CVec2 g_fe_571BD0;                      // 0x00571BD0 (f42i: one CVec2, was two floats)
CVec2 g_fe_4084B0(256.0f, 40.0f);       // 0x004084B0 (f42i: the .data pair, was one float)
void *volatile g_selEscape[] = { g_feCameraTarget, &g_fe_5578B0, &g_feColourSelected };
void FeDrawListBar(CFeSpriteDef *spr, void *ctx) { g_ssSink[20] = (int)spr + (int)ctx; }
// 0xEAC60 FeListScroll is now real source (src/frontend/widgets/widgets_007.cpp); its callees and data follow.
#include "assets/vehicledb.h"
#include "assets/events.h"
#include "frontend/fetext.h"
#include "game/savegame.h"
static volatile int g_lsSink[8];
static volatile float g_lsF;
SGameProgress g_progress;
extern const UTF16 g_defaultRecordName[5];
extern const int g_modeTextIds3[20];
const UTF16 g_defaultRecordName[5] = { '#', '@', '|', '^', 0 };
extern UTF16 g_feRowNames[][9];
extern const int g_modeTextIds3[];
CVec4 g_fePanelColourA, g_fePanelColourB;
extern float g_fe_571BE4;
UTF16 g_thousandSep = ',';
UTF16 g_minusSign = '-';
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_571BE4
void *volatile g_lsEscape[] = { &g_progress, g_feRowNames, &g_fePanelColourA, &g_fePanelColourB };
// 0x157720 / 0x158640 (cdecl, CgsID by value on the stack).
int FindVehicleIndex(CgsID id) { g_lsSink[0] = (int)id + (int)(id >> 32); g_ssClob(); return g_lsSink[1]; }   // w49t: both halves (game stack[+4,+8])
int FindTrackIndex(CgsID id) { g_lsSink[2] = (int)id + (int)(id >> 32); g_ssClob(); return g_lsSink[3]; }
// 0x63FD0 (seconds=XMM0, out on the stack), 0x640B0 (out=EAX, metres on the stack).
void FormatTime(UTF16 *out, float seconds) { CONV_STACK(out); g_lsSink[4] = (int)out; g_lsF = seconds; g_ssClob(); }
void FormatDistance(UTF16 *out, float metres) { CONV_STACK(metres); g_lsSink[5] = (int)out; g_lsF = metres; g_ssClob(); }
// 0xB52A0 CFeBarSprite::Setup (this=ESI, outer=EDI, five on the stack, ret 0x14; callee of FeListUpdate 0xEC2E0): w52b
// the real matched body (widgets_007.febar.cpp) replaces the stand-in, which left ESI/EDI untouched, so the caller kept
// `edi = 0x5579D0` across the calls where the game reloads it before every one.
CVec4 g_fePanelColourWide;                 // 0x005579D0
void *volatile g_flEscape[] = { &g_fePanelColourWide };

// HudFontTextWidth 0x1C0F50, SetupAnchoredRect 0x1C32C0, FeTextCharPos 0x1C3380, FeTextCharSize 0x1C34A0 and the image
// and text draws: widgets_007.r2d5.cpp (j1x: the real render2d_005.cpp).

// esc512: XMM0-7 clobbers at the end of the real IntToWStr cost 0xEAC60 437 -> 478 here; esc514's `extern inline`
// IntToWStr (src, a COMDAT: clobber-all) leaves it at 437.
#include "../../../src/cg1/string/string_001.cpp"
CVec4 g_feWhite;
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_ssSink[11] = (int)spr; }
#include "../../../src/net/net_004.cpp"

static unsigned short g_table[40][9];
static const unsigned short g_text[] = { 'a', 'b', 0 };

// The two original callers (0x9CE2B, 0xA9F32) hold CVec2 locals: aligned frames.
__declspec(noinline) void BoxCaller1(int flag)
{
    SS_ALIGNED_FRAME();
    CVec2 anchor(g_ssF[0], g_ssF[1]);
    CVec2 pivot(g_ssF[2], g_ssF[3]);
    CVec2 size(g_ssF[4], g_ssF[5]);
    g_widgetMgr.m_w49D0.Func_ED090(true, &anchor, &pivot, &size, &g_table, flag != 0);
}
__declspec(noinline) void BoxCaller2(int flag)
{
    SS_ALIGNED_FRAME();
    CVec2 anchor(g_ssF[6], g_ssF[7]);
    CVec2 pivot(g_ssF[8], g_ssF[9]);
    CVec2 size(g_ssF[10], g_ssF[11]);
    g_widgetMgr.m_w49D0.Func_ED090(true, &anchor, &pivot, &size, &g_text, flag != 0);
}

// The original callers (0x9FC20, 0xABD70, 0xB08A0) pass four pointers on the stack.
static CVec2 g_ecaA, g_ecaB, g_ecaC;
__declspec(noinline) void EcaCaller()
{
    SS_ALIGNED_FRAME();
    g_widgetMgr.m_w49D0.Func_ECA20(&g_ecaA, &g_ecaB, &g_ecaC, &g_table);
}

// 0xECE60: the original caller (0xAE800) holds CVec2 locals (aligned frame), list in EAX.
// DrawSplitBar 0x48430 (address only) and g_hudGridLeft / Right: widgets_007.splitbar.cpp (the real render_026.cpp)
static CFeSpriteDef *g_eceSprites[8];
static const void *volatile g_eceList = g_table;
__declspec(noinline) void EceCaller(int a, int b)
{
    SS_ALIGNED_FRAME();
    CVec2 anchor(g_ssF[0], 256.0f);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 size(g_ssF[2], 272.0f);
    g_widgetMgr.m_w49D0.Func_ECE60(g_eceList, &anchor, &pivot, &size, a, g_eceSprites);
}

CTexDict *g_feTextures;
// 0x2DDF0 CTexDict::Find: widgets_007.texdict.cpp (the real track_006.cpp).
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
CVec2 g_fe_4085A0, g_fe_4085A8, g_fe_4085B0, g_fe_4085B8, g_fe_4085C0;  extern CVec2 g_fe_4A34C8;  extern CVec2 g_fe_4A34C0;
// j1x: g_feArrowsEnabled is not escaped (nor is it in the link): with the real render2d bodies 0xECB60 matches without it.
void *volatile g_ecbEscape[] = { &g_fe_4A34C0, &g_fe_4A34C8, &g_fe_4085A0, &g_fe_4085A8,
                                 &g_fe_4085B0, &g_fe_4085B8, &g_fe_4085C0 };
static CFeSpriteDef *g_ecbSprites[8];
__declspec(noinline) void EcbCaller(int a, int flag)
{
    SS_ALIGNED_FRAME();
    CVec2 size(g_ssF[0], 256.0f);
    CVec2 anchor(g_ssF[1], 128.0f);
    CVec2 pivot(0.0f, 0.0f);
    g_widgetMgr.m_w49D0.Func_ECB60(&anchor, &size, a, &pivot, flag != 0, g_eceList, g_ecbSprites);
}

__declspec(noinline) void EcbCaller2(int a, int flag)
{
    SS_ALIGNED_FRAME();
    CVec2 size(g_ssF[2], 200.0f);
    CVec2 anchor(g_ssF[3], 64.0f);
    CVec2 pivot(0.5f, 0.5f);
    g_widgetMgr.m_w49D0.Func_ECB60(&anchor, &size, a + 1, &pivot, flag == 0, g_eceList, g_ecbSprites);
}

// Globals of 0xEBE20 (the goal-selector row builder).
extern float g_fe_571BEC;  extern float g_fe_571BA4;  extern float g_fe_571B2C;  extern float g_fe_571B24;
CVec2 g_fe_4084C0, g_fe_4084C8;
// w49ad: the pitch 0x571BA4 is escaped: the game reads it from memory in 0xEBE20's loop (`mulss xmm0,[0x571ba4]`)
// while `left` (0x571B24, a local declared in the loop body) stays hoisted in XMM7; escaping 0x571B24 instead
// (esc404) reversed the two (224 -> 141 with the in-loop locals).
// i7t: not escaped any more: with the loop as it is written now 0xEBE20 is 45 with the escape and 31 without it, which
// is its score in the whole-program link too.
extern float g_fe_571B94;  extern float g_fe_571B64;  extern float g_fe_571AD0;  extern float g_fe_571AA8;     // 0xEB5E0
CVec4 g_fe_4084F0;
CFont *g_fontSmall;
static const unsigned short *g_ebeTexts[5];
// 0xEAC60 calls it as (page=ECX, w, 5, texts) with the text array in its own frame.
static __declspec(noinline) void EbeCaller(int page)
{
    Func_EBE20(page, &g_widgetMgr.m_w5B58, 5, g_ebeTexts);
}

// 0xEAC60 calls 0xEB5E0 as (titles=EAX, 3=EDX, w, 5, four local arrays, 0) with the arrays in its frame.
extern const CgsID g_carIds[67] = { 1 };    // 0x39FC90
void __stdcall Func_EB5E0(int count, C_vt_003AB520 *w, int rows, const unsigned short *const *cellA,
                          const unsigned short *const *cellB, const int *carIdx, const int *frames,
                          const unsigned short *const *texts, const unsigned short *const *titles);
static __declspec(noinline) void Eb5CallerA(int row)
{
    const unsigned short *titles[3] = { g_ebeTexts[0], g_ebeTexts[1], g_ebeTexts[2] };
    const unsigned short *cellA[5] = { g_ebeTexts[0], g_ebeTexts[1], g_ebeTexts[2], g_ebeTexts[3], g_ebeTexts[4] };
    const unsigned short *cellB[5] = { g_ebeTexts[4], g_ebeTexts[3], g_ebeTexts[2], g_ebeTexts[1], g_ebeTexts[0] };
    int carIdx[5] = { row, row + 1, row + 2, row + 3, row + 4 };
    int frames[5] = { row - 1, row - 2, row - 3, row - 4, row - 5 };
    Func_EB5E0(3, &g_widgetMgr.m_w5B58, 5, cellA, cellB, carIdx, frames, 0, titles);
}

// Release 0xEA640 has four game sites, all `mov ecx, 0x555A88` (0x80831, 0x80AA4, 0x80AEA, jmp 0x80BBE):
// a second driver site, the tail-jump one (esc156).
__declspec(noinline) void ReleaseTailSite()
{
    g_widgetMgr.m_w5B58.C_vt_003AB520::Release();
}

extern "C" __declspec(dllexport) void HarnessEntry(int row, int flag)
{
    Eb5CallerA(row);
    EbeCaller(row);
    EcbCaller(row, flag);
    EcbCaller2(flag, row);
    g_widgetMgr.m_w5B58.Setup(row, flag, row + 1, flag - 1, row & 1, flag + 7);
    g_widgetMgr.m_w5B58.SelectPrev();
    g_widgetMgr.m_w5B58.SelectNext();
    { static C_vt_003AB520 *volatile s_vp = &g_widgetMgr.m_w5B58; s_vp->Slot0(flag); }   // esc675: virtual slot 0 (the game has no direct caller)
    g_widgetMgr.m_w5B58.C_vt_003AB520::Release();    // 0x80831: mov ecx, g_widgetMgr+0x5b58
    ReleaseTailSite();
    g_ssSink[8] = (int)FeFitText(g_table, row, 0, g_text);
    g_ssSink[9] = (int)FeFitText(g_table, row, 1, g_text);
    g_widgetMgr.m_w49D0.Func_ED140();       // 0x7561b: mov ecx, g_widgetMgr+0x49d0
    BoxCaller1(flag);
    BoxCaller2(flag);
    EcaCaller();
    EceCaller(row, flag);
    CallIconBox();
}
