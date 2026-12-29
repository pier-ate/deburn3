// The globe of the front end's world map: its mesh, the sprite that shows it, and the drawing (grid lines, textured
// strips, backdrop), including how it flattens into a map.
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
#include "core/inobject.h"
#include "frontend/fe3d.h"
#include "core/rdataconst.h"
#include "frontend/feicons.h"           // CFeSpriteDef, g_frontEndShared.m_white
#include <xtl.h>
#include <string.h>
#include <stddef.h>
#include "core/colour.h"
#include "render/graphicsmgr.h"
#include "app/racetask.h"      // g_graphicsManager.m_currentView
#include "physics/physicsdebug.h"       // BindDrawTexture
#include "cg1/twod.h"                   // g_2dZTest, g_2dBatchCount, Flush2D
#include "rw/rwcore.h"                  // RwXbSetRenderState
#include "cg1/viewcamera.h"
#include "core/conv.h"
#include "core/assign.h"
#include "gamemodes/memorymanagerxbox.h"
#include "frontend/fefade.h"
#include "assets/idlist.h"              // REGION_

// The file's own constants, in the game's order.
extern const float g_k39922C    = 0.875f;                               // 0x0039922C the globe's points stop short of the poles, as a share of 90 degrees
#define krGlobePoleLatitude g_k39922C
const float krGlobeWidth        = 260.0f;                               // no reader is known for these three
const float krGlobeHeight       = 260.0f;
const float krGlobeDistance     = 500.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants331(float r) { return r * krGlobeWidth + r * krGlobeHeight + r * krGlobeDistance; }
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
#define g_globeHaloTexture IN_OBJECT(g_carSlots, 0x5ac, void **)  // 0x004645C4

// FUNCTION: 0x000f2e70
// Fills the globe's three vertex tables (`up` = the point on the ball, GlobeDirection's direction, the place on the flat map), one
// vertex per (row, column).
void CGlobeMesh::Build()
{
    int row = 0;
    CVec4 *vert = up;
    for (; row < kGlobeRows; row++) {
        for (int col = 0; col < kGlobeCols; col++, vert++) {
            float lat = (float)(row - 16) * 0.0625f;
            float lon = (float)(col - 32) * 0.03125f;
            float flatY = lat;
            if (flatY > krGlobePoleLatitude)
                flatY = krGlobePoleLatitude;
            else if (flatY < -krGlobePoleLatitude)
                flatY = -krGlobePoleLatitude;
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
// The direction from the globe's centre to the point at `lon` (-1..1 = -180..180 degrees) and `lat` (-1..1 = -90..90,
// kept off the poles). Not normalised. Both results must be declared first and assigned after.
CVec4 __stdcall GlobeDirection(float lon, float lat)
{
    CMatrix m;
    m = CMatrix::Rotation(g_unitY, lon * -180.0f);
    if (lat > krGlobePoleLatitude)
        lat = krGlobePoleLatitude;
    else if (lat < -krGlobePoleLatitude)
        lat = -krGlobePoleLatitude;
    lat *= 1.1428572f;
    CVec4 p = Vec4Add(-g_unitZ, g_unitY * lat);
    CVec4 r;
    r = TransformPoint(m, p);
    return r;
}

// FUNCTION: 0x000f30f0
// Makes `spr` the globe's sprite and builds the mesh in memory taken from the status table's record; false when that is
// not free.
bool InitGlobeSprite(CFeSpriteDef *spr)
{
    CVec2 p(0.0f, 0.0f);                // must be named locals
    CVec2 s(0.0f, 0.0f);
    spr->pos = p;
    spr->size = s;
    spr->colour = g_frontEndShared.m_white;
    spr->draw = DrawGlobe;
    g_globeMesh = (CGlobeMesh *)g_memoryManager.m_globeData.TryAcquire(g_memoryManager.mode);
    if (!g_globeMesh)
        return false;
    g_globeMesh->Build();
    return true;
}

// FUNCTION: 0x000f3170
// Packs the globe's angles (degrees) into 16 bits: pitch 0..180, yaw 0..360. The two multiplies must stay separate
// statements: in one expression the compiler folds them.
void CSprite::SetAngles(float pitchDegrees, float yawDegrees)
{
    float p = pitchDegrees * (1.0f / 180.0f);
    float y = yawDegrees * (1.0f / 360.0f);
    pitch = (unsigned short)(p * k65535);
    yaw = (unsigned short)(y * k65535);
}

// FUNCTION: 0x000f31b0
// Packs two shares 0..1 into 16 bits. For the globe they are its spin and how flat it is (SGlobeParams).
void CSprite::SetScale(float x, float y)
{
    scale0 = (unsigned short)(x * k65535);
    scale1 = (unsigned short)(y * k65535);
}

// ---- 0x000F31E0 DrawGlobe: the front-end globe, drawn as lines (lat/long grid) and textured strips ----
// The sprite draw callback `ctx` points 0x20 into the sprite: where (x, y, z), then the packed animation words
// that CSprite::SetAngles / SetScale (0xF3170 / 0xF31B0) store at sprite +0x2C..+0x32, then four state bytes.
struct SGlobeParams
{
    float          x, y, z;             // +0x00 where the globe is drawn (world units)
    unsigned short pitch;               // +0x0C 0..65535 = 0..180 degrees
    unsigned short yaw;                 // +0x0E 0..65535 = 0..360 degrees
    unsigned short spin;                // +0x10 0..65535 = a turn by up to 28.1 degrees; the halo is drawn only at 65535
    unsigned short flat;                // +0x12 0..65535: how far the globe is flattened onto the map
    unsigned char  alpha;               // +0x14 of the globe
    unsigned char  phase;               // +0x15 0..0x7F reveals the grid, 0x80..0xFF the textured strips
    unsigned char  alpha2;              // +0x16 of the region's picture
    signed char    mode;                // +0x17 the region whose picture is laid over the globe (REGION_)
};
typedef char CheckSize_SGlobeParams[sizeof(SGlobeParams) == 0x18 ? 1 : -1];

#define g_worldMapTexture IN_OBJECT(g_carSlots, 0x598, void **)  // 0x004645B0 (g_carSlots + 0x598: the surface of the globe; the grid has no texture)
#define g_usaTexture IN_OBJECT(g_carSlots, 0x59c, void **)  // 0x004645B4 (g_carSlots + 0x59C, REGION_US)
#define g_farEastTexture IN_OBJECT(g_carSlots, 0x5a4, void **)  // 0x004645BC (g_carSlots + 0x5A4, REGION_AS)
#define g_europeTexture IN_OBJECT(g_carSlots, 0x5a8, void **)  // 0x004645C0 (g_carSlots + 0x5A8, REGION_EU)
extern unsigned char g_globeTexturedPass;       // 0x004A1D2B (textured pass flag)
extern unsigned char g_globeGridPass;       // 0x004A1D2C (grid pass flag)
extern float g_debugQuadAlpha;          // 0x004A1D34
void Set2DRenderStates();                       // 0x001C6B30

// The scratch vectors every vertex shares. They must be four separate locals of DrawGlobe, passed by reference.
#define GLOBE_TEMPS tp, tq, ts, tr

// The mesh as the game indexes it, 33 rows of latitude by 65 columns of longitude (CGlobeMesh in fe3d.h has the
// same three tables as flat arrays). Must be two-dimensional: the loops below get other pointers otherwise.
struct CGlobeGrid
{
    CVec4 up[33][65];
    CVec4 dir[33][65];
    CVec4 pos[33][65];
    SGlobeVertex quad[4];
};
typedef char CheckSize_CGlobeGrid[sizeof(CGlobeGrid) == sizeof(CGlobeMesh) ? 1 : -1];
#define g_globeGrid ((CGlobeGrid *)g_globeMesh)
#define GLOBE_POINT(row, col) g_globeGrid->dir[row][col], g_globeGrid->up[row][col], g_globeGrid->pos[row][col]

// One vertex of the globe: the direction is moved by the latitude offset, lerped to its point on the ball, put in
// view space through the globe matrix and lerped (by `flat`) towards its flat-map position.
static __forceinline void GlobeVertex(int vi, const CVec4 &dir, const CVec4 &up, const CVec4 &flatPos, const CMatrix &m,
                                      CVec4 &tp, CVec4 &tq, CVec4 &ts, CVec4 &tr, const CVec4 &lat, const CVec4 &lon,
                                      float flat, unsigned colour)
{
    tq = Lerp(Vec4Add(dir, lat), up, 1.0f);         // (at 1.0 the result is `up`)
    tp = TransformPoint(m, tq);
    ts = Vec4Add(Vec4Add(Vec4Add(flatPos, lat), lon) * 100.0f, m.row[3]);       // must be one expression
    tr = Lerp(tp, ts, flat);
    float *pos = &g_globeMesh->quad[vi].x;
    pos[0] = tr.x;
    pos[1] = tr.y;
    pos[2] = tr.z;
    g_globeMesh->quad[vi].colour = colour;
}

// A strip vertex of a region's picture: just the transformed point on the ball, with texture coordinates.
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
extern const int     g_2dPrimTable[][3];        // 0x003A7C28
extern int           g_2dPrim;                  // 0x004A1AD0
extern struct C2DVertex g_2dVerts[];            // 0x00752F78

static __forceinline void Flush2DInline(unsigned pending)
{
    D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);
    RwXbDrawWithState(g_2dPrimTable[g_2dPrim][0], pending, (int)g_2dVerts, 0x18);
    g_2dBatchCount = 0;
}

// Draws the first `count` vertices of the mesh's buffer. `prim` = D3DPT_, lines or a triangle strip.
static __forceinline void FlushGlobeStrip(int prim, int count)
{
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
    RwXbDrawWithState(prim, count, (int)g_globeMesh->quad, 0x20);
}

// The backdrop's uv rectangle. Must be two CVec2, not four floats: that decides its alignment on the stack.
struct SUvCorners { CVec2 a, b; };

static inline SUvCorners MakeUvRect(float u0, float v0, float u1, float v1)
{
    SUvCorners rect;
    rect.a.x = u0;
    rect.a.y = v0;
    rect.b.x = u1;
    rect.b.y = v1;
    return rect;
}

static __forceinline void SetBackdropVertex(int i, const CVec4 &p, unsigned colour, float u, float v)
{
    CGlobeMesh *const mesh = g_globeMesh;
    // AssignRef must stay: it keeps the game's store order (core/assign.h).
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
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
    RwXbDrawWithState(D3DPT_TRIANGLESTRIP, 4, (int)mesh->quad, 0x20);
}

#define g_globeHaloTexture IN_OBJECT(g_carSlots, 0x5ac, void **)  // 0x004645C4

// The halo behind the globe (0xF5D50): the quad around `where` is split into four quarters (half extents scaled by
// 500 / where->z). The two at negative x are drawn only when `angle` >= 180, turned by (angle - 270) degrees about Y (0 from 270
// on), so that they unfold; the other two are always there and flat. Every vertex is offset by `where`.
void DrawGlobeBackdrop(const CVec4 *where, unsigned colourArg, float angle)
{
    CONV_EXPOSE(colourArg);             // must stay: the argument is read once, after the texture bind (0xF5D9E)
    float scale;
    CVec2 size;
    scale = k500 / where->z;
    size = g_graphicsManager.m_currentView->m_viewWindow;
    BindDrawTexture(g_globeHaloTexture);
    unsigned colour = colourArg;
    SUvCorners uv;
    uv = MakeUvRect(0.001953125f, 0.001953125f, 0.9980469f, 0.9980469f);
    float x;
    CVec4 p;                           // t must have a scope per quad: it shares its stack slot with MakeUvRect's local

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

// FUNCTION: 0x000f31e0 ?DrawGlobe@@YAXPAUCFeSpriteDef@@PAX@Z
// Draw callback of the globe's sprite: turns the globe by its angles, draws the black quads (DrawGlobeQuads), the grid lines, then
// (phase 0x80 on) the textured surface and one highlighted region (`mode`), and last the halo. `flat` blends every vertex from
// the globe to the map; hardly ever seen, for CB3GlobeComponent sets it only when the globe has just become invisible. The locals' order, scopes and shared use must stay: they decide the stack slots and registers.
void DrawGlobe(CFeSpriteDef *spr, void *ctxp)
{
    SGlobeParams *ctx = (SGlobeParams *)ctxp;

    // Colours: the sprite's with its alpha scaled (A, the surface), for the halo (B, seen only at the full spin), and a dimmed
    // copy for the grid lines (C).
    CVec4 tp, tq, ts, tr;
    // Must be one variable: the sprite's alpha, the grid lines' brightness and (below) the globe's share of the position.
    float weight = (float)ctx->alpha * 0.003921569f;
    CRGBA colA, colB, colC;
    CVec4 cA;                           // also the colour of the highlighted region below
    CVec4 cB;
    {
        cA = spr->colour;
        cA.w = cA.w * weight;
        cB = spr->colour;
        if (ctx->spin != 0xFFFF)
            cB.w = 0.0f;
        weight = weight * 0.75f + 0.25f;
        tr.x = weight * 0.8156863f;
        tr.y = weight * 0.8980392f;
        tr.z = weight;
        tr.w = 1.0f;
        tr = tr * spr->colour;
        colA.Set(cA);
        colB.Set(cB);
        colC.Set(tr);
    }

    // Each angle must be two statements: one expression is folded into a single constant.
    float k = 1.0f / 65535.0f;
    float flat = (float)ctx->flat * k;
    float pitchDeg = (float)ctx->pitch * 180.0f;
    pitchDeg *= k;
    weight = 1.0f - flat;
    float spin = (float)ctx->spin * k;
    float lon0 = (float)ctx->yaw * 360.0f;
    lon0 = lon0 * k - spin * weight * 28.125f;
    if (lon0 < 0.0f)
        lon0 += 360.0f;

    if (g_2dZTest != true) {
        if (g_2dBatchCount > 0)
            Flush2D();
        RwXbSetRenderState(D3DRS_ZENABLE, TRUE);
        g_2dZTest = true;
    }
    if (g_2dBatchCount > 0)
        Flush2D();
    HudEndBatch();

    int n = (int)(lon0 * 0.17777778f);
    lon0 = lon0 - (float)n * 5.625f;

    CMatrix my, mx;                     // must be declared in this order
    mx = CMatrix::Rotation(g_unitX, 0.0f - pitchDeg * weight);
    my = CMatrix::Rotation(g_unitY, 0.0f - lon0);
    CMatrix m;
    m = my * mx;
    m.row[0] = m.row[0] * 100.0f;
    m.row[1] = m.row[1] * 100.0f;
    m.row[2] = m.row[2] * 100.0f;
    m.row[3].x = ctx->x;
    m.row[3].y = ctx->y;
    m.row[3].z = ctx->z;

    BeginSimpleDraw();
    g_debugQuadAlpha = 0.0f;
    RwXbSetRenderState(D3DRS_ALPHAREF, 0);
    int count = 0;                      // must be set here
    DrawGlobeQuads(&m.row[3]);

    // The globe's latitude (y) and longitude (x) offsets of every vertex.
    float latDeg = pitchDeg * 0.011111111f;
    if (latDeg > krGlobePoleLatitude)
        latDeg = krGlobePoleLatitude;
    else if (latDeg < -krGlobePoleLatitude)
        latDeg = -krGlobePoleLatitude;
    float latK = latDeg * 1.1428572f;
    float latScale = 0.0f - latK;   // must be two steps: one expression is folded
    CVec4 lat = g_unitY * latScale;
    CVec4 lon = g_unitX * (lon0 * (1.0f / 180.0f));

    BindDrawTexture(0);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    g_globeGridPass = 1;
    RwXbSetRenderState(D3DRS_EDGEANTIALIAS, TRUE);      // on for the globe's lines
    colC.a = 0x80;
    // The loops must share these two counters, declared before lineColour: i is the column in the three line loops and the
    // row in the textured strips, j the other index.
    int i = 0;
    int j = 0;
    unsigned lineColour = *(unsigned *)&colC;
    int parity = n % 2;
    int lim;
    if (ctx->phase < 0x80)
        lim = 0x41 - ((int)ctx->phase * 0x41) / 0x80;
    else
        lim = 0;

    // The meridians: every other column, rows 2..30.
    for (i = parity; i < 65; i += 2) {
        if (i < lim)
            continue;
        for (j = 2; j < 30; j++) {
            GlobeVertex(count++, GLOBE_POINT(j, i), m, GLOBE_TEMPS, lat, lon, flat, lineColour);
            GlobeVertex(count++, GLOBE_POINT(j + 1, i), m, GLOBE_TEMPS, lat, lon, flat, lineColour);
        }
        if (count > 0) {
            FlushGlobeStrip(D3DPT_LINELIST, count);
            count = 0;
        }
    }
    // The two polar caps: every fourth column over the first and the last two rows.
    for (i = parity; i < 65; i += 4) {
        if (i < lim)
            continue;
        for (j = 0; j < 2; j++) {
            GlobeVertex(count++, GLOBE_POINT(j, i), m, GLOBE_TEMPS, lat, lon, flat, lineColour);
            GlobeVertex(count++, GLOBE_POINT(j + 1, i), m, GLOBE_TEMPS, lat, lon, flat, lineColour);
        }
        for (j = 30; j < 32; j++) {
            GlobeVertex(count++, GLOBE_POINT(j, i), m, GLOBE_TEMPS, lat, lon, flat, lineColour);
            GlobeVertex(count++, GLOBE_POINT(j + 1, i), m, GLOBE_TEMPS, lat, lon, flat, lineColour);
        }
        if (count > 0) {
            FlushGlobeStrip(D3DPT_LINELIST, count);
            count = 0;
        }
    }
    // The parallels: every other row.
    for (j = 0; j < 33; j += 2) {
        for (i = 0; i < 64; i++) {
            if (i < lim)
                continue;
            GlobeVertex(count++, GLOBE_POINT(j, i), m, GLOBE_TEMPS, lat, lon, flat, lineColour);
            GlobeVertex(count++, GLOBE_POINT(j, i + 1), m, GLOBE_TEMPS, lat, lon, flat, lineColour);
            if (count >= 0x40) {
                FlushGlobeStrip(D3DPT_LINELIST, count);
                count = 0;
            }
        }
        if (count > 0) {
            FlushGlobeStrip(D3DPT_LINELIST, count);
            count = 0;
        }
    }

    RwXbSetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    g_globeGridPass = 0;
    RwXbSetRenderState(D3DRS_EDGEANTIALIAS, FALSE);
    BindDrawTexture(g_worldMapTexture);
    count = 0;
    if (ctx->phase >= 0x80) {
        g_globeTexturedPass = 1;
        RwXbSetRenderState(D3DRS_CULLMODE, g_graphicsManager.m_cullMode);
        int rowLim;
        if (ctx->phase < 0xFF)
            rowLim = ((0x80 - (int)ctx->phase) * 0x21) / 0x7F + 0x21;
        else
            rowLim = 0;
        // Textured strips of the globe: one strip per column, rows below rowLim skipped. The 65th strip is one too many: its
        // column j + 1 is the first one of the next row.
        for (j = 0; j < 65; j++) {
            for (i = 0; i < 33; i++) {
                if (i < rowLim)
                    continue;
                float v = (float)(32 - i) * 0.03125f;
                GlobeVertex(count, GLOBE_POINT(i, j + 1), m, GLOBE_TEMPS, lat, lon, flat, *(unsigned *)&colA);
                float *uv = &g_globeMesh->quad[count].u;
                uv[0] = (float)(n + 64 - j - 1) * 0.015625f;
                uv[1] = v;
                count++;
                GlobeVertex(count, GLOBE_POINT(i, j), m, GLOBE_TEMPS, lat, lon, flat, *(unsigned *)&colA);
                uv = &g_globeMesh->quad[count].u;
                uv[0] = (float)(n + 64 - j) * 0.015625f;
                uv[1] = v;
                count++;
            }
            if (count >= 3) {
                FlushGlobeStrip(D3DPT_TRIANGLESTRIP, count);
                count = 0;
            }
        }

        cA = g_frontEndShared.m_selected;
        float stripAlpha = (float)ctx->alpha2 * 0.003921569f;
        cA.w = cA.w * stripAlpha;
        colA.Set(cA);
        unsigned stripColour = *(unsigned *)&colA;

        // The picture of the chosen region laid over the globe, 16 columns wide and 16 or 8 rows high. `flat` does not move it.
        // Shown while a region is chosen; the globe then stands still, and n is 38, 59 or 11 (USA, Europe, Far East). For the
        // first two all columns are past 64, that is 14 to 31 of the next row; the first rows below (19, 15) allow for that.
        switch (ctx->mode) {
        case REGION_AS:
            BindDrawTexture(g_farEastTexture);
            for (j = 0; j < 16; j++) {
                for (i = 0; i < 17; i++) {
                    float v = (float)(16 - i) * 0.0625f;
                    GlobeUpVertex(count++, g_globeGrid->up[12 + i][n + 4 + j + 1], m, GLOBE_TEMPS, stripColour,
                                  (float)(16 - j - 1) * 0.0625f, v);
                    GlobeUpVertex(count++, g_globeGrid->up[12 + i][n + 4 + j], m, GLOBE_TEMPS, stripColour,
                                  (float)(16 - j) * 0.0625f, v);
                }
                if (count > 0) {
                    FlushGlobeStrip(D3DPT_TRIANGLESTRIP, count);
                    count = 0;
                }
            }
            break;
        case REGION_EU:
            BindDrawTexture(g_europeTexture);
            for (j = 0; j < 16; j++) {
                for (i = 0; i < 9; i++) {
                    float v = (float)(8 - i) * 0.125f;
                    GlobeUpVertex(count++, g_globeGrid->up[19 + i][n + 21 + j + 1], m, GLOBE_TEMPS, stripColour,
                                  (float)(16 - j - 1) * 0.0625f, v);
                    GlobeUpVertex(count++, g_globeGrid->up[19 + i][n + 21 + j], m, GLOBE_TEMPS, stripColour,
                                  (float)(16 - j) * 0.0625f, v);
                }
                if (count > 0) {
                    FlushGlobeStrip(D3DPT_TRIANGLESTRIP, count);
                    count = 0;
                }
            }
            break;
        case REGION_US:
            BindDrawTexture(g_usaTexture);
            for (j = 0; j < 16; j++) {
                for (i = 0; i < 9; i++) {
                    float v = (float)(8 - i) * 0.125f;
                    GlobeUpVertex(count++, g_globeGrid->up[15 + i][n + 41 + j + 1], m, GLOBE_TEMPS, stripColour,
                                  (float)(16 - j - 1) * 0.0625f, v);
                    GlobeUpVertex(count++, g_globeGrid->up[15 + i][n + 41 + j], m, GLOBE_TEMPS, stripColour,
                                  (float)(16 - j) * 0.0625f, v);
                }
                if (count > 0) {
                    FlushGlobeStrip(D3DPT_TRIANGLESTRIP, count);
                    count = 0;
                }
            }
            break;
        }
        g_globeTexturedPass = 0;
        RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    }

    float angle;
    if (ctx->phase < 0x7F)
        angle = (float)(0x41 - lim) * 5.5384617f + lon0;
    else
        angle = 360.0f;
    DrawGlobeBackdrop(&m.row[3], *(unsigned *)&colB, angle);
    ResetAlphaBlend();
    Set2DRenderStates();
    if (g_2dZTest) {
        if (g_2dBatchCount > 0)         // the count must not go through a local
            Flush2DInline(g_2dBatchCount);
        RwXbSetRenderState(D3DRS_ZENABLE, FALSE);
        g_2dZTest = false;
    }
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

// The two edges of the third band along one axis: the view's half size, scaled by the depth, times k and -k.
static __forceinline void ScaledExtent(const float &size, const float &z, float k, float &from, float &to)
{
    from = size * z * k;
    to = size * z * -k;
}

// FUNCTION: 0x000f59b0 DrawGlobeQuads
// Draws three black quads with an alpha of 0 before the globe: the top and bottom bands of the view (from 0.704 and -0.717 of its
// half height on) and one around `where`, the globe's place.
// ScaledExtent's references, one mesh pointer per strip and `left2` as a variable of its own must stay.
void DrawGlobeQuads(const CVec4 *where)
{
    CVec2 size;
    size = g_graphicsManager.m_currentView->m_viewWindow;
    CRGBA black;
    black.r = 0;
    black.b = 0;
    black.g = 0;
    black.a = 0;
    BindDrawTexture(0);
    // The top band.
    float left = -size.x;
    CGlobeMesh *mesh = g_globeMesh;
    float bottom = size.y * 0.704166651f;
    SetQuadBand(mesh, size.x, size.y, left, bottom, 1.0f, *(unsigned *)&black);
    DrawGlobeQuad();
    // The bottom band.
    float left2 = -size.x;
    float top2 = size.y * -0.716666639f;
    mesh = g_globeMesh;
    float bottom2 = -size.y;
    SetQuadBand(mesh, size.x, top2, left2, bottom2, 1.0f, *(unsigned *)&black);
    DrawGlobeQuad();
    // The band around `where` (0.8125 = 260 / 320 and 1.0833 = 260 / 240 of the half view, times the depth).
    mesh = g_globeMesh;
    float x0, x1, y0, y1;
    ScaledExtent(size.x, where->z, -0.8125f, x1, x0);
    ScaledExtent(size.y, where->z, 1.08333337f, y0, y1);
    SetQuadVertexAt(mesh, 0, x0, y0, *where, *(unsigned *)&black);
    SetQuadVertexAt(mesh, 1, x1, y0, *where, *(unsigned *)&black);
    SetQuadVertexAt(mesh, 2, x0, y1, *where, *(unsigned *)&black);
    SetQuadVertexAt(mesh, 3, x1, y1, *where, *(unsigned *)&black);
    DrawGlobeQuad();
}

// FUNCTION: 0x000f5d50 ?DrawGlobeBackdrop@@YAXPBUCVec4@@IM@Z
// (its body stands further up)
#define g_globeHaloTexture IN_OBJECT(g_carSlots, 0x5ac, void **)  // 0x004645C4 (g_carSlots + 0x5AC: the texture bound by BindDrawTexture)
// The unit axes (core/vec4init.h).
SVec4Init g_unitXData(1.0f, 0.0f, 0.0f, 0.0f);           // 0x00408F10
SVec4Init g_unitYData(0.0f, 1.0f, 0.0f, 0.0f);           // 0x00408F20
SVec4Init g_unitZData(0.0f, 0.0f, 1.0f, 0.0f);           // 0x00408F30

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CGlobeMesh *g_globeMesh = 0;                             // 0x004A1D80
// ==== end of data ====
