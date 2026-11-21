// Harness driver for src/frontend/widgets/widgets_007.cpp.
#define SS_GLOBALS
#define SS_PLAY
#define SS_ALIGNED_CALLEE
#include "../screens/screen_standins.h"
// 0x1C6850 CFeTexDict::Alloc: this=ECX, layer=EAX, parent on the stack (ret 4); the real body, a leaf that
// clobbers ECX/EDX (0xE9DA0 reloads `this` before each call). (dds1: from ddc, replaces the SS_ALLOC sink stand-in)
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    CFeHeap *heap = m_layers[layer].blocks.heap;
    CFeBlockList *list = &m_layers[layer].blocks;
    CFeBlock *block = heap->freeList;
    if (block) {
        heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *used = list->used;
        block->next = used;
        if (used)
            used->prev = block;
        list->used = block;
    }
    CFeSpriteDef *s = (CFeSpriteDef *)(block + 1);
    *(int *)((char *)s + 0x38) = parent;
    return s;
}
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
// 0x1C68C0 FeFree out of line (mem=EAX, layer=ECX, this on the stack, ret 4).
void CFeTexDict::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    FreeInline(mem, layer);
}
void *volatile g_wEscape[] = { &g_feTexDict.m_textureId, &g_font, &g_feTextLimit, &g_feTextLimitNarrow, &g_feListColour };
C_vt_003AB520 g_w520Keep;     // keeps the vtable (Release keeps this=ECX)
// Globals of 0xEA220 C_vt_003AB520::Slot0 (the goal list's per-frame update) and its callee.
#include "audio/sfxplayer.h"
float g_fe_557A60;
float g_fe_571B78, g_fe_571B7C, g_fe_571B00, g_fe_571B20, g_fe_571ADC, g_fe_571B60, g_fe_571BAC;
#include "gamemodes/racestats.h"
#include "frontend/fetitle.h"
bool g_savedGoalMet[kNumGoals];
CTexture *g_feTexture46468C[4];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_571B78, g_fe_571B7C, g_fe_571BAC, g_fe_571ADC, g_fe_571B00, g_fe_571B60, g_fe_571B20
// esc312: re-escaped g_fe_557A60 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_upEscape[] = { g_savedGoalMet, g_feTexture46468C, &g_feScreenPhase, &g_fe_557A60 };
// 0x142480 CSfxPlayer::Func_142480: this=EAX, calls out.
void CSfxPlayer::Func_142480() { g_ssSink[21] = (int)this; g_ssClob(); }
// 0x1C1740 CGt2dFrame::FreeChildren (real body: the game inlines one level into 0xEA640).
inline void CGt2dFrame::FreeChildren()
{
    for (CFeBlock *k = kids.used; k; k = k->next)
        ((CGt2dFrame *)(k + 1))->FreeChildren();
    CFeBlock *head = kids.used;
    if (head) {
        CFeBlock *last = head;
        while (last->next)
            last = last->next;
        last->next = kids.heap->freeList;
        if (last->next)
            last->next->prev = last;
        kids.heap->freeList = head;
        kids.used = 0;
    }
}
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
float g_fe_571AD4, g_fe_571B44, g_fe_571AEC, g_fe_571BD0, g_fe_571BD4;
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
UTF16 g_feRowNames[5][9];
const int g_modeTextIds3[20] = { 0xB3D, 0xB3E, 0xB3F, 0xB40, 0xB41, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
CVec4 g_fePanelColourA, g_fePanelColourB;
float g_fe_571BE4;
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
// 0x1C5F40: c0=ECX, six on the stack (ret 0x18), `and esp,-16` frame.
void __fastcall SetupGradientRect(const CVec4 *c0, CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot,
                                  const CVec2 *size, const CVec4 *c1, int style)
{
    CONV_STACK(spr);
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(size);
    CONV_STACK(c1);
    CONV_STACK(style);
    ALIGN_NEED();
    g_lsSink[6] <<= (int)c0;
    g_lsSink[7] = (int)spr + (int)anchor + (int)pivot + (int)size + (int)c1 + style;
    g_ssClob();
}
// 0xB52A0 CFeBarSprite::Setup: this=ESI, outer=EDI, five on the stack (ret 0x14). Callee of FeListUpdate (0xEC2E0).
static volatile int g_flSink[4];
CVec4 g_fePanelColourWide;                 // 0x005579D0
void CFeBarSprite::Setup(const CVec2 *anchorP, const CVec2 *pivotP, const CVec2 *sizeP, const CVec4 *centre,
                         float frac, const CVec4 *outerCol)
{
    CONV_STACK(anchorP);
    CONV_STACK(pivotP);
    CONV_STACK(sizeP);
    CONV_STACK(centre);
    CONV_STACK(frac);
    g_ssClob();
    g_flSink[0] = (int)anchorP + (int)pivotP + (int)sizeP + (int)centre + (int)frac;
    this->colour.x = outerCol->x;
    this->colour.y = outerCol->y;
    this->colour.z = outerCol->z;
    this->colour.w = outerCol->w;
}
void *volatile g_flEscape[] = { &g_fePanelColourWide };

// 0x1C0F50: font=EDI, text=EDX, XMM0; a leaf that keeps XMM2 (the real shape).
__declspec(noinline) float HudFontTextWidth(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}

// 0x1C32C0: this on the stack, size=EAX, pivot=ECX, then data, anchor, colour on the stack (ret 0x10).
void CFeSpriteDef::SetupAnchoredRect(const void *data, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot, const CVec2 *size)
{
    CONV_STACK_THIS();
    CONV_STACK(data);
    CONV_STACK(anchor);
    CONV_STACK(colour);
    g_ssSink[3] = (int)size;
    g_ssSink[15] = (int)pivot;
    SS_ALIGNED_FRAME();
    g_ssSink[4] = (int)data;
    g_ssSink[5] = (int)anchor;
    g_ssSink[6] = (int)colour;
    g_ssSink[7] = (int)this;
}

// esc512: XMM0-7 clobbers at the end of the real IntToWStr cost 0xEAC60 437 -> 478 here; esc514's `extern inline`
// IntToWStr (src, a COMDAT: clobber-all) leaves it at 437.
#include "../../../src/cg1/string/string_001.cpp"
CVec4 g_feWhite;
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_ssSink[11] = (int)spr; }
#include "../../../src/net/net_004.cpp"

// 0x1C3380: text and out on the stack, index=EDI, ret 8; returns out (8-aligned frame in the game).
#include "fetextcharpos_real.h"     // esc186: the real leaf body (was a g_ssClob stand-in)
// 0x1C34A0: out=EAX, index=EDX, text on the stack, ret 4; returns out.
CVec2 * __stdcall FeTextCharSize(CFeSpriteDef *text, CVec2 *out, int index)
{
    CONV_STACK(text);
    ALIGN_NEED();
    g_ssSink[28] <<= g_ssSink[29];      // busy ECX: index takes EDX
    g_ssSink[30] = index;
    out->x = (float)index;
    out->y = (float)g_ssSink[31] + *(const float *)((const char *)text + 0x10);
    return out;
}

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
float g_hudGridRight, g_hudGridLeft;    // 0x54F374, 0x54F394
struct CHudSprite;
void DrawSplitBar(CHudSprite *spr, void *ctx) { g_ssSink[18] = (int)spr; }    // 0x48430 (address only)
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

void Draw2DSprite(CFeSprite *spr, void *ctx) { g_ssSink[26] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"
CTexDict *g_feTextures;
// 0x2DDF0 CTexDict::Find: this=ESI, name on the stack (ret 4).
CTexture *CTexDict::Find(const char *name)
{
    CONV_STACK(name);
    g_ssSink[12] = (int)name;
    g_ssClob();
    g_ssSink[13] = count;
    return entries[g_ssSink[13]].tex;
}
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
int g_feArrowsEnabled;                                    // 0x4A1D70
CVec2 g_fe_4A34C0, g_fe_4A34C8, g_fe_4085A0, g_fe_4085A8, g_fe_4085B0, g_fe_4085B8, g_fe_4085C0;
// esc336: g_feArrowsEnabled escaped again (esc305 had removed it as DIRECT-RW; 0xECB60 went 80 -> 93 without it).
void *volatile g_ecbEscape[] = { &g_feArrowsEnabled, &g_fe_4A34C0, &g_fe_4A34C8, &g_fe_4085A0, &g_fe_4085A8,
                                 &g_fe_4085B0, &g_fe_4085B8, &g_fe_4085C0 };
static CFeSpriteDef *g_ecbSprites[8];
__declspec(noinline) void EcbCaller(int a, int flag)
{
    SS_ALIGNED_FRAME();
    CVec2 size(g_ssF[0], 256.0f);
    CVec2 anchor(g_ssF[1], 128.0f);
    CVec2 pivot(0.0f, 0.0f);
    g_widgetMgr.m_w49D0.Func_ECB60(a, &anchor, &size, &pivot, flag != 0, g_eceList, g_ecbSprites);
}

__declspec(noinline) void EcbCaller2(int a, int flag)
{
    SS_ALIGNED_FRAME();
    CVec2 size(g_ssF[2], 200.0f);
    CVec2 anchor(g_ssF[3], 64.0f);
    CVec2 pivot(0.5f, 0.5f);
    g_widgetMgr.m_w49D0.Func_ECB60(a + 1, &anchor, &size, &pivot, flag == 0, g_eceList, g_ecbSprites);
}

// Globals of 0xEBE20 (the goal-selector row builder).
float g_fe_571B2C, g_fe_571BEC, g_fe_571B24, g_fe_571BA4;
float g_fe_4084C8, g_fe_4084CC;
// w49ad: the pitch 0x571BA4 is escaped: the game reads it from memory in 0xEBE20's loop (`mulss xmm0,[0x571ba4]`)
// while `left` (0x571B24, a local declared in the loop body) stays hoisted in XMM7; escaping 0x571B24 instead
// (esc404) reversed the two (224 -> 141 with the in-loop locals).
void *volatile g_ebeEscape[] = { &g_fe_571BA4 };
float g_fe_571AA8, g_fe_571B94, g_fe_571B64, g_fe_571AD0, g_fe_4084C0, g_fe_4084C4;     // 0xEB5E0
CVec4 g_fe_4084F0;
CFont *g_fontSmall;
extern "C" CTexture *g_arrowStorage[32];
CTexture *g_arrowStorage[32];
#pragma comment(linker, "/alternatename:?g_feArrowTexture@@3PAUCTexture@@A=_g_arrowStorage")
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { g_ssSink[24] = (int)spr + (int)ctx; }static const unsigned short *g_ebeTexts[5];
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
    g_ssSink[8] = (int)FeFitText(row, g_table, 0, g_text);
    g_ssSink[9] = (int)FeFitText(row, g_table, 1, g_text);
    g_widgetMgr.m_w49D0.Func_ED140();       // 0x7561b: mov ecx, g_widgetMgr+0x49d0
    BoxCaller1(flag);
    BoxCaller2(flag);
    EcaCaller();
    EceCaller(row, flag);
    CallIconBox();
}
