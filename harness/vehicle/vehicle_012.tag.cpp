// Stand-ins and data for DrawTagSprite 0x18F060 (p450_play). Conventions follow the callee list in
// build/ctxpack_p450_play.md; the bodies only keep LTCG from folding the calls.
#include "common/pin.h"
#include "core/conv.h"
#include "core/matrix.h"
#include "cg1/twod.h"
#include "cg1/fenode.h"
#include "frontend/feicons.h"
#include "hud/hudwidget.h"
#include "render/graphicsmgr.h"
#include "score/combo.h"
#include "game/racers.h"
#include "app/racetask.h"

static volatile int g_tagSink;
static void TagClob() { g_tagSink++; }
static void (*volatile g_tagFp)() = TagClob;

float g_tagRangeA = 300.0f;             // 0x0060E540
float g_tagRangeB = 300.0f;             // 0x0060E560
bool  g_fe_5A3759;                      // 0x005A3759
CB3HUDManager g_hudManager;
CFont *g_font;                          // 0x004D6180
CGraphicsManager g_graphicsManager;     // 0x004D6170
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_tagRangeA, g_tagRangeB
void *volatile g_tagEscape[] = { &g_fe_5A3759, &g_font, &g_graphicsManager, &g_hudManager.textColour, &g_hudManager.white, &g_hudManager.colourLo };

// esc676: Set2DTexelBias = the real render2d_006.cpp body (r2d6 case file).
// esc100: 0x1C7C90 in the game's order (pts stored first = EAX, colour pinned to ECX by a shift count).
int g_flatColourShift;
static volatile int g_tagStrip;
// esc676: Draw2DStrip = the real render2d_006.cpp body (r2d6 case file).
// esc358: render_010.fold.cpp's SAME form (rects=EAX, colour=ECX): read through the pointers, no `g_tagSink +=`
// (the volatile read-modify-write takes EAX as its scratch and pushes the params to ECX/EDX).
static volatile int g_tagFlat, g_tagMet, g_tagEvent;
// esc676: Draw2DFlatRects = the real render2d_006.cpp body (r2d6 case file).
// w9b: the real bodies of 0x1941C0 (score.cpp) and 0x19A030 (score_006.cpp), plain (inlinable) as in the game's
// whole-program link: the game callee writes no XMM register, so the caller keeps values in XMM across the call
// (the opaque stand-ins clobbered them all).
bool CRaceProgress::EitherMet(CRaceProgress *other)
{
    signed char otherSlot = *(signed char *)(*(char **)((char *)other + 0xC8) + 0x19BC);
    if (*((char *)this + 0x5B9 + otherSlot) == 0) {
        signed char mySlot = *(signed char *)(*(char **)((char *)this + 0xC8) + 0x19BC);
        if (*((char *)other + 0x5B9 + mySlot) == 0)
            return false;
    }
    return true;
}
// esc416: the real body (noinline; game set eax,ecx, xmmclobber --gp MORE!: the game keeps EDX across it) scored
// 0x18F060 1880 -> 1881, so the opaque stand-in stays.
int CScoreCombo::CurrentEvent() const
{
    if (m_kind > 0)
        return m_lastEvent;
    return 0;
}
// esc352: convention DIFF (these build regs[ecx edx] xmm0 ret 0x18; the game's 0x1C1BF0/0x1C4EE0 style=EAX
// text=EDX scale=EDI, height XMM2, ret 0x14) but kept: render2d_005's bodies over a game-body SetupFontText
// gave the game's conventions yet scored 2184 -> 2198 (0x18F060 1882 -> 1896).
// w9b: SetupStyledText / SetupStyledTextB (and SetupFontText) are the real render2d_005.cpp bodies (vehicle_012.r2d5.cpp).
void CFeSpriteDef::SetupRect(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour)
{
    // h3s: the real body (src/cg1/render2d/render2d_005.cpp); the old one kept the four pointers (0x18F060 811 -> 803)
    CVec2 off = *pivot * *size;
    pos = *anchor - off;
    this->size = *size;
    this->colour = *colour;
    draw = (PFN_FeSpriteDraw)Draw2DSprite;
}
