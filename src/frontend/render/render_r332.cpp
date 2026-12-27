// render_r332. Part of render_004.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include "cg1/twodtext.h"
#include "render/eatrax.h"
#include "frontend/feicons.h"
#include "frontend/C_vt_003AB5D8.h"
#include "core/maths.h"
#include "core/conv.h"
#include "vehicle/collisionhull.h"          // Vec4Min
#include "render/graphicsmgr.h"
#include "core/vec2init.h"

// FUNCTION: 0x000f67b0 (MATCH h15b 15 -> 0: both arms add into `sum`, the product is returned inside the arm with `return 0.0f`
// after it, and the flag is `visible = visible || ..`; any one of the three alone leaves 14-16. Older notes: esc455: had drifted to 52 (lost `and esp,-8`: the driver's HarnessEntry became an alignment provider after esc440/esc453), back to 15 with SetText/MeasureFeText called through pointer-reached driver helpers; esc302 29 -> 15: the first glyph's flag in its own `first` local copied into `visible` (the game's CL -> BL); left: only the tail, ext in XMM0 where the game uses XMM2 and loads ts.x into XMM0 (`mulss xmm0, xmm2`); no better on the new base: result = ts.x; result *= w, (ext + sum) * ts.x, early return 0, ext = 0 init, float w local, a const float & to ts.x, sx local (all 15), CVec2 ts * w (27); earlier: the first visible flag is built in CL and copied to BL (ours BL directly), and the tail loads ts.x into xmm0 then mulss xmm0,(ext+sum in xmm2) where ours adds into xmm0 and mulss with memory; tried: sum before Find in the loop (62->30), if(!visible&&..) visible=true (29), result var vs early return, float r=ts.x; r*=w, CVec2 operator* (93, worse); esc144: tail forms `w = ext + sum; result = ts.x; result = result * w`, `ext += sum`, `size.x = ts.x; size.x *= ..` and an if/else visible all 29 (unchanged), `visible = false` + if 73, a `noOffset` bool local 96, the multiply per arm 68; the game keeps the 0.0f zero in XMM0 as the not-visible result, so ext goes to XMM2; suspect: an inline bool helper `IsVisible(g)` with return true/false for the first flag, tail shape; best score 29)
// w20b (twin 0xF8480, score unchanged 15): the tail as the twin's `CVec2(font->texSize).x * (ext + sum)` temporary is neutral (15);
// no change with `result = ts.x; result *= ext + sum`, `float result = 0.0f` at the top, the zero compares written against
// `result` (folded), ext as a ternary (25, worse). The game keeps the hoisted zero in XMM0 up to the return (ext goes to XMM2,
// ts.x is loaded into XMM0 and multiplied by XMM2); ours frees XMM0 after the last compare.
// f38l (15, unchanged): f38d's later-defined-local rule does not reach it. 24 tail forms, all 15: `w` / `sx` float
// locals in both declaration orders and both operand orders, `ext += sum` / `sum += ext`, `ts.x *= w` in place (with
// and without ts.y), a `const float *` to ts.x, a `size.x` temporary, `return sx * w` inside the arm with the zero
// return after it; `(ts * w).x` through CVec2::operator* 47 (build/agent_f38l/sf67b0_a.py, sf67b0_b.py).
float MeasureFeText(const unsigned short *text, unsigned char flags)
{
    CFont *font = g_graphicsManager.m_font;
    float kern = 0.0f;
    if (flags & 0x20)
        kern = font->Find(' ')->advance * -0.2f;
    const CFontGlyph *g = font->Find(*text);
    bool first = g->uv.x >= 0.0f;
    bool visible = first;
    float sum = 0.0f;
    if (!(flags & 0x40))
        sum = 0.0f - g->offset.x;
    text++;
    while (*text) {
        sum = g->advance + sum + kern;
        g = font->Find(*text);
        visible = visible || g->uv.x >= 0.0f;
        text++;
    }
    if (visible) {
        if (!(flags & 0x40))
            sum = g->offset.x + g->uvSize.x + sum;
        else
            sum = g->advance + sum;
        return CVec2(font->texSize).x * sum;
    }
    return 0.0f;
}
#include "core/vec2init.h"

// The offsets of the glow's eight passes, read by the next file (render_004.cpp). dp1: here by its address, right behind this file's header vectors.
extern CVec2 g_feGlowOffsets[8];
CVec2 g_feGlowOffsets[8] = {                             // 0x00408FE0
    CVec2(0.0f, -1.0f), CVec2(0.8f, -0.8f), CVec2(1.0f, 0.0f), CVec2(0.8f, 0.8f),
    CVec2(0.0f, 1.0f), CVec2(-0.8f, 0.8f), CVec2(-1.0f, 0.0f), CVec2(-0.8f, 0.8f),
};

// The file's own constants, in the game's order (row 332 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krTextGlowAlpha    = 0.3f;                                  // the same seven numbers as in row 333's file: only the kerning is read here
const float krTextShadowOffset = 1.2f;
const float krTextGlowOffset   = 2.5f;
const float krTextShadowAlpha  = 0.75f;
const float krItalicKerning    = -0.2f;                                 // the italic text's letters stand closer
const float krTextGlowStep     = 0.2f;
const float krTextGlowScale    = 0.06f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants332(float r) { return r * krTextGlowAlpha + r * krTextShadowOffset + r * krTextGlowOffset + r * krTextShadowAlpha + r * krItalicKerning + r * krTextGlowStep + r * krTextGlowScale; }
