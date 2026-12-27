// Boost icon renderer (provisional; config/tu_split.csv tu 95, 0x4FCA0-0x50200, .CRT$XCU seg 89).
// One function: the custom draw callback that hud_006 installs on its icon sprite. The icon is
// four polygons (left/right/up/down arrows) that light up with the player's steering, pulsing
// twice a second, then drawn a second time mirrored as a glow.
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/screen.h"
#include "core/consts/fifty.h"
#include "hud/hudwidget.h"
#include "hud/racestate.h"

// The file's own constants, in the game's order (row 102 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krBoostIconTexels      = 64.0f;
const float krBoostIconLines       = 64.0f;
const float krBoostMiddle          = 0.45f;
const unsigned char kBoostPolys[4][5] = { { 4, 0, 1, 3, 2 }, { 4, 4, 5, 3, 6 }, { 3, 0, 3, 4, 7 }, { 3, 2, 3, 6, 7 } };
const float krBoostPulsesPerSecond = 2.0f;

const CVec2 kBoostIconSize(krBoostIconTexels, krBoostIconLines);        // 0x003FCF30
const float krIconU0 = (krBoostIconTexels + 1.0f) / (krBoostIconTexels * 2.0f); // 0x0054F6D4 0.507812
const float krBoostIconU1 = (krBoostIconTexels * 2.0f - 1.0f) / (krBoostIconTexels * 2.0f); // 0x0054F678 0.992188
const float krBoostIconV0 = 1.0f / (krBoostIconLines * 2.0f);           // 0x0054F664 0.0078125
const float krBoostIconV1 = (krBoostIconLines * 2.0f - 1.0f) / (krBoostIconLines * 2.0f); // 0x0054F6E0 0.992188
const float krIconVMid = (krBoostIconV1 - krBoostIconV0) * krBoostMiddle + krBoostIconV0; // 0x0054F6BC 0.450781
const CVec2 kBoostUV[7] = {                                             // 0x0054F680
    CVec2(krBoostIconU1, krBoostIconV0), CVec2(krIconU0, krBoostIconV0), CVec2(krBoostIconU1, krBoostIconV0), CVec2(krIconU0, krIconVMid),
    CVec2(krBoostIconU1, krBoostIconV1), CVec2(krIconU0, krBoostIconV1), CVec2(krBoostIconU1, krBoostIconV1),
};

// Texture coordinates of the icon in its 128x128 texture (seg 89 entries 1496-1501).

// The icon's vertices as fractions of the sprite size (the polygons, kBoostPolys: vertex count, then up to four vertex indices).
static CVec2 s_boostVerts[7] =          // 0x003FCF38 (dp1: with constructors, by their block)
{
    CVec2(0.0f, 0.0f), CVec2(0.5f, 0.0f), CVec2(1.0f, 0.0f), CVec2(0.5f, 0.45f),     // a literal: with krBoostMiddle the rest becomes start-up code (q25x)
    CVec2(0.0f, 1.0f), CVec2(0.5f, 1.0f), CVec2(1.0f, 1.0f),
};
#include "core/vec4init.h"
static CVec4F s_boostTint(0.2764706f, 0.3627451f, 0.5f, 1.0f);      // 0x003FCF70 (dp1: objects of a class with a constructor, by their block)
static CVec4F s_boostGlow(0.8f, 0.7f, 0.6f, 1.0f);                  // 0x003FCF80

// FUNCTION: 0x0004fca0  (MATCH m50x 7 -> 0, 8 builds, plain C++: the polygon read as s_boostPolys[k][j] behind the rows, the second loop's uv row in a local, see the loops. The rest is history. m9h 7 unchanged, 16 forms: equal-arm call arguments 7 (no effect), a float store in equal arms 128-146, uvs / w in named locals 31. k1p 12 -> 7: the fade kept in fade[k] and pos[k] in a local, both needed. Left: EDI / ESI for the
// stepped row offset at the first loop's end, ECX / EDX for the fade pointer at the second's. h7d 122 -> 12. The harness was at fault (184 / 122 there, 52 in the whole-program link):
// the real render2d_006.cpp now stands for the 2D draws and hud_standins.h is gone. Then: one CVec4 `colour` and one `k` for both
// loops (52 -> 34, the game's shared slot), the uv row and the second loop's corner row each in a pointer local, pos / uv
// declared at the top (-> 12). Left: the first loop's fade pointer and row offset sit in each other's spill slot ([esp+0x18] /
// [esp+0x1c]), and ECX / EDX swap where the fade pointer is stepped; ~2,000 variants of the loop heads, the fade
// statements, the declarations and the draw arguments: nothing below 12. Notes below are from the wrong harness.
// h5h 130 -> 122: the poly's vertex index is a byte offset into both tables. No gain: every
// position of t / f / pulse among the reads (122-185), pulse from an inline or in a block, glow in a block of its own (215),
// colour declared then assigned (148). Older: w49af 189 -> 130: the two GetPlayerCar(0) reads (right, left) come BEFORE the
// fraction f and pulse in the source (the game's first player-count test precedes cvttss2si; f, pulse sit between the
// two tests); left: pulse is spilled at [esp+0x7c] next to fade[] in the game (ours XMM3 + [esp+0x58]; its 1.0 constant is
// loaded after f*f, ours before), lit/dim/glow slots (the game's lit 0x20, dim 0x30, and the Lerp result / glow
// sharing one CVec4 slot at 0x50: a single function-scope `colour` used for both costs 205, a reference alias 223;
// lit/dim declaration order and a function-scope glow change nothing); w22d 207 -> 189: the vertex table is read through a `const CVec2 *vp` into
// s_boostVerts (`verts[i] = vp[i] * spr->size`): the game's const-first x / size-first y multiply operand order
// now matches (indexing `s_boostVerts[i]` gives size-first on both whichever way the product is written, and
// the explicit .x/.y forms flip y); tried: struct `st[5]` holding pulse before fade (256: pulse stays in memory
// in the game, [esp+0x7c] next to fade, but the rest moves), `const CVec2 *` locals in the poly loop (213),
// `unsigned v` (same), none of them give the game's `shl ecx,3` + [ecx+disp] byte-offset form;
// esc451: 562 -> 207: both vertex loops are do-whiles with walking pointers
// (the game has no n == 0 test and does not unroll the mirror loop), the tint/glow statics are __m128 (the game
// multiplies straight from 0x3FCF70/0x3FCF80, no `mov eax,addr`), verts[i] = size * vert (CVec2 operator: int
// copy-out), pulse computed after the steering reads, and the harness's Set2DMode (mode=ESI) / Flush2D (opaque
// call) stand-ins made faithful in hud_003.standins.cpp. Left: frame 0x1c4 vs 0x1d4 and slots, vertex 0's x
// product operand order, the poly index `shl ecx,3` byte offset (ours scales in the SIB), pulse spilled to
// [esp+0x7c] next to fade (ours keeps it in XMM3; CONV_EXPOSE(pulse) puts it at the frame bottom: 295))
void HudDrawBoostIcon(CHudSprite *spr, void *ctx)
{
    CVec2 pos[4][4];
    CVec2 uv[4][4];
    float right = GetPlayerCar(0)->steerRight;
    float left = 0.0f - GetPlayerCar(0)->steerLeft;
    float t = g_padTime * krBoostPulsesPerSecond;
    float f = t - (float)(int)t;
    float pulse = 1.0f - f * f;
    float fade[4];
    fade[0] = MaxF(0.0f - left, 0.0f);
    fade[1] = MaxF(left, 0.0f);
    fade[2] = MaxF(0.0f - right, 0.0f);
    fade[3] = MaxF(right, 0.0f);

    CVec4 dim, lit;
    dim.v = _mm_mul_ps(s_boostTint.v, spr->colour.v);
    lit.v = _mm_mul_ps(g_hudManager.colourLo.v, spr->colour.v);
    CVec2 verts[7];
    const CVec2 *vp = s_boostVerts;
    for (int i = 0; i < 7; i++)
        verts[i] = vp[i] * spr->size;      // w22d: through a pointer into the table (operand order of the products)

    Set2DTexture(g_boostTexture);

    CVec4 colour;
    int k;
    for (k = 0; k < 4; k++) {
        // m50x: the order of the LAST uses of [k] in the body (rows, polygon, fade) is the order in which the three pointers step at its end
        int n = kBoostPolys[k][0];
        CVec2 *corners = pos[k];
        CVec2 *p = corners;
        CVec2 *uvs = uv[k];
        CVec2 *q = uvs;
        int j = n;
        do {
            unsigned at = kBoostPolys[k][j] * sizeof(CVec2);   // byte offset into both tables (0x50039 `shl ecx,3`)
            *p++ = *reinterpret_cast<const CVec2 *>(reinterpret_cast<const char *>(verts) + at);
            *q++ = *reinterpret_cast<const CVec2 *>(reinterpret_cast<const char *>(kBoostUV) + at);
        } while (--j);
        fade[k] *= pulse;                   // in the array each time, and pos[k] in a local: the game's two spill slots
        fade[k] = fade[k] * 2.0f - fade[k] * fade[k];
        colour = Lerp(dim, lit, fade[k]);
        Draw2DTexturedStrip(&colour, &spr->pos, corners, n, uvs);
    }
    HudFlush(1);

    colour.v = _mm_mul_ps(s_boostGlow.v, spr->colour.v);
    for (k = 0; k < 4; k++) {
        if (fade[k] > 0.01f) {
            const CVec2 *corners = pos[k];
            int n = kBoostPolys[k][0];
            CVec2 *uvs = uv[k];             // m50x: as above; uv[k] in the call would be the last use
            CVec2 *q = uvs;
            int j = n;
            do {
                q->x = 1.0f - q->x;
                q++;
            } while (--j);
            colour.w = fade[k] * fade[k];
            Draw2DTexturedStrip(&colour, &spr->pos, corners, n, uvs);
        }
    }
    HudFlush(0);
}
