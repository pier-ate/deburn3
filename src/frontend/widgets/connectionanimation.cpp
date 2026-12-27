// CB3ConnectionAnimationComponent (g_widgetMgr+0x4B00): four small blocks that light up one after the other while the game
// connects. No code of the Xbox game opens it, so it is probably never seen.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/fesprite.h"
#include "frontend/screenmgr.h"
#include "audio/soundmgr.h"
#include "core/maths.h"

// The file's own constants, in the game's order.
const float krStepTime        = 0.2f;
const float krOffShade        = 0.0f;
const float krLitShade        = 0.6f;
const float krDimShade        = 0.29803923f;
const float krPulseShade      = 0.6f;
const float krNodeWidth       = 17.0f;
const float krNodeHeight      = 8.0f;
const float krNodeInnerWidth  = 9.0f;
const float krNodeInnerHeight = 9.0f;
const float krNodeOuterWidth  = 17.0f;
const float krNodeGapX        = 3.0f;
const float krNodeGapY        = 3.0f;

const float krNodeStep = krNodeWidth;                                   // 0x005702D4 17

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants291(float r) { return r * krOffShade + r * krLitShade + r * krDimShade + r * krPulseShade + r * krNodeHeight + r * krNodeInnerWidth + r * krNodeInnerHeight + r * krNodeOuterWidth + r * krNodeGapX + r * krNodeGapY; }

static __forceinline void SetColour(CVec4 &dst, float x, float y, float z, float w)
{
    CVec4 c;
    c.x = x;
    c.y = y;
    c.z = z;
    c.w = w;
    dst = c;
}
static __forceinline CVec4 MakeColour(float x, float y, float z, float w)
{
    CVec4 c;
    c.x = x;
    c.y = y;
    c.z = z;
    c.w = w;
    return c;
}

// FUNCTION: 0x000c2360
// Registers the widget (2 layers), and sets the colours of the seven states (+0x70 on) and the state each block begins with
// (+0x50, and +0x60 to begin again): 0, -1, -2, -3, so that each is one step behind the one before it.
void CB3ConnectionAnimationComponent::Init()
{
    m_active = false;
    m_0B = false;
    m_layer = (short)g_feFade.m_nextLayer;
    g_feFade.m_nextLayer += 2;
    m_next = g_feFade.m_widgets;
    g_feFade.m_widgets = this;
    Raw<CVec4>(0x70) = MakeColour(0.0f, 0.0f, 0.0f, 0.5f);
    Raw<CVec4>(0x80) = MakeColour(0.6f, 0.6f, 0.6f, 1.0f);
    Raw<CVec4>(0x90) = MakeColour(krDimShade, krDimShade, krDimShade, 1.0f);
    Raw<CVec4>(0xa0) = MakeColour(krDimShade, krDimShade, krDimShade, 1.0f);
    Raw<CVec4>(0xb0) = MakeColour(krDimShade, krDimShade, krDimShade, 1.0f);
    Raw<CVec4>(0xc0) = MakeColour(0.6f, 0.6f, 0.6f, 1.0f);
    Raw<CVec4>(0xd0) = MakeColour(0.6f, 0.6f, 0.6f, 0.5f);
    Raw<float>(0xe0) = 0.0f;
    Raw<int>(0x60) = 0;
    Raw<int>(0x64) = -1;
    Raw<int>(0x68) = -2;
    Raw<int>(0x6c) = -3;
    Raw<int>(0x50) = 0;
    Raw<int>(0x54) = -1;
    Raw<int>(0x58) = -2;
    Raw<int>(0x5c) = -3;
}

static __forceinline void SetZero4(CVec4 &c)
{
    c.x = 0.0f;
    c.y = 0.0f;
    c.z = 0.0f;
    c.w = 0.0f;
}

static __forceinline CVec4 Zero4()
{
    CVec4 c;
    c.x = 0.0f;
    c.y = 0.0f;
    c.z = 0.0f;
    c.w = 0.0f;
    return c;
}

#pragma inline_depth(0)             // the game calls Max (0x11510) out of line here
static __forceinline int MaxOutOfLine(int a, const int &b)
{
    return Max(a, b);
}
#pragma inline_depth()
// Must take a reference: with a plain `st == 1` the compiler works out FE_B8_COL(st) below, which the game does not.
static __forceinline bool IsLerpState(const int &s)
{
    return s == 1;
}

// FUNCTION: 0x000c24e0 ?UpdateFrame@CB3ConnectionAnimationComponent@@UAEXH@Z
// Slot 0: every 0.2 s each block goes on by one state (0 dark, 1 to 4 lit and fading, 5 and 6 the flash of all blocks at the
// end); in between the colours blend. A block is a pair of sprites (+0x10 on), with a second pair over it for the flash
// (+0x30 on). The loops must stay as they are.
#define FE_B8_STATE     ((int *)((char *)this + 0x50))
#define FE_B8_COL(k)    (((CVec4 *)((char *)this + 0x70))[k])
#define FE_B8_TIMER     (*(float *)((char *)this + 0xe0))
#pragma inline_depth(0)
#pragma inline_depth()
void CB3ConnectionAnimationComponent::UpdateFrame(int arg)
{
    if (g_feFade.m_phase != 5)
        return;
    CVec4 zero;
    FE_B8_TIMER += g_timeStep;
    if (FE_B8_TIMER > krStepTime) {
        int *sp = FE_B8_STATE;
        CFeSpriteDef **pp = (CFeSpriteDef **)((char *)this + 0x14);
        for (int n = 4; n != 0; n--, sp++, pp += 2) {
            ++*sp;
            if (FE_B8_STATE[0] == 5) {
                FE_B8_STATE[1] = 5;
                FE_B8_STATE[2] = 5;
                FE_B8_STATE[3] = 5;
            }
            if (*sp == 7)
                *sp = sp[4];
            switch (MaxOutOfLine(0, *sp)) {
            case 0:
                pp[-1]->colour = FE_B8_COL(0);
                pp[0]->colour = FE_B8_COL(0);
                SetZero4(zero);
                pp[7]->colour = zero;
                pp[8]->colour = Zero4();
                break;
            case 1:
                pp[-1]->colour = FE_B8_COL(1);
                pp[0]->colour = FE_B8_COL(1);
                break;
            case 2:
                pp[-1]->colour = FE_B8_COL(2);
                pp[0]->colour = FE_B8_COL(2);
                break;
            case 3:
                pp[-1]->colour = FE_B8_COL(3);
                pp[0]->colour = FE_B8_COL(3);
                break;
            case 4:
                pp[-1]->colour = FE_B8_COL(4);
                pp[0]->colour = FE_B8_COL(4);
                break;
            case 5:
                pp[-1]->colour = FE_B8_COL(0);
                pp[0]->colour = FE_B8_COL(0);
                pp[7]->colour = FE_B8_COL(5);
                pp[8]->colour = FE_B8_COL(5);
                break;
            case 6:
                pp[7]->colour = FE_B8_COL(6);
                pp[8]->colour = FE_B8_COL(6);
                break;
            }
        }
        FE_B8_TIMER = 0.0f;
    } else {
        CFeSpriteDef **pp = (CFeSpriteDef **)((char *)this + 0x14);
        for (int i = 0; i < 4; i++, pp += 2) {
            int st = FE_B8_STATE[i];
            if (IsLerpState(FE_B8_STATE[i])) {
                CVec4 c = Lerp(FE_B8_COL(st), FE_B8_COL(st + 1), FE_B8_TIMER * 5.0f);
                pp[-1]->colour = c;
                pp[0]->colour = c;
            }
        }
        if (FE_B8_STATE[0] == 5) {
            pp = (CFeSpriteDef **)((char *)this + 0x34);
            for (int i = 0; i < 4; i++, pp += 2) {
                CVec4 c = Lerp(FE_B8_COL(FE_B8_STATE[i]), FE_B8_COL(FE_B8_STATE[i] + 1), FE_B8_TIMER * 5.0f);
                pp[-1]->colour = c;
                pp[0]->colour = c;
            }
        } else if (FE_B8_STATE[0] == 6) {
            for (int i = 0; i < 4; i++) {
                CFeSpriteDef **pp = (CFeSpriteDef **)((char *)this + 0x34) + i * 2;
                SetZero4(zero);
                CVec4 c = Lerp(FE_B8_COL(FE_B8_STATE[i]), zero, FE_B8_TIMER * 5.0f);
                pp[-1]->colour = c;
                pp[0]->colour = c;
            }
        }
    }
}
#undef FE_B8_STATE
#undef FE_B8_COL
#undef FE_B8_TIMER


// FUNCTION: 0x000c28b0 ?Release@CB3ConnectionAnimationComponent@@UAEXXZ
// Slot 1: frees the sprites, the first nine on the widget's layer, the other eight on the one above. The first must be read
// before m_active is set and freed with Free, not FreeInline.
void CB3ConnectionAnimationComponent::Release()
{
    void **spr = (void **)((char *)this + 0x0c);
    void *first = spr[0];
    m_active = false;
    g_feFade.m_texDict.Free(m_layer, first);
    g_feFade.m_texDict.FreeInline(spr[1], m_layer);
    g_feFade.m_texDict.FreeInline(spr[2], m_layer);
    g_feFade.m_texDict.FreeInline(spr[3], m_layer);
    g_feFade.m_texDict.FreeInline(spr[4], m_layer);
    g_feFade.m_texDict.FreeInline(spr[5], m_layer);
    g_feFade.m_texDict.FreeInline(spr[6], m_layer);
    g_feFade.m_texDict.FreeInline(spr[7], m_layer);
    g_feFade.m_texDict.FreeInline(spr[8], m_layer);
    g_feFade.m_texDict.FreeInline(spr[9], m_layer + 1);
    g_feFade.m_texDict.FreeInline(spr[10], m_layer + 1);
    g_feFade.m_texDict.FreeInline(spr[11], m_layer + 1);
    g_feFade.m_texDict.FreeInline(spr[12], m_layer + 1);
    g_feFade.m_texDict.FreeInline(spr[13], m_layer + 1);
    g_feFade.m_texDict.FreeInline(spr[14], m_layer + 1);
    g_feFade.m_texDict.FreeInline(spr[15], m_layer + 1);
    g_feFade.m_texDict.FreeInline(spr[16], 1 + m_layer);
}
