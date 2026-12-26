// render_004 (config/tu_split.csv tu 62, 0x32020-0x328B0, .CRT$XCU segment 56).
// Full-screen effect passes drawn with their own render target (0x4A1D04) and quad vertex buffer
// (0x4A1CF8); callers at 0x3FD08.., 0x401C6.. and 0x188EB2...
// 0x32020 builds the 33 x 8 vertex dome and its indices, 0x32580 draws it.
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
#include <xtl.h>
#include "rw/rwcore.h"
#include "core/vec4.h"
#include "render/graphicsmgr.h"
#include <xgmath.h>
#include <string.h>
#include "core/maths.h"
#include "core/conv.h"

// The file's own constants, in the game's order (row 64 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "world/skytexture.h"           // krSkyDomeStart 0x004D7058, krSkyTop 0x004D9154, krMirrorV0 0x004D9164, krLowerSkyV1 0x004D9168
const float krDomeUpperSide = 1.0f;                                     // the upper half of the dome, and the lower one, which is mirrored
const float krDomeLowerSide = -1.0f;

const float krDomeRingRowSpacing = krTwoPi / 24.0f;                     // 0x004D9174 0.261799 from one point of a ring to the next one above it: six steps from the rim to the top
const float krRingRimStep = krTwoPi / 32.0f;                            // 0x004D916C 0.19635 from one ring to the next, round the dome

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants64(float r) { return r * krDomeUpperSide + r * krDomeLowerSide; }

extern D3DSurface *g_effectTarget;              // 0x004A1D04
extern D3DSurface *g_effectSavedTarget;         // 0x004A1D08
extern D3DSurface *g_effectSavedDepth;          // 0x004A1D0C
extern D3DVertexBuffer *g_effectVB;             // 0x004A1CF8 (quad vertex buffer; placeholder name)
extern int          g_effectDrawArg;            // 0x004A1CFC (third argument of the strip draw; placeholder name)
extern int          g_sunTexA, g_sunTexC, g_sunTexB;   // 0x0045BC10 / 0x0045D118 / 0x0045D11C (render/world environment.cpp)
extern "C" void LightDraw(int a, int b, int c);   // 0x001D7D10 (RW draw, cdecl; debug/entitymgr.cpp)


// One vertex of the effect dome (0x20 bytes; the second texture coordinate set is only filled for pass 1).
struct SDomeVert
{
    float    x, y, z;
    unsigned diffuse;
    float    u, v, u2, v2;
    SDomeVert() {}                                      // (q33x) puts the array into LTCG's block of start-up objects, as in the game
};
extern SDomeVert g_domeVerts[33 * 8 - 1];       // 0x004D7060 (33 rings of 8 without the last vertex, which is not uploaded)
extern int   g_effectDrawArg2;                  // 0x004A1D00 (second index buffer pointer)

// FUNCTION: 0x00032020 (MATCH n3x 40 -> 18 -> 0, 20 builds, plain C++: rim radius 1.0 as a double (one more reference to the slots of cosine and sine without code), and the dome's sizes and factors as named values (the index loops' `[a + j]` order hangs on how many values the function has in front of them). The harness links the real D3D library now. The rest of this note is history. m59x 80 -> 40, 70 builds, plain C++: the high end of v and its range are ONE variable (`vRange -= vLo` behind inv: the copy takes k's dead XMM2, and in inv * y0 * vRange the value that appears first stands last); k and vLo need no copies (set in both arms and spilled = stored in each arm, the two stores are merged behind the join); u's value stands behind the colour store, so it shares XMM1 with y0; the inner x is written before y's value. Left: the slots of cosine and sine have 3 references in the game, 2 here (`slotorder.py --what` with both + 1 gives the game's order but for y0 / v), y0 reloaded in front of v, [a + j] in the index loops. Tried on the 40: cosine / sine named, through references or a helper 65-120 (the cosine then stays in XMM7 over the inner loop), volatile 202-216; y0 written out 81; one counter per index loop no change (j is v#140 there, a#19 and b#1b lose: opsort.py); a / b written out at each use 103-166 (b folds onto a). Before: s3x 87 -> 80, 47 builds: the loops used copies of k and vLo made after the join, the game's `movss [24h],xmm2` / `[38h],xmm3`.
// Left, from regorder.py: 1.0f must beat `inv` for XMM4 (keys 159 and 166; 10 values alive after the join, not 12). k2 as memory (volatile) does that: 80, 42 other rows;
// with `vHi, k, vLo` as the arms' order vHi / k / vLo are in the game's XMM0 / 2 / 3: 90, 37 other rows, the slots then left. The game's sine has 3 references, vLo 2. m14r 95 -> 87, 50 forms: `k *= one` after the join gives the game's single store of k and 2.0f in XMM6; y0 as a local after it. Without y0 105 (222 instructions); v as one value before the loop 97 (fewest masked rows, 50); k, y0 in front of angle 96; c / sn locals 113-155; the inner stores in another order 176-191; block scopes round the loop no change. Left: 14 stack slots (game: inner count, sine, ring count, k, cosine, vLo, y0, u, range, v), [base+j] in the index loops. m12r unchanged, 56 forms: equal arms on j in the first store of each index loop 91; `(k + zero) * -0.25f` gives the game's head but 173; a block border anywhere 101-181.m4b unchanged, 12 forms: k through a reference or copied 95, as an int sign 130, k * -0.25f in a local 118.m3b 107 -> 95: `j = 0` between a and b in front of a do-while. ~67 forms: unsigned j gives [base + j] in the second index loop only (101); the inner vertex in struct order 190, x in front of diffuse 100-101; a second variable for k after the join is copied away. l3b: 107 holds, 20 forms: k assigned once after the join (volatile store) gives the game's single slot store and 2.0f in XMM6 but 144-177, equal-arm ternaries 169-212. l1b 126 -> 107: vertex 0 written in the struct's order x, y, z, diffuse, u, v (all six pointer registers are the game's now). Left: k gets its stack slot inside the two arms, the game keeps it in XMM2 to the join; x stored last in the inner loop; [base+j] against [j+base] in the index loops (16 forms of a / b / j, all the same code). j1b 130 -> 126 (masked 67 -> 54): the first ring's start in its own short, so the second index base keeps a register. i6b 184 -> 130: the cosine, the sine, `k * -0.25f`, `a * a` and u are written out at each use instead of through the named locals c, sn, y0 (VC still computes each once); this gives the 0xABC frame. Left: 2.0f in XMM6, where u sits in a slot, and the first index loop's b folded onto a. Specs build/agent_i6b/unn.py, s32b.py. Older: h11b 319 -> 186: the vertices are ONE flat global array indexed by ONE running `int vert` (vert++ after vertex 0 and after every inner vertex): VC then makes the game's six induction pointers and its single inner cursor by itself. A short index, a cast of the ring array or walked pointers score 408-420 / 319. range, inv and y0 are locals. The pointers' registers follow the source order of the stores backwards. Left: the game keeps 2.0f in XMM6 and u in a slot, frame 0xABC vs 0xAB8, and the first index loop's b is not folded onto a. ~700 climber builds. w60f 405 -> 319: six `float *`/`unsigned *` field pointers (py, pv, pu, pd, pz, px = &g_domeRings[0].v[0].<field>) walked a vertex at a time (+= 8 floats after vertex 0 and after every inner vertex, the inner loop stores through *py / *pz / ... and pu[2] / pv[2] (u2 / v2; [1] until 2026-11-25 wrote v and u2: a behaviour bug, score unchanged)) and a 33-down ring counter: VC then keeps six IVs with the game's absolute starts and emission order (declare y, v, u, d, z, x; the register of each pointer does not follow the declaration order); still open: the game's inner loop uses ONE cursor (eax = copy of the y pointer, [eax-4] .. [eax+0x18], the other five advanced by 0x20 + 0xE0 outside the loop) and spills the v pointer to [esp+0x14], ours keeps six pointer increments in the inner loop (tried: inner `SDomeVert *p = (SDomeVert *)(py - 1)` / `float *q = py` copy with `+= 56` after the loop: all six registers match the game but p is `lea eax,[ecx-4]` + a v spill, 322; py itself as the cursor with py[-1] .. py[6] and the others += 56: 315 but needs casts); w60c: the game's six pointers start at the ABSOLUTE addresses 0x4D7060 / 64 / 68 / 6C / 70 / 74 (x, y, z, diffuse, u, v of g_domeRings[0].v[0]) with no base register, each +0x20 per vertex and +0xE0 after the inner loop (`add 0x20` then `add 0xE0` before the inner loop, the vertex-0 stores use [reg-0x100]), the rings counted down in [esp+0x2c] = 0x21: so every field is indexed straight off the global array (a constant start per field, hence one IV each) and `ring` is never an index, whereas ours addresses through a register base (`r` / `p` pointer) and merges the fields into one IV; w49g 422 -> 405: the ring's 7 inner vertices walk a vertex pointer `p++` with a counted `n = 7 .. 0` (the game's inner loop is eax += 0x20 plus a separate down-counter, not an index j; 422 -> 414), and the index loops write two triangles of three per j with `n += 3` after each (the game adds 3 twice and reuses the b + j / a + 1 + j registers; 414 -> 405; the second index loop now has the game's shape); tried, no gain: six float/unsigned pointers walked per ring (+64 floats each, 430), one vertex pointer for the whole ring loop (skeleton diff 121 -> 102 but score 425), `SDomeRing *r` walked with a 33-down counter (421), b computed before a / (ring + 1) * 8 (the first index loop keeps b = a + 8 folded, game computes both leas from base; the same text compiles identically); the game's six IVs + 0x21 down-counter + inner counter in [esp+0x1c] and pass compared from memory are the same cause (no free registers) and are still open; w27c: the ring's cosine and sine are the compiler intrinsics (cosf / sinf),
// not maths.h's __asm Cos / Sin: the game stores ST0 twice, `fst [local]; fstp [vertex.x]`, which only the intrinsic
// gives (ours had fstp to a temporary and an SSE copy). Those rows now agree; the score went 417 -> 422 because the
// frame grew 4 bytes against a function whose slots all differ anyway. A running vertex index (`verts[n]`, n++ per
// vertex, `j < 7`) compiles to the same code as the ring/vertex form: still one pointer, not the game's six
// (y, v, u, diffuse, x, z, each +0x20 after the first vertex and +0xE0 after the inner loop, rings counted down
// from 0x21, inner count 7 in a stack slot). Earlier notes: the inlined vertex-buffer lock + push-buffer reserve and the vertex copy match (the index copy was 0x540 bytes, half the list, until mvp_loop28; now 0xA80 like the game's 0x2A0-dword rep movsd); the game strides six separate vertex pointers (+0x20/+0xE0) through the ring loop and has a 0xABC frame (ours indexes g_domeRings from one counter, 0xAA8 frame); esc441: conv now SAME (pass on the stack: two driver sites + CONV_STACK(pass), 419 -> 417); tried: `g_domeRings[ring].v[..]` at every use and a flat SDomeVert[ring * 8] index instead of the `r` pointer (no change: ours still one IV + end compare, the game six IVs + a 0x21 down-counter))
// Builds the 33 x 8 vertex dome for the effect (pass 0 and 1 differ in the mirror sign k, the v range and
// the index/vertex offsets), uploads the vertices into the locked vertex buffer and the 1344 indices
// into the index memory.
void BuildEffectDome(int pass)
{
    float vRange, k, vLo;                           // m59x: vRange is the high end of v first, then (`vRange -= vLo`) the length of v's range
    int vbOffset;
    int base;
    unsigned short *indexDest;
    CONV_STACK(pass);
    // n3x: the dome's sizes and factors by name; all of them are folded. Written as literals the index loops load `[j + a]` for the game's `[a + j]` (18 -> 0):
    // the counter's temporary needs a higher symbol number there. 24 of 84 texts with names match (build/agent_n3x/d3_p.py), so it is no question of one spelling.
    float pi = 3.1415927f;
    float toTurn = 1.0f / (2.0f * pi);              // the angle round the dome as 0..1
    float toQuarter = 2.0f / pi;                    // the angle up from the rim as 0..1
    float toV2 = 1.1764705f;
    float skirt = -0.25f;                           // the rim's height
    int rings = 33;
    int points = 8;
    int segments = points - 1;
    int half = rings / 2;
    int vertices = rings * points - 1;              // 0x107: the last vertex is not uploaded
    int vertexBytes = vertices * sizeof(SDomeVert); // 0x20E0
    if (pass == 0) {
        k = -1.0f;
        vLo = krMirrorV0;
        vRange = krLowerSkyV1;
        vbOffset = vertexBytes;
        base = vertices;
        indexDest = (unsigned short *)g_effectDrawArg2;
    } else {
        k = 1.0f;
        vLo = krSkyDomeStart;
        vRange = krSkyTop;
        vbOffset = 0;
        base = 0;
        indexDest = (unsigned short *)g_effectDrawArg;
    }
    float angle = 0.0f;
    float y0 = k * skirt;
    float inv = 1.0f / k;
    vRange -= vLo;
    int vert = 0;
    for (int ring = 0; ring < rings; ring++) {
        // the sine, the cosine and u are written out at each use (VC computes them once), i6b
        // x, y, z, diffuse, u, v: this order also gives the six walking pointers the game's registers (l1b)
        float t = 0.0f;
        g_domeVerts[vert].x = (float)(cosf(angle) * 1.0);   // n3x: rim radius 1.0 as a double: no code, the slots' order (40 -> 18)
        g_domeVerts[vert].y = y0;
        g_domeVerts[vert].z = (float)(sinf(angle) * 1.0);
        g_domeVerts[vert].diffuse = 0xFF00;
        float u = angle * toTurn;
        g_domeVerts[vert].u = angle * toTurn;
        g_domeVerts[vert].v = inv * y0 * vRange + vLo;
        vert++;
        for (int j = 0; j < segments; j++) {
            float a = t * toQuarter;
            float sq = a * a;
            float rr = 1.0f - sq;
            g_domeVerts[vert].x = cosf(angle) * rr;
            float yy = (a * 2.0f - sq) * k;
            g_domeVerts[vert].y = yy;
            g_domeVerts[vert].z = sinf(angle) * rr;
            g_domeVerts[vert].diffuse = 0xFF00;
            g_domeVerts[vert].u = u;
            yy = yy * inv;
            g_domeVerts[vert].v = yy * vRange + vLo;
            if (pass == 1) {                        // the second coordinate set (+0x18 / +0x1C: 0x32249 / 0x32255)
                g_domeVerts[vert].u2 = (angle * toTurn) * 2.0f;   // the brackets matter (167 without)
                g_domeVerts[vert].v2 = 1.0f - yy * toV2;
            }
            vert++;
            t = t + krDomeRingRowSpacing;
        }
        angle = krRingRimStep + angle;
    }

    BYTE *data;
    D3DVertexBuffer_Lock(g_effectVB, vbOffset, 0, &data, 0);
    memcpy(data, g_domeVerts, vertexBytes);

    short idx[1344];
    int n = 0;
    for (int ring = 0; ring < half; ring++) {
        short first = points * ring;
        short a = base + first;
        int j = 0;                                  // between a and b, as the game sets them up (m3b 107 -> 95)
        short b = base + first + points;
        do {
            idx[n] = a + j;
            idx[n + 1] = b + j;
            idx[n + 2] = a + j + 1;
            n += 3;
            idx[n] = b + j;
            idx[n + 1] = a + j + 1;
            idx[n + 2] = b + j + 1;
            n += 3;
            j++;
        } while (j < segments);
        short a2 = base + points * (ring + half);
        j = 0;
        short b2 = base + points * (ring + half + 1);
        do {
            idx[n] = a2 + j;
            idx[n + 1] = b2 + j;
            idx[n + 2] = a2 + j + 1;
            n += 3;
            idx[n] = b2 + j;
            idx[n + 1] = a2 + j + 1;
            idx[n + 2] = b2 + j + 1;
            n += 3;
            j++;
        } while (j < segments);
    }
    // All 1344 indices (0xA80 bytes: the game's rep movsd of 0x2A0 dwords at 0x323B6). A copy of 0x540
    // bytes (the index COUNT DrawEffectStrip passes) left the second half (rings 16-31) stale, and that
    // half of the sky dome was never drawn (mvp_loop28: the "black rectangle" at the top right).
    memcpy(indexDest, idx, sizeof(idx));
}

// FUNCTION: 0x000323d0
// No blending, alpha test or z-writes; z-test on; no culling.
void BeginEffectPass()
{
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZENABLE, TRUE);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
}

// FUNCTION: 0x000324a0
// Default culling back on, stages 0 and 1 disabled, stage 1 wrapping in v, textures unbound.
void EndEffectPass()
{
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_DISABLE);
    RwXbSetStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    RwXbSetStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    g_rwXbStageTexture[0] = NULL;
    g_rwXbStageTexture[1] = NULL;
}

// FUNCTION: 0x00032580
// (formerly not matching:  one swap at entry: the game does xorps xmm0 before loading g_sunTexA, ours loads it first; rest identical; tried: stage-texture store before/after pos and scale, if/else form, m declared first)
// Draws the effect quad strip for one pass (mode in EBX: 1, 4 or 6 draw; 2 and the rest do nothing).
void DrawEffectStrip(int mode)
{
    if (mode == 2)
        return;
    float scale = *(const float *)((char *)&g_graphicsManager + 0x670) - 1000.0f;
    g_rwXbStageTexture[0] = g_sunTexA ? g_effectTarget : 0;
    CVec4 pos = *(const CVec4 *)((char *)&g_graphicsManager + 0x660);
    __declspec(align(16)) float m[16];
    m[1] = 0.0f; m[2] = 0.0f; m[3] = 0.0f;
    m[4] = 0.0f; m[6] = 0.0f; m[7] = 0.0f;
    m[8] = 0.0f; m[9] = 0.0f; m[11] = 0.0f;
    m[12] = pos.x; m[13] = pos.y; m[14] = pos.z;
    m[0] = scale; m[5] = scale; m[10] = scale;
    m[15] = 1.0f;
    XGMATRIX world = *(XGMATRIX *)m;
    D3DDevice_SetStreamSource(0, g_effectVB, 0x20);
    if (mode == 1) {
        RwXbSetVertexShader(*(RwUInt32 *)((char *)&g_graphicsManager + 0x444));
        RwXbSetPixelShader(*(RwUInt32 *)((char *)&g_graphicsManager + 0x44C));
        g_rwXbStageTexture[1] = (void *)g_sunTexB;
        RwXbSetStageState(1, 1, 3);
    } else if (mode == 4) {
        RwXbSetVertexShader(*(RwUInt32 *)((char *)&g_graphicsManager + 0x448));
        RwXbSetPixelShader(*(RwUInt32 *)((char *)&g_graphicsManager + 0x44C));
        g_rwXbStageTexture[1] = (void *)g_sunTexC;
    } else if (mode == 6) {
        RwXbSetVertexShader(*(RwUInt32 *)((char *)&g_graphicsManager + 0x444));
        RwXbSetPixelShader(*(RwUInt32 *)((char *)&g_graphicsManager + 0x44C));
        g_rwXbStageTexture[1] = (void *)g_sunTexB;
    } else {
        return;
    }
    XGMatrixMultiply((XGMATRIX *)m, &world, (XGMATRIX *)((char *)&g_graphicsManager + 0x580));
    XGMatrixTranspose((XGMATRIX *)m, (const XGMATRIX *)m);      // xgraphicsltcg.lib, inlined by LTCG
    D3DDevice_SetVertexShaderConstant4(0x70, m);
    float half[4] = { krHalfFrame, 0.5f, 0.5f, 1.0f };
    D3DDevice_SetPixelShaderConstant(0, half, 1);
    LightDraw(5, 0x540, g_effectDrawArg);
    D3DDevice_SetStreamSource(0, NULL, 0);
}

// FUNCTION: 0x00032810
// Saves the current render target and depth buffer and renders into the effect target with no
// depth buffer (the same as CGraphicsManager::PushRenderTarget, 0x3C810, on globals).
void PushEffectTarget()
{
    D3DDevice_GetRenderTarget(&g_effectSavedTarget);
    D3DDevice_GetDepthStencilSurface(&g_effectSavedDepth);
    D3DDevice_SetRenderTarget(g_effectTarget, NULL);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// (q34x) `= 0` written out: LTCG keeps such globals in a block of their own (0x4A1C70-0x4A1F70), files in link order, not with the plain ones.
D3DVertexBuffer *g_effectVB = 0;                         // 0x004A1CF8 (q34x: these four from debug/entitymgr.cpp)
int g_effectDrawArg = 0;                                 // 0x004A1CFC
int g_effectDrawArg2 = 0;                                // 0x004A1D00
D3DSurface *g_effectTarget = 0;                          // 0x004A1D04
D3DSurface *g_effectSavedTarget = 0;                     // 0x004A1D08
D3DSurface *g_effectSavedDepth = 0;                      // 0x004A1D0C
SDomeVert g_domeVerts[33 * 8 - 1];                       // 0x004D7060 (q33x: from core/zerodata.cpp)
// ==== end of data ====
