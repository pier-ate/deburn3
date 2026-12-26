// Front-end widget CB3ConnectionAnimationComponent (config/tu_split.csv tu 292, 0xC2360-0xC2D90, g_widgetMgr+0x4B00).
// Only Init is decompiled so far.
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
#include "core/consts/oldnames.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/fesprite.h"
#include "frontend/screenmgr.h"
#include "audio/soundmgr.h"
#include "core/maths.h"

// The file's own constants, in the game's order (row 291 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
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
// (formerly not matching:  the game does `add [g_feFade.m_nextLayer],2` right after the layer store and the g_feFade.m_widgets link before the colour stores; we load/add the register later; tried: Register(2), open-coded, unescaped globals, driver calling g_widgetMgr.m_w4B00.Init() (no change), id tables as loops (42), dst.v = c.v (80); suspect: the scheduler sinks the global ops past the non-aliased colour temp stores, the game's temp may have been aliasable; best score 34)
// Registers the widget (2 layers) and sets its colour palette (black at half alpha, light grey, dark
// grey) and the two four-entry slot id tables at +0x50 and +0x60 to {0, -1, -2, -3}.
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
    Raw<CVec4>(0x90) = MakeColour(0.29803923f, 0.29803923f, 0.29803923f, 1.0f);
    Raw<CVec4>(0xa0) = MakeColour(0.29803923f, 0.29803923f, 0.29803923f, 1.0f);
    Raw<CVec4>(0xb0) = MakeColour(0.29803923f, 0.29803923f, 0.29803923f, 1.0f);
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
// esc645: the blend test reads the state through a reference. A plain `st == 1` (or `*sp == 1`,
// `1 == st`, a bool local, a by-value predicate) lets VC propagate st == 1 into the then-block and fold
// FE_B8_COL(st) to constant offsets; through `const int &` the compare stays opaque to that
// propagation and the game's (st + 7) * 16 indexing survives.
static __forceinline bool IsLerpState(const int &s)
{
    return s == 1;
}

// FUNCTION: 0x000c24e0 ?Slot0@CB3ConnectionAnimationComponent@@UAEXH@Z (MATCH m5b 2 -> 0: the last loop's pp indexed from the counter. History: f6b 9 -> 2: the three lerp loops index the states (`FE_B8_STATE[i]`, i < 4) and walk only pp; a walked `sp` pointer is a source assignment that VC emits before the hoisted &zero, while the strength-reduced &STATE[i] is initialised after it as in the game. Left: the hoisted &zero temp is ECX, the game's EAX (2 rows; tried: i declared before pp, a new pp local, `int st` / `const CVec4 &from` / `const CVec4 *to` locals, `sp = &STATE[i]`, STATE[0] in a local, pp set above the if (21), pp += 2 in the body (4), Zero4() as the argument (89), walked sp + indexed sprites (18), `sp[i]` (75)). esc645 47 -> 9: the st == 1 fold is VC's equality propagation, cured by testing the state through IsLerpState(const int &) (see there; `st - 1 == 0` 20, `(short)st == 1` 16); left only the state==6 loop preheader: the game computes &zero into EAX and spills it before copying sp into ECX, ours copies sp first and builds &zero in EDX (tried: sp/pp order, CVec4 &/* views of zero, a branch-local or loop-local zero, new sp/pp locals, a const ref inside the loop: all 9; permuter 300 s: 9). Older notes: frame, structure, switch and all colour stores match; the game reloads *sp into ECX for the Max call (push ecx) so the case arms take EDX/EAX/ECX in rotation, we use EAX first; also the first lerp loop: the game keeps the state in ESI and computes (state+7)*16 at run time, we fold state==1 into constants (lea esi,[ebx+0x80]); tried: pointer-walk vs indexed, zero local sharing, local copy of *sp, int/unsigned state local in the lerp loop; esc343: the Max arg as `const int &b` in MaxOutOfLine (was a `short` copy: movsx; a plain int arg takes EAX) gives the game's `mov ecx,[edi]; push ecx` and the whole switch's EDX/EAX/ECX rotation (61 -> 47); the lerp loop still folds st == 1 (tried `*sp == 1` with *sp in the index: same; a one-case switch: 45 but `dec esi`, not kept); best score 47; esc380: vec4.h's stack-convention pin for the out-of-line Lerp (dead `__asm mov eax, a/b`) moved this function to 97: every local one slot lower (count [esp+0xc] vs the game's [esp+0x10]) on top of the st == 1 fold; `*sp == 1` with *sp in the index under the pin: 157; esc383: the pin is gone (out-of-line sites call LerpCall), back to 47; the st == 1 fold stays with `*sp == 1` in both (47), `switch (st) { case 1: }` (45: st loaded into ESI but `dec esi` and still folded), from/to references computed before the test (47))
// f15a (2 kept, 24 more forms of the state==6 loop, all 2 unless noted): a new pointer for the loop, the blend factor /
// the source colour / the state in a local, `i != 4`, unsigned i, i before pp, pp in the for header, `const CVec4 *z =
// &zero` before the loop, a Lerp twin with pa declared first, a loop-local zero, a Cleared(zero) argument, from / to
// reference locals, STATE[0] in a local; worse: chained zero stores 6, a walked sp 9 (either order), `zero = Zero4()`
// 79, a separate `if` instead of else-if 79, a switch on STATE[0] 151, `pp[0]->colour = pp[-1]->colour = Lerp()` 126,
// indexed pp 41, a states pointer local 75. The &zero temp is dead after its spill, so EAX / ECX is a scratch tie.
// Per-frame update: four sprite pairs follow a colour state machine (states 0..6 pick one of the
// colour presets at +0x70, +0x10 apart; 5 and 6 also tint the second group of four pairs), stepping
// every 0.2s; between steps the colours are lerped towards the next preset.
// Field views of the update (offsets from the widget): sprites +0x10 (pairs; the second group of
// four pairs starts at +0x30), colour states +0x50 (+0x60: their restart values), colour presets
// +0x70 (16 bytes each), blend timer +0xe0.
#define FE_B8_STATE     ((int *)((char *)this + 0x50))
#define FE_B8_COL(k)    (((CVec4 *)((char *)this + 0x70))[k])
#define FE_B8_TIMER     (*(float *)((char *)this + 0xe0))
#pragma inline_depth(0)
#pragma inline_depth()
void CB3ConnectionAnimationComponent::Slot0(int arg)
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


// FUNCTION: 0x000c28b0 ?Release@CB3ConnectionAnimationComponent@@UAEXXZ (i4w 267 -> MATCH: FreeInline's null test in
// the unlink; the class "esc640" had called source-invariant. spr[0] is read before the m_active store.)
// Slot 1: frees the sprites (the first through the out-of-line FeFree, the rest inlined): the
// first group on the widget's layer and the second group of eight on the one above it.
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
