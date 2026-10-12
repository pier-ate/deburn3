// Front-end 3D helpers (config/tu_split.csv tu 336, 0xF2E70-0xF67B0, .CRT$XCU segment 317:
// headers H1 H2 H3 H5 H4).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/fe3d.h"
#include "frontend/feicons.h"           // CFeSpriteDef, g_feWhite
#include <xtl.h>
#include "core/colour.h"
#include "render/graphicsmgr.h"
#include "app/racetask.h"      // g_currentView
#include "physics/physicsdebug.h"       // BindShadowTexture
#include "cg1/twod.h"                   // g_2dState8F, g_2dBatchCount, Flush2D
#include "rw/rwcore.h"                  // RwXbSetRenderState
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)

// FUNCTION: 0x000f3170
// The two multiplies stay separate statements (written as one expression the compiler folds them
// into a single multiply by 182.04). Unsigned short targets convert on x87 through _ftol2.
void CSprite::SetAngles(float pitch, float yaw)
{
    float p = pitch * (1.0f / 180.0f);
    float y = yaw * (1.0f / 360.0f);
    angle0 = (unsigned short)(p * 65535.0f);
    angle1 = (unsigned short)(y * 65535.0f);
}

// FUNCTION: 0x000f31b0
void CSprite::SetScale(float x, float y)
{
    scale0 = (unsigned short)(x * 65535.0f);
    scale1 = (unsigned short)(y * 65535.0f);
}

// FUNCTION: 0x000f2e70  (NONMATCHING: the game recomputes the latitude clamp and lat*90-90 inside the column loop (lat lives in its stack slot, reloaded after each call) where this hoists them; also the out-of-line CMatrix::Rotation (0x11900: axis=EAX, slot pushed) has another convention here. tried: address-taken lat)
// Fills the globe's three tables, one vertex per (row, column).
void CGlobeMesh::Build()
{
    int n = 0;
    for (int i = 0; i < kGlobeRows; i++) {
        float lat = (float)(i - 16) * 0.0625f;
        for (int j = 0; j < kGlobeCols; j++) {
            float lon = (float)(j - 32) * 0.03125f;

            float c = lat;
            if (c > 0.875f)
                c = 0.875f;
            else if (c < -0.875f)
                c = -0.875f;
            c *= 1.1428572f;
            pos[n] = Vec4Add(g_unitX * (lon * 2.0f), g_unitY * c);

            CMatrix m1 = CMatrix::Rotation(g_unitY, lon * -180.0f);
            CMatrix m2 = CMatrix::Rotation(m1.row[0], lat * 90.0f - 90.0f);
            up[n] = m2.row[1];
            dir[n] = GlobeDirection(lon, lat);
            n++;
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
    if (lat > 0.875f)
        lat = 0.875f;
    else if (lat < -0.875f)
        lat = -0.875f;
    lat *= 1.1428572f;
    CVec4 p = Vec4Add(-g_unitZ, g_unitY * lat);
    CVec4 r;
    r = TransformPoint(m, p);
    return r;
}

// FUNCTION: 0x000f30f0  (NONMATCHING: draw-callback store comes after the g_localOwnerId load, and the first pos store is scheduled earlier; tried CVec4/raw temps, sequential statements; M39: temporary CVec2 for pos only (7 lines, best), both temporaries, owner local before the draw store, draw before colour, raw pos.x/y)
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
    unsigned char  mode;                // +0x17 texture/strip set (0, 1, 2)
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
struct GlobeTemps
{
    CVec4 q, p, s, r;
};

static __forceinline void GlobeVertex(SGlobeVertex *o, const CGlobeMesh *g, int i, const CMatrix &m, GlobeTemps &t,
                                      const CVec4 &lat, const CVec4 &lon, float flat, unsigned colour)
{
    CVec4 d = Vec4Add(g->dir[i], lat);
    t.q = Lerp(d, g->up[i], 1.0f);
    t.p = TransformPoint(m, t.q);
    t.s = Vec4Add(Vec4Add(g->pos[i], lat), lon) * 100.0f;
    t.s = Vec4Add(t.s, m.row[3]);
    t.r = Lerp(t.p, t.s, flat);
    o->x = t.r.x;
    o->y = t.r.y;
    o->z = t.r.z;
    o->colour = colour;
}

// A strip vertex of the billboards: just the transformed up vector, with texture coordinates.
static __forceinline void GlobeUpVertex(SGlobeVertex *o, const CVec4 &up, const CMatrix &m, GlobeTemps &t,
                                        unsigned colour, float u, float v)
{
    t.q = up;
    t.p = TransformPoint(m, t.q);
    o->x = t.p.x;
    o->y = t.p.y;
    o->z = t.p.z;
    o->colour = colour;
    o->u = u;
    o->v = v;
}

static __forceinline void FlushGlobeStrip(int prim, int count)
{
    D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
    RwXbDrawWithState(prim, count, (int)g_globeMesh->quad, 0x20);
}

// FUNCTION: 0x000f31e0 ?DrawGlobe@@YAXPAUCFeSpriteDef@@PAX@Z (NONMATCHING first full body, 2093 instructions = the game's count; frame 0x364 vs the game's 0x374, ctx in EBX (game EDI, with the zero kept in EBX), the per-vertex 16-byte temporaries pack differently (the game's `d` slots differ per loop), the game inlines Flush2D at the tail (ours calls it), scalar set-up scheduled differently; tried: function-scope shared temps (GlobeTemps q/p/s/r: frame 0x434 -> 0x364), cA/cB block-scoped and cC = t.r (no change), CVec4 assignment copies)
void DrawGlobe(CFeSpriteDef *spr, void *ctxp)
{
    SGlobeParams *ctx = (SGlobeParams *)ctxp;

    // Colours: the sprite's with its alpha scaled, with the fade alpha, and a dimmed copy for the grid lines.
    GlobeTemps t;
    float alpha = (float)ctx->alpha * (1.0f / 255.0f);
    CRGBA colA, colB, colC;
    {
        CVec4 cA;
        cA = spr->colour;
        cA.w = cA.w * alpha;
        CVec4 cB;
        cB = spr->colour;
        if (ctx->spin != 0xFFFF)
            cB.w = 0.0f;
        float shade = alpha * 0.75f + 0.25f;
        t.r.x = shade * 0.8156863f;
        t.r.y = shade * 0.8980392f;
        t.r.z = shade;
        t.r.w = 1.0f;
        t.r = t.r * spr->colour;
        colA.Set(cA);
        colB.Set(cB);
        colC.Set(t.r);
    }

    float flat = (float)ctx->flat * (1.0f / 65535.0f);
    float pitchDeg = (float)ctx->pitch * 180.0f * (1.0f / 65535.0f);
    float keep = 1.0f - flat;
    float lon0 = (float)ctx->yaw * 360.0f * (1.0f / 65535.0f)
               - (float)ctx->spin * (1.0f / 65535.0f) * keep * 28.125f;
    if (lon0 < 0.0f)
        lon0 += 360.0f;

    if (g_2dState8F != true) {
        if (g_2dBatchCount > 0)
            Flush2D();
        RwXbSetRenderState(0x8F, 1);
        g_2dState8F = true;
    }
    if (g_2dBatchCount > 0)
        Flush2D();
    HudEndBatch();

    int n = (int)(lon0 * (1.0f / 5.625f));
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
    float latDeg = pitchDeg * (1.0f / 90.0f);
    if (latDeg > 0.875f)
        latDeg = 0.875f;
    else if (latDeg < -0.875f)
        latDeg = -0.875f;
    float latScale = 0.0f - latDeg * 1.1428572f;
    CVec4 lat = g_unitY * latScale;
    CVec4 lon = g_unitX * (lon0 * (1.0f / 180.0f));

    BindShadowTexture(0);
    RwXbSetRenderState(0x40, 0);
    g_fe_4A1D2C = 1;
    RwXbSetRenderState(0x97, 0);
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
            GlobeVertex(&g_globeMesh->quad[count++], g_globeMesh, i, m, t, lat, lon, flat, lineColour);
            GlobeVertex(&g_globeMesh->quad[count++], g_globeMesh, i + 65, m, t, lat, lon, flat, lineColour);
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
            GlobeVertex(&g_globeMesh->quad[count++], g_globeMesh, i, m, t, lat, lon, flat, lineColour);
            GlobeVertex(&g_globeMesh->quad[count++], g_globeMesh, i + 65, m, t, lat, lon, flat, lineColour);
        }
        for (int k = 0; k < 2; k++) {
            int i = (30 + k) * 65 + c;
            GlobeVertex(&g_globeMesh->quad[count++], g_globeMesh, i, m, t, lat, lon, flat, lineColour);
            GlobeVertex(&g_globeMesh->quad[count++], g_globeMesh, i + 65, m, t, lat, lon, flat, lineColour);
        }
        if (count > 0) {
            FlushGlobeStrip(2, count);
            count = 0;
        }
    }
    // Longitude lines: every other row.
    for (int r = 0; r < 33; r += 2) {
        for (int c = 0; c < 64; c++) {
            if (c < lim)
                continue;
            int i = r * 65 + c;
            GlobeVertex(&g_globeMesh->quad[count++], g_globeMesh, i, m, t, lat, lon, flat, lineColour);
            GlobeVertex(&g_globeMesh->quad[count++], g_globeMesh, i + 1, m, t, lat, lon, flat, lineColour);
            if (count > 0x3F) {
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
        if (ctx->phase == 0xFF)
            rowLim = 0;
        else
            rowLim = ((0x80 - (int)ctx->phase) * 0x21) / 0x7F + 0x21;
        int left = n + 0x40;
        // Textured strips of the globe: one strip per column, rows below rowLim skipped.
        for (int k = 0; k < 0x41; k++) {
            for (int r = 0, cnt = 0x20; r < 0x21; r++, cnt--) {
                if (r < rowLim)
                    continue;
                int i = r * 65 + k + 1;
                SGlobeVertex *o = &g_globeMesh->quad[count++];
                GlobeVertex(o, g_globeMesh, i, m, t, lat, lon, flat, *(unsigned *)&colA);
                o->u = (float)(left - 1) * 0.015625f;
                o->v = (float)cnt * 0.03125f;
                o = &g_globeMesh->quad[count++];
                GlobeVertex(o, g_globeMesh, i - 1, m, t, lat, lon, flat, *(unsigned *)&colA);
                o->u = (float)left * 0.015625f;
                o->v = (float)cnt * 0.03125f;
                count = count;
            }
            if (count > 2) {
                FlushGlobeStrip(6, count);
                count = 0;
            }
            left--;
        }

        CVec4 sel = g_feColourSelected;
        sel.w = (float)ctx->alpha2 * (1.0f / 255.0f) * g_feColourSelected.w;
        colA.Set(sel);
        unsigned stripColour = *(unsigned *)&colA;

        // Three billboard strips (the sky, the ring, the clouds) of the up vectors, picked by `mode`.
        if (ctx->mode == 0) {
            BindShadowTexture(g_fe_4645B4);
            int base = n + 0x3F8;
            for (int o = 16; o > 0; o--, base += 1) {
                for (int r = 0, cnt = 8; cnt >= 0; r++, cnt--) {
                    const CVec4 *row = g_globeMesh->up + base + r * 65;
                    GlobeUpVertex(&g_globeMesh->quad[count++], row[1], m, t, stripColour,
                                  (float)(o - 1) * 0.0625f, (float)cnt * 0.125f);
                    GlobeUpVertex(&g_globeMesh->quad[count++], row[0], m, t, stripColour,
                                  (float)o * 0.0625f, (float)cnt * 0.125f);
                }
                if (count > 0) {
                    FlushGlobeStrip(6, count);
                    count = 0;
                }
            }
        } else if (ctx->mode == 1) {
            BindShadowTexture(g_fe_4645C0);
            int base = n + 0x4E8;
            for (int o = 16; o > 0; o--, base += 1) {
                for (int r = 0, cnt = 8; cnt >= 0; r++, cnt--) {
                    const CVec4 *row = g_globeMesh->up + base + r * 65;
                    GlobeUpVertex(&g_globeMesh->quad[count++], row[1], m, t, stripColour,
                                  (float)(o - 1) * 0.0625f, (float)cnt * 0.125f);
                    GlobeUpVertex(&g_globeMesh->quad[count++], row[0], m, t, stripColour,
                                  (float)o * 0.0625f, (float)cnt * 0.125f);
                }
                if (count > 0) {
                    FlushGlobeStrip(6, count);
                    count = 0;
                }
            }
        } else if (ctx->mode == 2) {
            BindShadowTexture(g_fe_4645BC);
            int base = n + 0x310;
            for (int o = 16; o > 0; o--, base += 1) {
                for (int r = 0, cnt = 16; cnt >= 0; r++, cnt--) {
                    const CVec4 *row = g_globeMesh->up + base + r * 65;
                    GlobeUpVertex(&g_globeMesh->quad[count++], row[1], m, t, stripColour,
                                  (float)(o - 1) * 0.0625f, (float)cnt * 0.0625f);
                    GlobeUpVertex(&g_globeMesh->quad[count++], row[0], m, t, stripColour,
                                  (float)o * 0.0625f, (float)cnt * 0.0625f);
                }
                if (count > 0) {
                    FlushGlobeStrip(6, count);
                    count = 0;
                }
            }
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
        if (g_2dBatchCount > 0)
            Flush2D();
        RwXbSetRenderState(0x8F, 0);
        g_2dState8F = false;
    }
}

// FUNCTION: 0x000f5d50 ?DrawGlobeBackdrop@@YAXPBUCVec4@@IM@Z (NONMATCHING not verified: written from the disassembly's structure (500/scale, the 0.8125 / 1.08333
// half extents, Rotation + TransformPoint for the two far-side quads, four plain quads' worth of vertices, then one
// SetVertexShaderConstant4 + RwXbDrawWithState per quad); the corner/uv assignment of each vertex and the stack slot
// layout are inferred, not compared line by line; tried: nothing beyond the first compile)
// DrawGlobeQuads' textured twin: the quad around `where` is split into four quarters (half extents hw, hh scaled by
// 500 / where->z); when `angle` >= 180 the two left quarters are built through a rotation of (angle - 270) degrees
// (0 from 270 on) about Y, the right quarters are always flat. Every vertex is offset by `where`.
extern void *g_fe_4645C4;               // 0x004645C4 (g_carSlots + 0x5AC: the texture bound by BindShadowTexture)

static __forceinline void PutGlobeVertex(SGlobeVertex *v, const CVec4 &p, float u, float t, unsigned colour)
{
    v->x = p.x;
    v->y = p.y;
    v->z = p.z;
    v->u = u;
    v->v = t;
    v->colour = colour;
}

static __forceinline void DrawGlobeQuad()
{
    D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
    RwXbDrawWithState(6, 4, (int)g_globeMesh->quad, 0x20);
}

void DrawGlobeBackdrop(const CVec4 *where, unsigned colour, float angle)
{
    const float *view = (const float *)g_currentView;
    float sizeX = view[0x48 / 4];
    float sizeY = view[0x4C / 4];
    float scale = 500.0f / where->z;
    BindShadowTexture(g_fe_4645C4);
    float lo = 0.001953125f;
    float hi = 0.998046875f;

    float hw, hh;
    if (angle >= 180.0f) {
        float rot = 0.0f;
        if (angle < 270.0f)
            rot = angle - 180.0f - 90.0f;
        CMatrix m;
        m = CMatrix::Rotation(g_unitY, rot);
        hw = sizeX * where->z * 0.8125f * scale;
        hh = sizeY * where->z * 1.0833334f * scale;
        float qx[2][4] = { { 0.0f, -hw, 0.0f, -hw }, { 0.0f, -hw, 0.0f, -hw } };
        float qy[2][4] = { { hh, hh, 0.0f, 0.0f }, { 0.0f, 0.0f, -hh, -hh } };
        for (int q = 0; q < 2; q++) {
            for (int k = 0; k < 4; k++) {
                CVec4 p;
                p.x = qx[q][k];
                p.y = qy[q][k];
                p.z = 0.0f;
                CVec4 r;
                r = TransformPoint(m, p);
                CVec4 t = Vec4Add(r, *where);
                PutGlobeVertex(&g_globeMesh->quad[k], t, (k & 1) ? hi : lo, (k & 2) ? hi : lo, colour);
            }
            DrawGlobeQuad();
        }
    }
    hw = sizeX * where->z * 0.8125f * scale;
    hh = sizeY * where->z * 1.0833334f * scale;
    for (int q = 0; q < 2; q++) {
        float y0 = q ? 0.0f : hh;
        float y1 = q ? -hh : 0.0f;
        float px[4] = { hw, 0.0f, hw, 0.0f };
        float py[4] = { y0, y0, y1, y1 };
        for (int k = 0; k < 4; k++) {
            CVec4 p;
            p.x = px[k];
            p.y = py[k];
            p.z = 0.0f;
            CVec4 t = Vec4Add(p, *where);
            PutGlobeVertex(&g_globeMesh->quad[k], t, (k & 1) ? hi : lo, (k & 2) ? hi : lo, colour);
        }
        DrawGlobeQuad();
    }
}

// FUNCTION: 0x000f59b0 DrawGlobeQuads (NONMATCHING instruction mix, constants and calls agree; game keeps the mesh pointer in ESI, the colour in EDI and a 0x24 frame (the CVec4 temp at +0x14 holds the third strip), ours puts the quad address in EBX and a 0x18 frame, and orders the vertex stores differently; tried: CRGBA vs unsigned vertex colour, quad pointer local vs direct member stores, escaped g_globeMesh (reloads every store), CVec4 temp reuse)
// Draws the globe's backdrop as three triangle strips of black quads: the top and bottom bands of the
// view (scaled 0.704 / -0.717 of its height) and a band around `where` (x, y, scale in z).
void DrawGlobeQuads(const CVec4 *where)
{
    CRGBA black;
    black.r = 0;
    black.g = 0;
    black.b = 0;
    black.a = 0;
    unsigned packed = *(unsigned *)&black;
    const float *view = (const float *)g_currentView;
    CVec2 size = *(const CVec2 *)(view + 0x48 / 4);
    BindShadowTexture(0);
    g_globeMesh->quad[0].x = size.x;  g_globeMesh->quad[0].y = size.y;  g_globeMesh->quad[0].z = 1.0f;  g_globeMesh->quad[0].colour = packed;
    g_globeMesh->quad[1].x = -size.x; g_globeMesh->quad[1].y = size.y;  g_globeMesh->quad[1].z = 1.0f;  g_globeMesh->quad[1].colour = packed;
    float top = size.y * 0.704167f;
    g_globeMesh->quad[2].x = size.x;  g_globeMesh->quad[2].y = top;     g_globeMesh->quad[2].z = 1.0f;  g_globeMesh->quad[2].colour = packed;
    g_globeMesh->quad[3].x = -size.x; g_globeMesh->quad[3].y = top;     g_globeMesh->quad[3].z = 1.0f;  g_globeMesh->quad[3].colour = packed;
    D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
    RwXbDrawWithState(6, 4, (int)g_globeMesh->quad, 0x20);

    float bottom = size.y * -0.716667f;
    g_globeMesh->quad[0].x = size.x;  g_globeMesh->quad[0].y = bottom;   g_globeMesh->quad[0].z = 1.0f;  g_globeMesh->quad[0].colour = packed;
    g_globeMesh->quad[1].x = -size.x; g_globeMesh->quad[1].y = bottom;   g_globeMesh->quad[1].z = 1.0f;  g_globeMesh->quad[1].colour = packed;
    g_globeMesh->quad[2].x = size.x;  g_globeMesh->quad[2].y = -size.y;  g_globeMesh->quad[2].z = 1.0f;  g_globeMesh->quad[2].colour = packed;
    g_globeMesh->quad[3].x = -size.x; g_globeMesh->quad[3].y = -size.y;  g_globeMesh->quad[3].z = 1.0f;  g_globeMesh->quad[3].colour = packed;
    D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
    RwXbDrawWithState(6, 4, (int)g_globeMesh->quad, 0x20);

    float sx = where->z * size.x;
    float sy = size.y * where->z;
    float hw = sx * 0.8125f;
    float hh = sy * 1.08333f;
    CVec4 t;
    t.x = hw;        t.y = hh;        t.z = 0.0f;
    t = Vec4Add(t, *where);
    g_globeMesh->quad[0].x = t.x; g_globeMesh->quad[0].y = t.y; g_globeMesh->quad[0].z = t.z; g_globeMesh->quad[0].colour = packed;
    t.x = -hw;       t.y = hh;        t.z = 0.0f;
    t = Vec4Add(t, *where);
    g_globeMesh->quad[1].x = t.x; g_globeMesh->quad[1].y = t.y; g_globeMesh->quad[1].z = t.z; g_globeMesh->quad[1].colour = packed;
    t.x = hw;        t.y = -hh;       t.z = 0.0f;
    t = Vec4Add(t, *where);
    g_globeMesh->quad[2].x = t.x; g_globeMesh->quad[2].y = t.y; g_globeMesh->quad[2].z = t.z; g_globeMesh->quad[2].colour = packed;
    t.x = -hw;       t.y = -hh;       t.z = 0.0f;
    t = Vec4Add(t, *where);
    g_globeMesh->quad[3].x = t.x; g_globeMesh->quad[3].y = t.y; g_globeMesh->quad[3].z = t.z; g_globeMesh->quad[3].colour = packed;
    D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
    RwXbDrawWithState(6, 4, (int)g_globeMesh->quad, 0x20);
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
CVec4 g_unitX;                                           // 0x00408f10  TODO: initialised data at 0x00408f10 (type CVec4); add its initialiser
CVec4 g_unitY;                                           // 0x00408f20  TODO: initialised data at 0x00408f20 (type CVec4); add its initialiser
// ==== end datadefs ====
