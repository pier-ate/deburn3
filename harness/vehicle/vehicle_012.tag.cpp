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

void Set2DTexelBias(float x, float y) { g_tagSink += (int)x + (int)y; g_tagFp(); }
// esc100: 0x1C7C90 in the game's order (pts stored first = EAX, colour pinned to ECX by a shift count).
int g_flatColourShift;
static volatile int g_tagStrip;
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count)
{
    CONV_STACK(origin); CONV_STACK(count);
    // esc358: the Draw2DFlatRects form gives pts=EAX, colour=EDX (game ECX), 1881 -> 1880; adding the colour shift
    // count back sends pts to ECX and colour to the stack.
    g_tagStrip = (int)(pts->x + colour->x + origin->x) + count;
    g_tagFp();
}
// esc358: render_010.fold.cpp's SAME form (rects=EAX, colour=ECX): read through the pointers, no `g_tagSink +=`
// (the volatile read-modify-write takes EAX as its scratch and pushes the params to ECX/EDX).
static volatile int g_tagFlat, g_tagMet, g_tagEvent;
void Draw2DFlatRects(const CVec2 *rects, const CVec4 *colour, const CVec2 *origin, int count)
{
    CONV_STACK(origin); CONV_STACK(count);
    g_tagFlat = (int)(rects->x + colour->x + origin->x) + count;
    g_tagFp();
}
bool CRaceProgress::EitherMet(CRaceProgress *other) { g_tagMet = (int)this + (int)other; g_tagFp(); return g_tagSink != 0; }
// esc416: the real body (noinline; game set eax,ecx, xmmclobber --gp MORE!: the game keeps EDX across it) scored
// 0x18F060 1880 -> 1881, so the opaque stand-in stays.
int CScoreCombo::CurrentEvent() const { g_tagEvent = (int)this; g_tagFp(); return g_tagSink; }
// esc352: convention DIFF (these build regs[ecx edx] xmm0 ret 0x18; the game's 0x1C1BF0/0x1C4EE0 style=EAX
// text=EDX scale=EDI, height XMM2, ret 0x14) but kept: render2d_005's bodies over a game-body SetupFontText
// gave the game's conventions yet scored 2184 -> 2198 (0x18F060 1882 -> 1896).
void CFeSpriteDef::SetupStyledText(float u0, float u1, float height, int style, const unsigned short *text,
                                   const CVec2 *scale, const CVec2 *anchor, const CVec2 *pivot,
                                   const CVec4 *colour, CFont *font)
{
    g_tagSink += (int)text + style + (int)scale + (int)anchor + (int)pivot + (int)colour + (int)font;
    pos = *anchor;
    size = CVec2(height, height);
    this->colour = *colour;
    g_tagFp();
}
void CFeSpriteDef::SetupStyledTextB(float u0, float u1, float height, int style, const unsigned short *text,
                                    const CVec2 *scale, const CVec2 *anchor, const CVec2 *pivot,
                                    const CVec4 *colour, CFont *font)
{
    g_tagSink += (int)text + style + (int)scale + (int)anchor + (int)pivot + (int)colour + (int)font + 2;
    pos = *anchor;
    size = CVec2(height, height);
    this->colour = *colour;
    g_tagFp();
}
void CFeSpriteDef::SetupRect(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour)
{
    g_tagSink += (int)anchor + (int)pivot + (int)size + (int)colour;
    pos = *anchor;
    this->size = *size;
    this->colour = *colour;
    g_tagFp();
}
