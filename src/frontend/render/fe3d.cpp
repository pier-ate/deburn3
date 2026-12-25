// Front-end 3D helpers (config/tu_split.csv tu 336, 0xF2E70-0xF67B0, .CRT$XCU segment 317:
// headers H1 H2 H3 H5 H4).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/fe3d.h"
#include "core/rdataconst.h"
#include "frontend/feicons.h"           // CFeSpriteDef, g_feWhite
#include <xtl.h>
#include <string.h>
#include <stddef.h>
#include "core/colour.h"
#include "render/graphicsmgr.h"
#include "app/racetask.h"      // g_currentView
#include "physics/physicsdebug.h"       // BindShadowTexture
#include "cg1/twod.h"                   // g_2dState8F, g_2dBatchCount, Flush2D
#include "rw/rwcore.h"                  // RwXbSetRenderState
#include "cg1/viewcamera.h"
#include "core/conv.h"
#include "core/assign.h"
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)
static inline CVec4 MakeVec4(float x, float y, float z, float w)
{
    CVec4 c;
    c.x = x;
    c.y = y;
    c.z = z;
    c.w = w;
    return c;
}
extern void *g_fe_4645C4;  // 0x004645C4

// FUNCTION: 0x000f3170
// The two multiplies stay separate statements (written as one expression the compiler folds them
// into a single multiply by 182.04). Unsigned short targets convert on x87 through _ftol2.
void CSprite::SetAngles(float pitch, float yaw)
{
    float p = pitch * (1.0f / 180.0f);
    float y = yaw * (1.0f / 360.0f);
    angle0 = (unsigned short)(p * g_k3A69D0);
    angle1 = (unsigned short)(y * g_k3A69D0);
}

// FUNCTION: 0x000f31b0
void CSprite::SetScale(float x, float y)
{
    scale0 = (unsigned short)(x * g_k3A69D0);
    scale1 = (unsigned short)(y * g_k3A69D0);
}

// FUNCTION: 0x000f2e70
// (matched in the ddc project; the game recomputes the latitude clamp and lat*90-90 inside the column loop)
// Fills the globe's three vertex tables (up vector, direction, flat map position), one vertex per (row, column).
void CGlobeMesh::Build()
{
    int row = 0;
    CVec4 *vert = up;
    for (; row < kGlobeRows; row++) {
        for (int col = 0; col < kGlobeCols; col++, vert++) {
            float lat = (float)(row - 16) * 0.0625f;
            float lon = (float)(col - 32) * 0.03125f;
            float flatY = lat;
            if (flatY > g_k39922C)
                flatY = g_k39922C;
            else if (flatY < -0.875f)
                flatY = -0.875f;
            flatY *= 1.1428572f;
            vert[2 * kGlobeVerts] = Vec4Add(g_unitX * (lon * 2.0f), g_unitY * flatY);
            CMatrix lonRot;
            lonRot = CMatrix::Rotation(g_unitY, lon * -180.0f);
            vert[0].v = CMatrix::Rotation(lonRot.row[0], lat * 90.0f - 90.0f).row[1].v;
            vert[kGlobeVerts] = GlobeDirection(lon, lat);
        }
    }
}

// FUNCTION: 0x000f3000
// Rotation (0x11900) and TransformPoint (0x13CA0) are called out of line, as in the game, under the driver's
// inlining budget (HARNESS-LINK, esc9); both results are assigned (read back through the returned pointer).
// __stdcall: slot=EDI, lon=XMM0, lat on the stack, ret 4.
CVec4 __stdcall GlobeDirection(float lon, float lat)
{
    CMatrix m;
    m = CMatrix::Rotation(g_unitY, lon * -180.0f);
    if (lat > g_k39922C)
        lat = g_k39922C;
    else if (lat < -0.875f)
        lat = -0.875f;
    lat *= 1.1428572f;
    CVec4 p = Vec4Add(-g_unitZ, g_unitY * lat);
    CVec4 r;
    r = TransformPoint(m, p);
    return r;
}

// FUNCTION: 0x000f30f0
bool InitGlobeSprite(CFeSpriteDef *spr)
{
    CVec2 p(0.0f, 0.0f);                // named locals keep four separate stack slots
    CVec2 s(0.0f, 0.0f);
    spr->pos = p;
    spr->size = s;
    spr->colour = g_feWhite;
    spr->draw = DrawGlobe;
    g_globeMesh = (CGlobeMesh *)g_scratchLock.TryAcquire(g_localOwnerId);
    if (!g_globeMesh)
        return false;
    g_globeMesh->Build();
    return true;
}

// ---- 0x000F31E0 DrawGlobe: the front-end globe, drawn as line strips (lat/long grid) and textured strips ----
// The sprite draw callback `ctx` points 0x20 into the sprite: where (x, y, z), then the packed animation words
// that CSprite::SetAngles / SetScale (0xF3170 / 0xF31B0) store at sprite +0x2C..+0x32, then four state bytes.
struct SGlobeParams
{
    float          x, y, z;             // +0x00 where the globe is drawn (world units)
    unsigned short pitch;               // +0x0C 0..65535 -> 0..180 degrees
    unsigned short yaw;                 // +0x0E 0..65535 -> 0..360 degrees
    unsigned short spin;                // +0x10 0xFFFF = no fade of the sprite colour's alpha
    unsigned short flat;                // +0x12 0..65535: how far the globe is flattened onto the map
    unsigned char  alpha;               // +0x14
    unsigned char  phase;               // +0x15 0..0x7F reveals the grid, 0x80..0xFF the textured strips
    unsigned char  alpha2;              // +0x16
    signed char    mode;                // +0x17 texture/strip set (0, 1, 2)
};
typedef char CheckSize_SGlobeParams[sizeof(SGlobeParams) == 0x18 ? 1 : -1];

extern void *g_fe_4645B0;               // 0x004645B0 (g_carSlots + 0x598: the grid's texture)
extern void *g_fe_4645B4;               // 0x004645B4 (g_carSlots + 0x59C, mode 0)
extern void *g_fe_4645BC;               // 0x004645BC (g_carSlots + 0x5A4, mode 2)
extern void *g_fe_4645C0;               // 0x004645C0 (g_carSlots + 0x5A8, mode 1)
extern unsigned char g_fe_4A1D2B;       // 0x004A1D2B (textured pass flag)
extern unsigned char g_fe_4A1D2C;       // 0x004A1D2C (grid pass flag)
extern unsigned g_rsDefault93;          // 0x004D6B34
extern float g_debugQuadAlpha;          // 0x004A1D34
extern CVec4 g_feColourSelected;        // 0x00557890
void Present2D();                       // 0x001C6B30

// One vertex of the grid: the direction vertex is moved by the latitude offset, lerped to its up vector, put in
// view space through the globe matrix and lerped (by `flat`) towards its flat-map position.
// The scratch vectors every vertex expansion shares (one stack slot each in the game).
// Four SEPARATE function-scope vectors (tp, tq, ts, tr), not members of one struct: the game's frame ranks them one
// by one (p, q low, the spill slots, then s, r; a struct kept them adjacent: DrawGlobe 1708 -> 1490, w46a). A
// struct of references to them is not resolved by VC (1689), so they travel as four reference parameters.
#define GLOBE_TEMPS tp, tq, ts, tr
static __forceinline void GlobeVertex(int vi, const CGlobeMesh *g, int i, const CMatrix &m, CVec4 &tp, CVec4 &tq,
                                      CVec4 &ts, CVec4 &tr, CVec4 &d, const CVec4 &lat, const CVec4 &lon,
                                      float flat, unsigned colour)
{
    d = Vec4Add(g->dir[i], lat);
    tq = Lerp(d, g->up[i], 1.0f);
    tp = TransformPoint(m, tq);
    ts = Vec4Add(Vec4Add(Vec4Add(g->pos[i], lat), lon) * 100.0f, m.row[3]);     // one expression (m2b 1391 -> 1326)
    tr = Lerp(tp, ts, flat);
    float *pos = &g_globeMesh->quad[vi].x;
    pos[0] = tr.x;
    pos[1] = tr.y;
    pos[2] = tr.z;
    g_globeMesh->quad[vi].colour = colour;
}

// A strip vertex of the billboards: just the transformed up vector, with texture coordinates.
static __forceinline void GlobeUpVertex(int vi, const CVec4 &up, const CMatrix &m, CVec4 &tp, CVec4 &tq, CVec4 &ts,
                                        CVec4 &tr, unsigned colour, float u, float v)
{
    tq = up;
    tp = TransformPoint(m, tq);
    float *pos = &g_globeMesh->quad[vi].x;
    pos[0] = tp.x;
    pos[1] = tp.y;
    pos[2] = tp.z;
    g_globeMesh->quad[vi].colour = colour;
    float *uv = &g_globeMesh->quad[vi].u;
    uv[0] = u;
    uv[1] = v;
}

// The 2D library's batch flush (Flush2D 0x1C69C0) is expanded in place at the end of DrawGlobe.
extern unsigned      g_2dVSConst[8];            // 0x004A1AE0
extern int           g_2dPrimTable[][3];        // 0x003A7C28
extern int           g_2dPrim;                  // 0x004A1AD0
extern struct C2DVertex g_2dVerts[];            // 0x00752F78

static __forceinline void Flush2DInline(unsigned pending)
{
    D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);      // (b4x) d3d8ltcg's body expands here: shadow copy, then 0x34F9A0
    RwXbDrawWithState(g_2dPrimTable[g_2dPrim][0], pending, (int)g_2dVerts, 0x18);
    g_2dBatchCount = 0;
}

static __forceinline void FlushGlobeStrip(int prim, int count)
{
    D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
    RwXbDrawWithState(prim, count, (int)g_globeMesh->quad, 0x20);
}

// FUNCTION: 0x000f31e0 ?DrawGlobe@@YAXPAUCFeSpriteDef@@PAX@Z (NONMATCHING m2b 1391 -> 1287: the flat position is one expression (1326, frame still 0x374) and the moved direction d is one function-scope vector (1287, but the frame is then 0x334, four vectors too small). cB as tq / ts / cA with d local: 1307-1314; with td 1345-1420. The game's slot 0x220 holds cB and the product temporaries of the texture strips, 0xA0 / 0xB0 the first / second vertex's d of all six loops. k1b 1356 -> 1391: render state 0x97 is set to 1 before the grid (0xF36CC), this source had 0; the score rises because zero then stays in EDX as in the game but the frame moves. Driver: its five batch-draw stand-ins unfolded (-8). About 35 forms of the angles, the cap loops and the long-lines index: 1388 at best. w48l 1490 -> 1368 (skeleton diff 463 -> 151, 2075 insns vs the game's 2094, frame 0x374 = the game's: cA is ONE function-scope CVec4 reused for the billboard strip colour (`cA = g_feColourSelected` in place of a block-scope `sel`; the game's 0x2B0 slot holds both, ranked low and not shared with the Lerp temporaries) 1490 -> 1427; the V coordinate `float v = (float)cnt * k;` computed BEFORE the first vertex of each pair in the texture-strip loop and the three billboard loops (the game's cvtsi2ss + mulss sit at the top of the iteration and v stays in a register) 1427 -> 1379; `count >= 0x40` for the long-lines flush (game `cmp 0x40; jl`) -3; tried, no gain: cB at function scope (same score), alpha computed after `cA = spr->colour` (+2); left: cB game 0x220 shared with the vertex `d` temporaries (ours 0x90), loop IVs of the long-lines / texture loops anchor as pointers in ours (game: integer index IV, `lea esi,[edx+ecx-0x860]; shl esi,4`), the `d` slots of the first loops game 0xA0/0xB0 vs ours 0x1F0/0x210) | w46a 1708 -> 1490 (stack-slot rows 683 -> 515, skeleton diff 485 -> 463: the four per-vertex scratch vectors are SEPARATE function-scope CVec4 locals tp, tq, ts, tr passed as reference parameters, not members of one GlobeTemps struct: the game's frame has p 0x10, q 0x20, five spill slots, s 0x50, r 0x60, a struct kept them adjacent and the spill slots below; a struct of references to separate locals is not resolved (1689); left: frame 0x364 vs 0x374 (the game's lat/lon CVec4 sit at 0xA0/0xB0 next to the spill slots, ours at 0x1F0/0x210; cA/cB game 0x2B0/0x220 ours 0x90/0xA0; one 16-byte object at the top), the billboard loops take ONE `lea` of &tq and &m for both vertices where ours takes two (tq/m lea counts game 13, ours 16; a pair helper GlobeUpPair did not change it: 1502, reverted), c in a local slot [0x84] in the game and a spill slot in ours, slotrefs.py mis-attributes slots read after a call with pushed args still on the stack) | w39a 2347 -> 1708 (skeleton diff 848 -> 485, 2081 insns vs the game's 2094; 683 stack-slot rows, 408 moved, 150 operand, 48 regalloc left): THE BIG ONE was the long-lines loop's row index hoisted into a local, `int row = r * 65;` before the inner c loop and `i = row + c` (2286 -> 1711: count moves into EBX as the game's, the mesh is loaded per outer iteration, 12-instruction insert/delete pairs vanish; `r * 65 + c` inside the loop left count in a stack slot and the mesh in EBX); GlobeTemps member order p, q, s, r (-3); the same `col = k + 1` hoist in the texture loop: no change; cA/cB at function scope: no change. Earlier stages: the three billboard loops `cnt > -1; cnt--, r++` (the game: dec, add row, `cmp -1; jg`; `cnt >= 0` gives jns, `cnt >= 0` with `cnt--, r++` gives jge cmp 0) 2347 -> 2331; texture strip flush `count >= 3` (game cmp 3; jl) -> 2329; `phase < 0xFF` compute-first rowLim arm (game jae to the zero arm) -> 2317; the tail flush reads g_2dBatchCount once into a local (`pending`, the game keeps it in EBX and passes it to RwXbDrawWithState) -> 2286. Tried: escaping g_globeMesh in the driver again: 2693 (count then lands in EBX as in the game, but every vertex store reloads the global, the game's IV pointers vanish). Left: stack-slot order (the game's p/q temporaries sit at 0x10/0x20, s/r at 0x50/0x60 with the int spill slots 0x3C..0x4C between; ours p/q 0x30/0x40; frame 0x364 vs 0x374; cA/cB game 0x2B0/0x220), 408 moved rows (scheduling of the Lerp/Transform expansions), the lat-loop 16-byte slot packing; the texture loop's k IV anchors on pos (cmp 0x11030) where the game anchors on dir (cmp 0x410). w13c 2514 -> 2347, 2120 instructions vs the game's 2094: `switch (signed char mode)` with the cases in the game's physical order 2, 1, 0; vertex stores as `float *pos = &quad[vi].x` (x, y, z) + `quad[vi].colour` + `float *uv = &quad[vi].u` (u, v), which gives the game's three induction pointers (EAX x, EDX colour, ECX uv; three plain `.x/.y/.z` members give four); the second vertex of a pair indexed `(3 + k) * 65 + c` so the loop IV anchors on the first vertex (cmp 0x11850 / 0x18A10 as the game, `i + 65` gave 0x11C60 / 0x18E20); the texture strip loop `cnt >= 0` (cmp -1; jg); Flush2D expanded in place at the tail (TU-local Flush2DInline + harness stand-ins). Left: count lives in a stack slot and the mesh in EBX over the polar / texture / mode loops (the game keeps count in EBX and reloads `g_globeMesh` at each outer iteration and each flush; it started when the stores went through `quad[vi]`: `&quad[count++]` pointers kept count in EBX but gave one pointer), the long-lines loop anchors on dir (cmp 0x861) where the game anchors on pos (0x1923), frame 0x364 vs 0x374 and the slot order of cA/cB (game 0x2B0 / 0x220, ours low), the mode loops are 2-4 instructions longer, texture strip loop 5 shorter. Tried without gain: escaping g_globeMesh in the driver (2753: DrawGlobeQuads/Backdrop reload per store), `r * 65 + (c + 1)` for the long-lines second vertex, esc495 2524 -> 2514: 1/65535 read from the .rdata object g_k3B1EBC (constset: the literal, even through a float local, folded `pitch * 180 * k` / `yaw * 360 * k` into 0.0027466 / 0.0054932, which the game's pool lacks; the game keeps k in XMM1 from 0xF32D4); ours has ~100 fewer instructions than the game in this build (1997 vs 2094); esc433: latScale = `0.0f - latK` with the product named first (one expression folded to * -1.1428572f), 2535 -> 2524; first full body, 2093 instructions = the game's count; frame 0x364 vs the game's 0x374, ctx in EBX (game EDI, with the zero kept in EBX), the per-vertex 16-byte temporaries pack differently (the game's `d` slots differ per loop), the game inlines Flush2D at the tail (ours calls it), scalar set-up scheduled differently; tried: function-scope shared temps (GlobeTemps q/p/s/r: frame 0x434 -> 0x364), cA/cB block-scoped and cC = t.r (no change), CVec4 assignment copies)
void DrawGlobe(CFeSpriteDef *spr, void *ctxp)
{
    SGlobeParams *ctx = (SGlobeParams *)ctxp;

    // Colours: the sprite's with its alpha scaled, with the fade alpha, and a dimmed copy for the grid lines.
    CVec4 tp, tq, ts, tr;
    CVec4 td;                           // GlobeVertex's moved direction, one vector for all its expansions (m2b)
    float alpha = (float)ctx->alpha * 0.003921569f;
    CRGBA colA, colB, colC;
    CVec4 cA;                           // also the strip colour of the billboards below (the game's one slot)
    CVec4 cB;
    {
        cA = spr->colour;
        cA.w = cA.w * alpha;
        cB = spr->colour;
        if (ctx->spin != 0xFFFF)
            cB.w = 0.0f;
        float shade = alpha * g_k3A55F8 + 0.25f;
        tr.x = shade * 0.8156863f;
        tr.y = shade * 0.8980392f;
        tr.z = shade;
        tr.w = 1.0f;
        tr = tr * spr->colour;
        colA.Set(cA);
        colB.Set(cB);
        colC.Set(tr);
    }

    // esc495: the game loads 1/65535 once (XMM1, 0xF32D4) and multiplies by 180/360 first, unfolded;
    // a literal (or a float local holding it) folds `x * 360 * k` into one constant (0.0054932, not in
    // the game's pool), so it is read from the .rdata object
    float k = g_k3B1EBC;
    float flat = (float)ctx->flat * k;
    float pitchDeg = (float)ctx->pitch * 1.8e+02f * k;
    float keep = 1.0f - flat;
    float lon0 = (float)ctx->yaw * 3.6e+02f * k
               - (float)ctx->spin * k * keep * 28.125f;
    if (lon0 < 0.0f)
        lon0 += 3.6e+02f;

    if (g_2dState8F != true) {
        if (g_2dBatchCount > 0)
            Flush2D();
        RwXbSetRenderState(0x8F, 1);
        g_2dState8F = true;
    }
    if (g_2dBatchCount > 0)
        Flush2D();
    HudEndBatch();

    int n = (int)(lon0 * 0.17777778f);
    lon0 = lon0 - (float)n * 5.625f;

    CMatrix mx;
    mx = CMatrix::Rotation(g_unitX, 0.0f - pitchDeg * keep);
    CMatrix my;
    my = CMatrix::Rotation(g_unitY, 0.0f - lon0);
    CMatrix m;
    m = my * mx;
    m.row[0] = m.row[0] * 100.0f;
    m.row[1] = m.row[1] * 100.0f;
    m.row[2] = m.row[2] * 100.0f;
    m.row[3].x = ctx->x;
    m.row[3].y = ctx->y;
    m.row[3].z = ctx->z;

    BeginDebugDraw();
    g_debugQuadAlpha = 0.0f;
    RwXbSetRenderState(0x3D, 0);
    DrawGlobeQuads(&m.row[3]);

    // The globe's latitude (y) and longitude (x) offsets of every vertex.
    float latDeg = pitchDeg * 0.011111111f;
    if (latDeg > g_k39922C)
        latDeg = g_k39922C;
    else if (latDeg < -0.875f)
        latDeg = -0.875f;
    float latK = latDeg * 1.1428572f;
    float latScale = 0.0f - latK;   // esc433: one expression folds to latDeg * -1.1428572f (not in the game's pool)
    CVec4 lat = g_unitY * latScale;
    CVec4 lon = g_unitX * (lon0 * (1.0f / 180.0f));

    BindShadowTexture(0);
    RwXbSetRenderState(0x40, 0);
    g_fe_4A1D2C = 1;
    RwXbSetRenderState(0x97, 1);        // on for the globe's lines (0xF36CC stores 1; this source had 0 until k1b)
    colC.a = 0x80;
    unsigned lineColour = *(unsigned *)&colC;

    int parity = n % 2;
    int lim;
    if (ctx->phase < 0x80)
        lim = 0x41 - ((int)ctx->phase * 0x41) / 0x80;
    else
        lim = 0;

    int count = 0;
    // Latitude lines: every other column, rows 2..30.
    for (int c = parity; c < 0x41; c += 2) {
        if (c < lim)
            continue;
        for (int k = 0; k < 28; k++) {
            int i = (2 + k) * 65 + c;
            GlobeVertex(count++, g_globeMesh, i, m, GLOBE_TEMPS, td, lat, lon, flat, lineColour);
            GlobeVertex(count++, g_globeMesh, (3 + k) * 65 + c, m, GLOBE_TEMPS, td, lat, lon, flat, lineColour);
        }
        if (count > 0) {
            FlushGlobeStrip(2, count);
            count = 0;
        }
    }
    // The two polar caps: every fourth column over the first and the last two rows.
    for (int c = parity; c < 0x41; c += 4) {
        if (c < lim)
            continue;
        for (int k = 0; k < 2; k++) {
            int i = k * 65 + c;
            GlobeVertex(count++, g_globeMesh, i, m, GLOBE_TEMPS, td, lat, lon, flat, lineColour);
            GlobeVertex(count++, g_globeMesh, (1 + k) * 65 + c, m, GLOBE_TEMPS, td, lat, lon, flat, lineColour);
        }
        for (int k = 0; k < 2; k++) {
            int i = (30 + k) * 65 + c;
            GlobeVertex(count++, g_globeMesh, i, m, GLOBE_TEMPS, td, lat, lon, flat, lineColour);
            GlobeVertex(count++, g_globeMesh, (31 + k) * 65 + c, m, GLOBE_TEMPS, td, lat, lon, flat, lineColour);
        }
        if (count > 0) {
            FlushGlobeStrip(2, count);
            count = 0;
        }
    }
    // Longitude lines: every other row.
    for (int r = 0; r < 33; r += 2) {
        int row = r * 65;
        for (int c = 0; c < 64; c++) {
            if (c < lim)
                continue;
            int i = row + c;
            GlobeVertex(count++, g_globeMesh, i, m, GLOBE_TEMPS, td, lat, lon, flat, lineColour);
            GlobeVertex(count++, g_globeMesh, i + 1, m, GLOBE_TEMPS, td, lat, lon, flat, lineColour);
            if (count >= 0x40) {
                FlushGlobeStrip(2, count);
                count = 0;
            }
        }
        if (count > 0) {
            FlushGlobeStrip(2, count);
            count = 0;
        }
    }

    RwXbSetRenderState(0x40, 1);
    g_fe_4A1D2C = 0;
    RwXbSetRenderState(0x97, 0);
    BindShadowTexture(g_fe_4645B0);
    count = 0;
    if (ctx->phase >= 0x80) {
        g_fe_4A1D2B = 1;
        RwXbSetRenderState(0x93, g_rsDefault93);
        int rowLim;
        if (ctx->phase < 0xFF)
            rowLim = ((0x80 - (int)ctx->phase) * 0x21) / 0x7F + 0x21;
        else
            rowLim = 0;
        int left = n + 0x40;
        // Textured strips of the globe: one strip per column, rows below rowLim skipped.
        for (int k = 0; k < 0x41; k++) {
            for (int r = 0, cnt = 0x20; cnt >= 0; r++, cnt--) {
                if (r < rowLim)
                    continue;
                int i = r * 65 + k + 1;
                float v = (float)cnt * 0.03125f;
                GlobeVertex(count, g_globeMesh, i, m, GLOBE_TEMPS, td, lat, lon, flat, *(unsigned *)&colA);
                float *uv = &g_globeMesh->quad[count].u;
                uv[0] = (float)(left - 1) * 0.015625f;
                uv[1] = v;
                count++;
                GlobeVertex(count, g_globeMesh, i - 1, m, GLOBE_TEMPS, td, lat, lon, flat, *(unsigned *)&colA);
                uv = &g_globeMesh->quad[count].u;
                uv[0] = (float)left * 0.015625f;
                uv[1] = v;
                count++;
            }
            if (count >= 3) {
                FlushGlobeStrip(6, count);
                count = 0;
            }
            left--;
        }

        cA = g_feColourSelected;
        cA.w = (float)ctx->alpha2 * 0.003921569f * g_feColourSelected.w;
        colA.Set(cA);
        unsigned stripColour = *(unsigned *)&colA;

        // Three billboard strips (the sky, the ring, the clouds) of the up vectors, picked by `mode`.
        switch (ctx->mode) {
        case 2:
            BindShadowTexture(g_fe_4645BC);
            {
            int base = n + 0x310;
            for (int o = 16; o > 0; o--, base += 1) {
                for (int r = 0, cnt = 16; cnt > -1; cnt--, r++) {
                    const CVec4 *row = g_globeMesh->up + base + r * 65;
                    float v = (float)cnt * 0.0625f;
                    GlobeUpVertex(count++,row[1], m, GLOBE_TEMPS, stripColour,
                                  (float)(o - 1) * 0.0625f, v);
                    GlobeUpVertex(count++,row[0], m, GLOBE_TEMPS, stripColour,
                                  (float)o * 0.0625f, v);
                }
                if (count > 0) {
                    FlushGlobeStrip(6, count);
                    count = 0;
                }
            }
            }
            break;
        case 1:
            BindShadowTexture(g_fe_4645C0);
            {
            int base = n + 0x4E8;
            for (int o = 16; o > 0; o--, base += 1) {
                for (int r = 0, cnt = 8; cnt > -1; cnt--, r++) {
                    const CVec4 *row = g_globeMesh->up + base + r * 65;
                    float v = (float)cnt * 0.125f;
                    GlobeUpVertex(count++,row[1], m, GLOBE_TEMPS, stripColour,
                                  (float)(o - 1) * 0.0625f, v);
                    GlobeUpVertex(count++,row[0], m, GLOBE_TEMPS, stripColour,
                                  (float)o * 0.0625f, v);
                }
                if (count > 0) {
                    FlushGlobeStrip(6, count);
                    count = 0;
                }
            }
            }
            break;
        case 0:
            BindShadowTexture(g_fe_4645B4);
            {
            int base = n + 0x3F8;
            for (int o = 16; o > 0; o--, base += 1) {
                for (int r = 0, cnt = 8; cnt > -1; cnt--, r++) {
                    const CVec4 *row = g_globeMesh->up + base + r * 65;
                    float v = (float)cnt * 0.125f;
                    GlobeUpVertex(count++,row[1], m, GLOBE_TEMPS, stripColour,
                                  (float)(o - 1) * 0.0625f, v);
                    GlobeUpVertex(count++,row[0], m, GLOBE_TEMPS, stripColour,
                                  (float)o * 0.0625f, v);
                }
                if (count > 0) {
                    FlushGlobeStrip(6, count);
                    count = 0;
                }
            }
            }
            break;
        }
        g_fe_4A1D2B = 0;
        RwXbSetRenderState(0x93, 0);
    }

    float angle;
    if (ctx->phase < 0x7F)
        angle = (float)(0x41 - lim) * 5.5384617f + lon0;
    else
        angle = 360.0f;
    DrawGlobeBackdrop(&m.row[3], *(unsigned *)&colB, angle);
    ResetAlphaBlend();
    Present2D();
    if (g_2dState8F) {
        unsigned pending = g_2dBatchCount;
        if (pending > 0)
            Flush2DInline(pending);
        RwXbSetRenderState(0x8F, 0);
        g_2dState8F = false;
    }
}

// The backdrop's uv rectangle: two CVec2 corners (the game's frame keeps it 8-aligned, which four plain floats are not).
struct SUvCorners { CVec2 a, b; };

static inline SUvCorners MakeUvRect(float u0, float v0, float u1, float v1)
{
    SUvCorners r;
    r.a.x = u0;
    r.a.y = v0;
    r.b.x = u1;
    r.b.y = v1;
    return r;
}

static __forceinline void SetBackdropVertex(int i, const CVec4 &p, unsigned colour, float u, float v)
{
    CGlobeMesh *const mesh = g_globeMesh;
    // AssignRef: only these forms keep the game's store order (core/assign.h; 0xF5D50 375 -> 130)
    AssignRef(mesh->quad[i].x, p.x);
    AssignRef(mesh->quad[i].y, p.y);
    mesh->quad[i].z = p.z;
    AssignRef(mesh->quad[i].colour, colour);
    mesh->quad[i].u = u;
    mesh->quad[i].v = v;
}

static inline void DrawGlobeQuad()
{
    CGlobeMesh *const mesh = g_globeMesh;
    D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
    RwXbDrawWithState(6, 4, (int)mesh->quad, 0x20);
}

// FUNCTION: 0x000f5d50 ?DrawGlobeBackdrop@@YAXPBUCVec4@@IM@Z (j1b 130 -> 0: the uv rectangle is two CVec2 (8-aligned slot in the game, 110), t per quad (102), the driver calls DrawGlobe from an aligned provider (18: the early `add esp,4` after Rotation; the link had it already), y per quad (8: the scale / y slots), the colour's address exposed and its value copied after the texture bind (0). Older notes. h18b: 130 holds: Rotation called in both arms 220, m copy-initialised 226, rows copied one by one 143, the angle as if or ternary 138 / 130, m at function level 130. h8p 375 -> 130: the vertex helper reads the mesh
// once into a local and stores x, y and the colour through AssignRef (the quad address is no longer hoisted and the store
// order is the game's); scale, size and uv are declared before they are assigned, t before p. One cause is left: the game
// pops Rotation's pushed slot (`add esp,4`) before the first TransformPoint, ours at the end of the quad, which moves every
// [esp+n] of the first quarter by 4; Rotation in a scope, a switch, an inline helper or `for (;;) { .. break; }`,
// TransformPoint + where in a helper: all 130. Older notes: w51b (375, no change: conv lines SAME; the game does not hoist mesh+0x19230 above a quad's vertex stores (`add esi,0x19230; push esi` after the shader constant call), ours does and spills it across the TransformPoint calls; tried the argument as &quad[0] / a local SGlobeVertex *, u-colour-v store order 381, size before scale 434, size after BindShadowTexture 415, size as const CVec2 & 489, scale after Bind 446) | w19d (375, no change; the draft is the game's shape, 499 vs 502 instructions): the 78 stack-slot rows come from one swap, game scale at ebp-slot 0x50 below size at 0x58 (ours size 0x50, scale 0x58), plus the MakeUvRect temporary at 0x10 (ours 0x20); computing the last block's y before x moved the score to 398 (not kept); the game loads the mesh once per quad and stores the colour between the u load and u store, ours stores it first through eax and keeps `lea esi,[eax+0x19230]` for the push; 85.8%: instructions, corners and uvs follow the
// game; scale is computed before size is copied (that order gives the game's `size.x` load, `mulss [where+8]`); the uv
// rect is built in MakeUvRect's local and copied out, as the game does. Left: the game doesn't CSE the quad base
// (stores [esi+0x19230..], then `add esi,0x19230; push esi`), ours keeps mesh+0x19230 from the first vertex and spills
// it; the game pops the Rotation push before the first TransformPoint (ours defers it); scale/size/x/y slots and the
// colour load/store schedule differ; esc442 (375): the game's slots after the Rotation push are x 0x4C, scale 0x50,
// y 0x54, size 0x58 (ours scale 0x58, size 0x50); `CVec2 size;` declared before scale and assigned after: no change
// (375); no look-alike; a slot/scheduling case for the permuter)
// DrawGlobeQuads' textured twin: the quad around `where` is split into four quarters (half extents hw, hh scaled by
// 500 / where->z); when `angle` >= 180 the two left quarters are built through a rotation of (angle - 270) degrees
// (0 from 270 on) about Y, the right quarters are always flat. Every vertex is offset by `where`.
extern void *g_fe_4645C4;               // 0x004645C4 (g_carSlots + 0x5AC: the texture bound by BindShadowTexture)

extern void *g_fe_4645C4;

void DrawGlobeBackdrop(const CVec4 *where, unsigned colourArg, float angle)
{
    CONV_EXPOSE(colourArg);             // matching: the argument is read once, after the texture bind (0xF5D9E)
    float scale;
    CVec2 size;
    scale = g_k3A2808 / where->z;
    size = g_currentView->m_viewWindow;
    BindShadowTexture(g_fe_4645C4);
    unsigned colour = colourArg;
    SUvCorners uv;
    uv = MakeUvRect(0.001953125f, 0.001953125f, 0.9980469f, 0.9980469f);
    float x;
    CVec4 p;                           // t in a scope per quad: MakeUvRect's local then shares its slot, as in the game

    if (angle >= 1.8e+02f) {
        float rot = angle >= 2.7e+02f ? 0.0f : angle - 1.8e+02f - 9e+01f;
        CMatrix m;
        m = CMatrix::Rotation(g_unitY, rot);

        {
        CVec4 t;
        x = 0.0f - ((size.x * where->z) * 0.8125f) * scale;
        float y = ((size.y * where->z) * 1.0833334f) * scale;
        p.x = 0.0f;
        p.y = y;
        p.z = 0.0f;
        t = TransformPoint(m, p);
        t += *where;
        SetBackdropVertex(0, t, colour, uv.b.x, uv.a.y);
        p.x = x;
        p.y = y;
        p.z = 0.0f;
        t = TransformPoint(m, p);
        t += *where;
        SetBackdropVertex(1, t, colour, uv.a.x, uv.a.y);
        p.x = 0.0f;
        p.y = 0.0f;
        p.z = 0.0f;
        t = TransformPoint(m, p);
        t += *where;
        SetBackdropVertex(2, t, colour, uv.b.x, uv.b.y);
        p.x = x;
        p.y = 0.0f;
        p.z = 0.0f;
        t = TransformPoint(m, p);
        t += *where;
        SetBackdropVertex(3, t, colour, uv.a.x, uv.b.y);
        DrawGlobeQuad();
        }

        {
        CVec4 t;
        x = 0.0f - ((size.x * where->z) * 0.8125f) * scale;
        float y = 0.0f - ((size.y * where->z) * 1.0833334f) * scale;
        p.x = 0.0f;
        p.y = 0.0f;
        p.z = 0.0f;
        t = TransformPoint(m, p);
        t += *where;
        SetBackdropVertex(0, t, colour, uv.b.x, uv.b.y);
        p.x = x;
        p.y = 0.0f;
        p.z = 0.0f;
        t = TransformPoint(m, p);
        t += *where;
        SetBackdropVertex(1, t, colour, uv.a.x, uv.b.y);
        p.x = 0.0f;
        p.y = y;
        p.z = 0.0f;
        t = TransformPoint(m, p);
        t += *where;
        SetBackdropVertex(2, t, colour, uv.b.x, uv.a.y);
        p.x = x;
        p.y = y;
        p.z = 0.0f;
        t = TransformPoint(m, p);
        t += *where;
        SetBackdropVertex(3, t, colour, uv.a.x, uv.a.y);
        DrawGlobeQuad();
        }
    }

    {
    CVec4 t;
    x = ((size.x * where->z) * 0.8125f) * scale;
    float y = ((size.y * where->z) * 1.0833334f) * scale;
    t.x = x;
    t.y = y;
    t.z = 0.0f;
    t += *where;
    SetBackdropVertex(0, t, colour, uv.a.x, uv.a.y);
    t.x = 0.0f;
    t.y = y;
    t.z = 0.0f;
    t += *where;
    SetBackdropVertex(1, t, colour, uv.b.x, uv.a.y);
    t.x = x;
    t.y = 0.0f;
    t.z = 0.0f;
    t += *where;
    SetBackdropVertex(2, t, colour, uv.a.x, uv.b.y);
    t.x = 0.0f;
    t.y = 0.0f;
    t.z = 0.0f;
    t += *where;
    SetBackdropVertex(3, t, colour, uv.b.x, uv.b.y);
    DrawGlobeQuad();
    }

    CVec4 t;
    x = ((size.x * where->z) * 0.8125f) * scale;
    float y = 0.0f - ((size.y * where->z) * 1.0833334f) * scale;
    t.x = x;
    t.y = 0.0f;
    t.z = 0.0f;
    t += *where;
    SetBackdropVertex(0, t, colour, uv.a.x, uv.b.y);
    t.x = 0.0f;
    t.y = 0.0f;
    t.z = 0.0f;
    t += *where;
    SetBackdropVertex(1, t, colour, uv.b.x, uv.b.y);
    t.x = x;
    t.y = y;
    t.z = 0.0f;
    t += *where;
    SetBackdropVertex(2, t, colour, uv.a.x, uv.a.y);
    t.x = 0.0f;
    t.y = y;
    t.z = 0.0f;
    t += *where;
    SetBackdropVertex(3, t, colour, uv.b.x, uv.a.y);
    DrawGlobeQuad();
}

static __forceinline void SetQuadVertex(CGlobeMesh *const mesh, int i, float x, float y, float z, const unsigned &colour)
{
    mesh->quad[i].x = x;
    mesh->quad[i].y = y;
    mesh->quad[i].z = z;
    AssignRef(mesh->quad[i].colour, colour);    // keeps each vertex's stores together (core/assign.h)
}

// A vertex at (x, y, 0) from `where`.
static __forceinline void SetQuadVertexAt(CGlobeMesh *const mesh, int i, float x, float y, const CVec4 &where,
                                          const unsigned &colour)
{
    CVec4 t;
    t.x = x;
    t.y = y;
    t.z = 0.0f;
    t += where;
    SetQuadVertex(mesh, i, t.x, t.y, t.z, colour);
}

// The four vertices of the rectangle (x0, y0) - (x1, y1).
static __forceinline void SetQuadBand(CGlobeMesh *const mesh, const float &x0, const float &y0, const float &x1,
                                      const float &y1, float z, const unsigned &colour)
{
    SetQuadVertex(mesh, 0, x0, y0, z, colour);
    SetQuadVertex(mesh, 1, x1, y0, z, colour);
    SetQuadVertex(mesh, 2, x0, y1, z, colour);
    SetQuadVertex(mesh, 3, x1, y1, z, colour);
}

// t8x (10 forms, 31 holds): in the volatile size.y form (60) 1.0's key is 144 and top's 140; two more temporaries in that block would give the game's
// tie at 160. Whole expressions per vertex 215, products in a CVec2 69, exposed view size 138-144, size.x in equal arms 60.
// m47x (54 builds, 31 holds; 22 and 17 in scratch, build/agent_m47x/sf5*.py): `where` copied and added as `mesh ? w : w` in ONE vertex of strip 3 gives the
// tie at 160 and strip 1 is right (22; a second vertex breaks strip 2). With `sy = volatile where->z; sy *= size.y;` strip 3's registers are right too (17).
// Left there: size.x / nx in XMM3 / XMM4 in strip 2 (keys tie at 80, size.x is defined first; nx read volatile exchanges them but breaks the tie at 160)
// and the operand order of sy (game: size.y times [where->z]; y as the first statement 53-58, in one expression 60).
// FUNCTION: 0x000f59b0 DrawGlobeQuads (NONMATCHING 31; m18r unchanged, 49 forms: `sx = where->z * size.x; sy = volatile size.y * where->z;` gives the game's sx / sy instructions, but 1.0 / top then turn in strip 1 (45-60); m16r unchanged, 44 forms: 14 in scratch: `z * size.x` first, then size.y and a second where->z both read volatile for sy; left there size.x / nx exchanged (XMM4 / XMM3) in the second strip and the second z loaded apart from its mulss; m8r unchanged, ~56 forms: two volatile z reads with size.y first and the y pair before the x pair 45 (the third strip then agrees but for the zero's register), dead vectors 31; m3b ~42 forms, no move: two z reads, plain or volatile, 69; y1 before y0 65; equal-arm ternaries on top / nx 160-185; CVec2 forms 69-125. h15b 54 -> 31: `where->z` in a local and the third strip's x products before its y products. Left: 1.0f / top (XMM2 / XMM1) and size.x / size.y (XMM4 / XMM3) crossed in the first strip, and the shared z load (two loads as in the game: 69). h14b 134 -> 54: one mesh pointer per strip, the two bands through
// SetQuadBand, the third strip through SetQuadVertexAt, the draw's helper reads the mesh again. h8p 234 -> 134: each vertex's colour is stored through AssignRef, which
// keeps the vertex's four stores together, `size` is assigned after its declaration, CONV_STACK(where) dropped (`where`
// still arrives on the stack). The mesh is in ESI from the second strip on; left: the first strip still hoists
// `lea esi,[eax+0x19230]`, and the XMM choices around the 0.704 / -0.717 products. Older notes: w58b 269 -> 234: the four vertex stores of each quad vertex go through one file-local `SetQuadVertex(mesh, i, x, y, z, colour)` and the draw through a file-local `FlushGlobeQuad(mesh)` (269 -> 264 -> 261 -> 234 as the three strips were converted; a local `mesh = g_globeMesh` per strip changes nothing; the quad address as `(int)mesh + offsetof(quad)` instead of `mesh->quad` changes nothing); left: the game keeps the mesh in ESI across the vertex-shader-constant call and does `add esi,0x19230` at the push, ours hoists `lea ebx,[eax+0x19230]` above the call and keeps that in EBX (the game's `where` is EBX loaded first, colour EDI, mesh ESI; ours edi/esi/ebx), the game stores x, y, z, colour of each vertex in source order where ours stores y first, 174 vs 176 insns; esc433: CONV_STACK(where) (the game reads it from [ebp+8]; ours took it in EDI) 290 -> 269, frame 0x24 = the game's; left: the game stores each vertex x, y, z, colour in source order with the mesh in ESI and `add esi,0x19230` only at the draw push, ours clusters stores by value (q0.y, q1.y first) and hoists `lea ebx,[mesh+0x19230]`. Earlier: instruction mix, constants and calls agree; game keeps the mesh pointer in ESI, the colour in EDI and a 0x24 frame (the CVec4 temp at +0x14 holds the third strip), ours puts the quad address in EBX and a 0x18 frame, and orders the vertex stores differently; tried: CRGBA vs unsigned vertex colour, quad pointer local vs direct member stores, escaped g_globeMesh (reloads every store), CVec4 temp reuse)
// Draws the globe's backdrop as three triangle strips of black quads: the top and bottom bands of the
// view (scaled 0.704 / -0.717 of its height) and a band around `where` (x, y, scale in z).
void DrawGlobeQuads(const CVec4 *where)
{
    CONV_STACK(where);                  // the game reads it from [ebp+8]; the whole-program link takes it in EDI without the pin
    CVec2 size;
    size = g_currentView->m_viewWindow;
    CRGBA black;
    black.r = 0;
    black.b = 0;
    black.g = 0;
    black.a = 0;
    BindShadowTexture(0);
    float nx = -size.x;
    CGlobeMesh *mesh = g_globeMesh;
    float top = size.y * 0.704166651f;
    SetQuadBand(mesh, size.x, size.y, nx, top, 1.0f, *(unsigned *)&black);
    DrawGlobeQuad();
    float bottom = size.y * -0.716666639f;
    mesh = g_globeMesh;
    float ny = -size.y;
    SetQuadBand(mesh, size.x, bottom, nx, ny, 1.0f, *(unsigned *)&black);
    DrawGlobeQuad();
    float z = where->z;
    float sx = z * size.x;
    float sy = size.y * z;
    float x1 = sx * -0.8125f;           // h15b: x before y, the negative one first (54 -> 31 with the z local)
    float x0 = sx * 0.8125f;
    float y0 = sy * 1.08333337f;
    float y1 = sy * -1.08333337f;
    mesh = g_globeMesh;
    SetQuadVertexAt(mesh, 0, x0, y0, *where, *(unsigned *)&black);
    SetQuadVertexAt(mesh, 1, x1, y0, *where, *(unsigned *)&black);
    SetQuadVertexAt(mesh, 2, x0, y1, *where, *(unsigned *)&black);
    SetQuadVertexAt(mesh, 3, x1, y1, *where, *(unsigned *)&black);
    DrawGlobeQuad();
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
// ==== end datadefs ====
// (b4x) The unit axes, static bytes in the game (core/vec4init.h).
SVec4Init g_unitXData = { 1.0f, 0.0f, 0.0f, 0.0f };      // 0x00408F10
SVec4Init g_unitYData = { 0.0f, 1.0f, 0.0f, 0.0f };      // 0x00408F20
SVec4Init g_unitZData = { 0.0f, 0.0f, 1.0f, 0.0f };      // 0x00408F30

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_k39922C = 0.875f;                   // 0x0039922C
extern const float g_k3A69D0 = 65535.0f;                 // 0x003A69D0
void *g_fe_4645B0;                                       // 0x004645B0
void *g_fe_4645B4;                                       // 0x004645B4
void *g_fe_4645BC;                                       // 0x004645BC
void *g_fe_4645C0;                                       // 0x004645C0
void *g_fe_4645C4;                                       // 0x004645C4
unsigned char g_fe_4A1D2B;                               // 0x004A1D2B
unsigned char g_fe_4A1D2C;                               // 0x004A1D2C
// ==== end of data ====
