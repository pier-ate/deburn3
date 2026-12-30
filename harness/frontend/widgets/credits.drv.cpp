// Harness driver for src/frontend/widgets/credits.cpp.
#define FE_W3B_SET
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#define FE_WIDGETMGR
#include "core/inobject.h"
#include "core/textbank.h"
#include "frontend/scrollbar.h"
#include "widget_standins.h"
#include "cg1/fenode.h"
#include "common/align.h"

struct SCreditLine { unsigned short id, style; };
extern SCreditLine g_creditLines[];
#define g_creditsMovieTime IN_OBJECT(g_game, 0x2d094, unsigned int *)  // 0x4D4234
void *volatile g_esc518[] = { &g_creditsMovieTime, &g_frontEndShared.m_spritePool.m_rootNode, g_creditLines };

// 0xC36F0 is the real function in src/ now (p480).
// 0xC3E90 (this=EBX, style=EAX, id on the stack, ret 4) is the real body in src (esc76; FePlaceSideBySide 0xC40C0
// keeps its `and esp,-8` since it stores CVec2 temporaries). Its data and callees (SetImage 0x1C19A0 is the real body):
CFeUVRect g_iconRects[9];               // 0x005576B0
void *volatile g_esc518b[] = { &g_frontEndShared, &g_textBank, g_iconRects, &g_feLogoTexture, &g_frontEndShared.m_white };
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[12] = (int)spr + (int)ctx; }
#include "frontend/widgets/fe_setimage.h"
void CGt2dFrame::FreeChildren() { g_feSink[7] = (int)this; g_feClob(); }    // 0x1C1740: this=ECX
void FePlaceSideBySide(CGt2dFrame *a, CGt2dFrame *b);

typedef void (CGt2dFrame::*PFN_FreeKids)();
PIN_METHOD(CGt2dFrame, FreeChildren, PFN_FreeKids);

CB3CreditsComponent g_w518;

// The game's ShowNextAward functions call 0xC3370 aligned with `xor al,al; mov ecx,0x5574b0`.
static __declspec(noinline) void ResetW518()
{
    g_feSink[0] = g_w518.Prepare(false);
    AlignNeedLeaf0();
}
// A provider for ResetW518 (NEED: it calls the W 0xC3370), so ResetW518 is AE and aligns its call.
static __declspec(noinline) void ResetW518Provider()
{
    ALIGN_PROVIDER();
    ResetW518();
}

extern "C" __declspec(dllexport) int HarnessEntry(int arg, CGt2dFrame *a, CGt2dFrame *b)
{
    CFeWidget *w = &g_w518;
    ResetW518Provider();
    // 0xC3D00 keeps its stdcall stack parameter in the game (0xC36F0 pushes w) and is entered aligned, so its
    // calls to 0xC3E90 (this=EBX) are aligned: its address is taken from an aligned helper (R7c), not in data.
    ALIGN_TAKE(g_alignTaken = (void *)&AddNextCreditsLine);
    w->UpdateFrame(arg);
    w->Release();
    g_w518.NextSprite();
    FePlaceSideBySide(a, b);
    return g_w518.IsDone();
}
