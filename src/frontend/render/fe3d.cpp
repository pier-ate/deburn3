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
