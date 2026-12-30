// Debug drawing of the physics (0x115FC0-0x116E30): collision hulls, the entities' boxes and the track mesh near the
// first racer. Nothing in the finished game turns them on. Also CEntityTable::ResetRacerSlot, which the game does use: it ends the loose
// parts of a racer's car.
#define OWN_g_fxContactCount            // must be here: config/inobject_keep.txt
#include "core/inobject.h"
#include "core/defs.h"
#include "core/conv.h"
#include "vehicle/entitytable.h"
#include "vehicle/debugdisplay.h"
#include "assets/hulldebug.h"
#include "game/racers.h"
#include "vehicle/vehiclesim.h"
#include "world/worldstream.h"
#include "physics/physicsdebug.h"
#include "render/graphicsmgr.h"
#include "core/random.h"
#include "core/colour.h"
#include "fx/fxtypes.h"
#include "gamemodes/carparts.h"         // EPartState
#include "vehicle/surfacetypes.h"

// Contacts: g_fxContacts (0x00731FC4, the +4 view of g_fxContactTable 0x00731FC0) and g_fxContactCount
// (0x00734FA0), both from fx/fxtypes.h.
#define g_debugPlaneY IN_OBJECT(g_world, 0x12b814, float *)  // 0x0073A214
void DrawEntityBoxes();                 // 0x00116310

#define g_numEntities IN_OBJECT(g_world, 0x59480, int *)  // 0x00667E80 slot count of the entity table
#define g_numCrashedTraffic IN_OBJECT(g_world, 0x12359c, int *)  // 0x00731F9C
#define g_maskA IN_OBJECT(g_world, 0x1265b0, unsigned __int64 *)  // 0x00734FB0
#define g_maskB IN_OBJECT(g_world, 0x1265a8, unsigned __int64 *)  // 0x00734FA8
extern int g_maxEntities;               // 0x004A1DAC
extern int g_maxContacts;                 // 0x004A1DB0
extern int g_maxCrashedTraffic;                 // 0x004A1DB4
extern int g_maxLooseProps;                  // 0x004A1DB8
extern int g_maxLooseParts;                  // 0x004A1DBC
void UpdateDebugMaxima();               // 0x00116110

extern int g_debugVertCount;            // 0x004A1DA4 vertices queued by the streamed-mesh debug callbacks
extern int g_debugLastSurfaceId;           // 0x004A1DA8 the last surface id, not a count
extern CRandom g_debugColourRandom;          // 0x00478A38
// A queued debug vertex (0x20 bytes).
struct SDebugVert
{
    float x, y, z;                      // +0x00
    char  pad0C[0x18 - 0x0C];
    CRGBA colour;                       // +0x18
    char  pad1C[4];
    SDebugVert() {}                     // must be here: it decides where the array is stored
};
SDebugVert g_debugVerts[64];                             // 0x005A7770
void __stdcall WalkMesh(int mesh, void *pos, void *fn, void *ctx);          // 0x001AFF70
// 0x0034F8F0 (Direct3D)
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant4(int reg, const void *data);
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);    // 0x001D7D50
struct SDebugTri;
bool StreamDebugCallbackTris(SDebugTri *tri);   // 0x00116A10 (WalkMesh callback)
bool StreamDebugCallbackLines(SDebugTri *tri, int mode);    // 0x00116520 (WalkMesh callback)

// FUNCTION: 0x00115fc0 ?ResetRacerSlot@CEntityTable@@
// Resets the loose parts that have come off the car in slot `index`, and marks its parts in the state PART_FLYING as
// PART_GONE. Called when the car's crash ends (CVehicle::StopCrashing) and when an AI's car leaves the full physics in a Road Rage.
void CEntityTable::ResetRacerSlot(int index)
{
    CONV_STACK_THIS();
    CCarObject *racer = slots[index].obj;
    int i;
    for (i = 0; i < Count(); i++) {
        CEntitySlot *s = &slots[i];
        // must be a bool local
        bool ownPart = slots[i].IsBody() && s->type == SLOTTYPE_PART && s->obj->ownerCar == racer;
        if (ownPart) {
            s->obj->Reset();
            s->dirty = 1;
        }
    }
    for (i = 0; i < racer->model->parts->count; i++) {
        unsigned char *p = (unsigned char *)&racer->partState->state[i];
        if (*p == PART_FLYING)
            *p = PART_GONE;
    }
}

// FUNCTION: 0x00116080
// Turns the debug display off and sets its defaults, once at boot. The two flags set to true (looseHitWorldAsBoxes, looseHitEachOtherAsBoxes) are no display: they
// choose how loose parts and props collide (debugdisplay.h).
void ResetDebugDisplay(CDebugDisplay *d)
{
    d->f18 = 1.5f;
    d->f1C = 0.3f;
    d->enabled = false;
    d->showHullPass = false;
    d->showEntityBoxes = false;
    d->b09 = false;
    d->b0B = false;
    d->showTrack = false;
    d->trackRandomColours = false;
    d->showCollisionTris = false;
    d->b0D = false;
    d->b0E = false;
    d->b0F = false;
    d->showHulls = false;
    d->b11 = false;
    d->looseHitWorldAsBoxes = true;
    d->looseHitEachOtherAsBoxes = true;
    d->trackColourMode = TRACKFILTER_ALL;
    d->numTriCars = 0;
    d->numHulls = 0;
    d->b01 = false;
    d->b02 = false;
    d->i20 = 0;
    d->i24 = 0;
    d->i28 = 0;
    d->i2C = 150;
    d->b03 = false;
    d->showHullNumbers = false;
    d->b05 = false;
    g_debugAlpha = 5.0f / 6.0f;
}

#define COUNT_BIT(mask) { if ((mask) & bit) count++; bit <<= 1; }

// FUNCTION: 0x00116110
// Debug statistics: remembers the most entities, contacts, crashed traffic cars, loose props (g_maskA) and loose car parts
// (g_maskB) there have been at one time.
void UpdateDebugMaxima()
{
    if (g_numEntities > g_maxEntities)
        g_maxEntities = g_numEntities;
    if (g_fxContactCount > g_maxContacts)
        g_maxContacts = g_fxContactCount;
    if (g_numCrashedTraffic > g_maxCrashedTraffic)
        g_maxCrashedTraffic = g_numCrashedTraffic;

    int count = 0;
    unsigned __int64 bit = 1;
    for (int i = 0; i < 8; i++) {
        COUNT_BIT(g_maskA);
        COUNT_BIT(g_maskA);
        COUNT_BIT(g_maskA);
        COUNT_BIT(g_maskA);
    }
    if (count > g_maxLooseProps)
        g_maxLooseProps = count;

    count = 0;
    bit = 1;
    for (int i = 0; i < 16; i++) {
        COUNT_BIT(g_maskB);
        COUNT_BIT(g_maskB);
        COUNT_BIT(g_maskB);
        COUNT_BIT(g_maskB);
    }
    if (count > g_maxLooseParts)
        g_maxLooseParts = count;
}

// FUNCTION: 0x00116270
// Debug pass: draws the collision hull of every body, driving traffic included, and the hull's normals.
void CDebugDisplay::DrawBodyHulls()
{
    for (int i = 0; i < g_numEntities; i++) {
        CEntitySlot *s = &g_entitySlots[i];
        CDebugShape *shape;
        if (s->type == SLOTTYPE_TRAFFIC) {
            if (!s->obj->body)
                continue;
            shape = &s->obj->body->shape;
        } else if (s->IsBody()) {
            shape = s->obj->shape;
        } else {
            continue;
        }
        if (shape) {
            ((CHull *)shape)->DrawDebug(s->model, showHullNumbers);
            DrawMeshNormals((CDebugMesh *)shape, s->model, shape->normals, shape->verts, showHullNumbers);
        }
    }
}

// FUNCTION: 0x00116310
// Debug pass: outlines each entity's bounding rectangle (magenta, or white when it appears in the
// contact list).
void DrawEntityBoxes()
{
    __declspec(align(16)) CColourF colour;
    CLine3D line;
    CVec4 c[4];
    colour.r = 1.0f;
    colour.g = 0.0f;
    colour.b = 1.0f;
    colour.a = 1.0f;
    c[0].y = g_debugPlaneY;
    c[1].y = g_debugPlaneY;
    c[2].y = g_debugPlaneY;
    c[3].y = g_debugPlaneY;
    for (int i = 0; i < g_numEntities; i++) {
        CEntitySlot *s = &g_entitySlots[i];
        colour.g = 0.0f;
        for (int j = 0; j < g_fxContactCount; j++) {
            if ((CEntitySlot *)g_fxContacts[j].e[0] == s || (CEntitySlot *)g_fxContacts[j].e[1] == s)
                colour.g = 1.0f;
        }
        c[0].x = s->minX;
        c[0].z = s->minZ;
        c[1].x = s->maxX;
        c[1].z = s->minZ;
        c[2].x = s->maxX;
        c[2].z = s->maxZ;
        c[3].x = s->minX;
        c[3].z = s->maxZ;
        line.a = c[0];
        line.b = c[1];
        line.Draw(&colour);
        line.a = c[1];
        line.b = c[2];
        line.Draw(&colour);
        line.a = c[2];
        line.b = c[3];
        line.Draw(&colour);
        line.a = c[3];
        line.b = c[0];
        line.Draw(&colour);
    }
}

// What the WalkMesh triangle callback reads of a mesh triangle: the three corners and the surface id.
struct SDebugTri
{
    char  pad00[0x10];
    CVec4 normal;                       // +0x10
    CVec4 v0;                           // +0x20
    CVec4 v1;                           // +0x30
    CVec4 v2;                           // +0x40
    char  pad50[0x60 - 0x50];
    const struct SDebugSurf *surf;      // +0x60 (surface record; flags at +4)
    int   pad64;
    int   surfaceId;                        // +0x68 (colour changes when it does)
};

// Sets a queued vertex's position. The two callbacks must use it, after they have lifted all three corners.
static __forceinline void SetDebugVertPos(SDebugVert &v, const CVec4 &pos)
{
    v.x = pos.x;
    v.y = pos.y;
    v.z = pos.z;
}

// The two callbacks must call CRGBA::Set (0x11F10), not expand it: this wrapper with inline_depth(0) does that.
#pragma inline_depth(0)
static __forceinline void SetColourOutOfLine(CRGBA &dst, const CVec4 &col) { dst.Set(col); }
#pragma inline_depth()

// The callbacks' working copy of a triangle's corners. Must be one struct, not three locals.
struct STri3 { CVec4 a, b, c; };
#undef V

// The surface of a triangle of the track.
struct SDebugSurf
{
    char           pad00[4];
    unsigned short flags;               // +0x04 low byte = surface type, high byte = attribute bits
};

// WalkMesh callback of the streamed-mesh debug pass (mode = DrawStreamDebug's trackColourMode): queues a
// triangle in a colour picked from the surface type (TRACKFILTER_CAMERA: from its attribute bits) and, like
// StreamDebugCallbackTris, flushes past 61 vertices; then draws the triangle's normal as a line.
// `mode` is an ETrackFilter; only TRACKFILTER_DRIVING looks at the attribute bit 0x1000. Except with TRACKFILTER_CAMERA, a triangle
// that faces down is red, and one with the attribute bit 0x8000 purple.
// FUNCTION: 0x00116520 ?StreamDebugCallbackLines@@YA_NPAUSDebugTri@@H@Z
// `type` must be read before `flags`, and the line's two scales must be two floats in their own blocks.
bool StreamDebugCallbackLines(SDebugTri *tri, int mode)
{
    __declspec(align(16)) CColourF colour;
    const SDebugSurf *surf = tri->surf;
    unsigned int type = surf->flags & 0xFF;
    unsigned short flags = surf->flags;
    if (mode == TRACKFILTER_DRIVING) {
        if (type == SURFACE_SHADOW || type == SURFACE_CAMERA_COLLISION_ONLY || (flags & 0x1000))
            return true;
    } else if (mode == TRACKFILTER_CRASHING || mode == TRACKFILTER_CAMERA) {
        if (type == SURFACE_CAMERA_COLLISION_ONLY || type == SURFACE_SHADOW || type == SURFACE_DRIVE_COLLIDE_ONLY || type == SURFACE_GAME_CHEVRONS)
            return true;
        if (mode == TRACKFILTER_CAMERA) {
            if (flags & 0x400) {
                colour.r = 0.45f;
                colour.g = 0.25f;
                colour.b = 0.0f;
                colour.a = 5.0f / 6.0f;
            } else if (flags & 0x800) {
                colour.r = 0.0f;
                colour.g = 0.0f;
                colour.b = 0.5f;
                colour.a = 5.0f / 6.0f;
            } else {
                colour.r = 0.25f;
                colour.g = 0.25f;
                colour.b = 0.25f;
                colour.a = 5.0f / 6.0f;
            }
            goto queue;                 // must stay a jump: this mode has its colour, the switch must not touch it
        }
    }
    // Grey: the road; brown: off the road; light blue: walls; green: chevrons; dark blue: only for driven cars; black: the rest.
    switch (type) {
    case SURFACE_ROAD_TARMAC: case SURFACE_ROAD_CONCRETE: case SURFACE_ROAD_CHEVRONS: case SURFACE_ROAD_DIRT:
    case SURFACE_ROAD_GRAVEL: case SURFACE_ROAD_COBBLES: case SURFACE_ROAD_SNOWY_COBBLES: case SURFACE_ROAD_PAVING:
    case SURFACE_ROAD_RUMBLE_STRIP: case SURFACE_ROAD_METAL_GRILLE: case SURFACE_ROAD_SNOW:
        colour.r = 0.25f;
        colour.g = 0.25f;
        colour.b = 0.25f;
        break;
    case SURFACE_OFFLINE_TARMAC: case SURFACE_OFFLINE_CONCRETE: case SURFACE_OFFLINE_DIRT: case SURFACE_OFFLINE_GRASS:
    case SURFACE_OFFLINE_GRAVEL: case SURFACE_OFFLINE_PAVEMENT: case SURFACE_OFFLINE_SAND: case SURFACE_OFFLINE_SNOW:
    case SURFACE_OFFLINE_RUMBLE_STRIP:
        colour.r = 0.45f;
        colour.g = 0.25f;
        colour.b = 0.0f;
        break;
    case SURFACE_WALL_DIRT_BANK: case SURFACE_WALL_RAILINGS: case SURFACE_WALL_ARMCO: case SURFACE_WALL_STONE:
    case SURFACE_WALL_HEDGE: case SURFACE_WALL_WOOD_FENCE: case SURFACE_WALL_CHAIN_FENCE: case SURFACE_WALL_CORRUGATED_METAL:
    case SURFACE_WALL_BILLBOARDS: case SURFACE_WALL_BARRIERS: case SURFACE_WALL_TREES:
        colour.r = 0.0f;
        colour.g = 0.25f;
        colour.b = 0.45f;
        break;
    case SURFACE_GAME_CHEVRONS:
        colour.r = 0.0f;
        colour.g = 0.5f;
        colour.b = 0.0f;
        break;
    case SURFACE_DRIVE_COLLIDE_ONLY:
        colour.r = 0.0f;
        colour.g = 0.0f;
        colour.b = 0.5f;
        break;
    default:
        colour.r = 0.0f;
        colour.g = 0.0f;
        colour.b = 0.0f;
        break;
    }
    colour.a = 5.0f / 6.0f;
    if (tri->normal.y < -0.1f) {
        colour.r = 1.0f;
        colour.g = 0.0f;
        colour.b = 0.0f;
        colour.a = 1.0f;
    }
    if (flags & 0x8000) {
        colour.r = 0.7f;
        colour.g = 0.0f;
        colour.b = 0.7f;
        colour.a = 1.0f;
    }
queue:
    {
        STri3 p;
        p.a.v = tri->v0.v;
        p.b.v = tri->v1.v;
        p.c.v = tri->v2.v;
#define a p.a
#define b p.b
#define c p.c
#define V ((SDebugVert *)g_debugVerts)
        a.y += 0.0254f;
        b.y += 0.0254f;
        c.y += 0.0254f;
        int n = g_debugVertCount;
        SetDebugVertPos(V[n], a);
        SetDebugVertPos(V[n + 1], b);
        SetDebugVertPos(V[n + 2], c);
        float k;
        {
            CVec4 col;
            k = 1.2f;
            col.v = _mm_mul_ps(*(const __m128 *)&colour, _mm_load1_ps(&k));
            SetColourOutOfLine(V[n].colour, col);
            k = 1.0f;
            col.v = _mm_mul_ps(*(const __m128 *)&colour, _mm_load1_ps(&k));
            SetColourOutOfLine(V[n + 1].colour, col);
            k = 0.8f;
            col.v = _mm_mul_ps(*(const __m128 *)&colour, _mm_load1_ps(&k));
            SetColourOutOfLine(V[n + 2].colour, col);
        }
        g_debugVertCount += 3;
        if (g_debugVertCount > 0x3D) {
            BeginSimpleDraw();
            BindDrawTexture(0);
            D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
            RwXbDrawWithState(5, g_debugVertCount, (int)g_debugVerts, 0x20);
            ResetAlphaBlend();
            g_debugVertCount = 0;
        }
#undef V
#undef a
#undef b
#undef c
        {
        CLine3D line;
        {
            float third = 3.0f;
            line.a.v = _mm_div_ps(_mm_add_ps(_mm_add_ps(p.a.v, p.b.v), p.c.v), _mm_load1_ps(&third));
        }
        {
            float len = 2.0f;
            line.b.v = _mm_add_ps(line.a.v, _mm_mul_ps(tri->normal.v, _mm_load1_ps(&len)));
        }
    if (tri->normal.y < -0.1f) {
        colour.r = 1.0f;
        colour.g = 0.0f;
        colour.b = 0.0f;
        colour.a = 1.0f;
    } else {
        colour.r = 0.75f;
        colour.g = 0.75f;
        colour.b = 0.0f;
        colour.a = 0.75f;
    }
        line.Draw(&colour);
        }
    }
    return true;
}
typedef char CheckSize_SDebugVert[sizeof(SDebugVert) == 0x20 ? 1 : -1];

// CRandom::Int, written out.
#define NEXT_RANDOM(r)                                              ((r).a = ((r).a << 16) + ((r).a >> 16), (r).a += (r).b, (r).b += (r).a, (unsigned)(r).a)

// FUNCTION: 0x00116a10
// WalkMesh callback of the streamed-mesh debug pass: queues one triangle lifted 0.0254 above the
// surface, in a random colour per surface id, and flushes the queue past 61 vertices.
// Each random colour must be computed in two statements.
bool StreamDebugCallbackTris(SDebugTri *tri)
{
    if (tri->surfaceId != g_debugLastSurfaceId) {
        g_debugLastSurfaceId = tri->surfaceId;
        float r;
        r = (float)NEXT_RANDOM(g_debugColourRandom) * g_breakerRandScale;
        g_debugColour.x = r * 0.416666657f;
        r = (float)NEXT_RANDOM(g_debugColourRandom) * g_breakerRandScale;
        g_debugColour.y = r * 0.416666657f;
        r = (float)NEXT_RANDOM(g_debugColourRandom) * g_breakerRandScale;
        g_debugColour.z = r * 0.416666657f;
    }
    STri3 p;
    p.a.v = tri->v0.v;
    p.b.v = tri->v1.v;
    p.c.v = tri->v2.v;
#define a p.a
#define b p.b
#define c p.c
#define V ((SDebugVert *)g_debugVerts)
    a.y += 0.0254f;
    b.y += 0.0254f;
    c.y += 0.0254f;
    int n = g_debugVertCount;
    SetDebugVertPos(V[n], a);
    SetDebugVertPos(V[n + 1], b);
    SetDebugVertPos(V[n + 2], c);
    float k;
    {
        CVec4 col;
        k = 1.2f;
        col.v = _mm_mul_ps(g_debugColour.v, _mm_load1_ps(&k));
        SetColourOutOfLine(V[n].colour, col);
        k = 1.0f;
        col.v = _mm_mul_ps(g_debugColour.v, _mm_load1_ps(&k));
        SetColourOutOfLine(V[n + 1].colour, col);
        k = 0.8f;
        col.v = _mm_mul_ps(g_debugColour.v, _mm_load1_ps(&k));
        SetColourOutOfLine(V[n + 2].colour, col);
    }
#undef a
#undef b
#undef c
    n += 3;
    g_debugVertCount = n;
    if (n > 0x3D) {
        BeginSimpleDraw();
        BindDrawTexture(0);
        D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
        RwXbDrawWithState(5, g_debugVertCount, (int)g_debugVerts, 0x20);
        ResetAlphaBlend();
        g_debugVertCount = 0;
    }
    return true;
}

static __forceinline void DrawQueuedDebugVerts()
{
    if (g_debugVertCount > 0) {
        BeginSimpleDraw();
        BindDrawTexture(0);
        D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
        RwXbDrawWithState(5, g_debugVertCount, (int)g_debugVerts, 0x20);
        ResetAlphaBlend();
        g_debugVertCount = 0;
    }
}

// FUNCTION: 0x00116cb0
// Debug pass: draws the track mesh of the streamed block under the first racer, coloured at random per surface (trackRandomColours)
// or by the kind of surface.
void DrawStreamDebug(CDebugDisplay *d)
{
    const float *carPos = &g_raceState.racerPool[0].matrix[12];     // the first racer's position
    CVec4 pos;
    pos.x = carPos[0];
    pos.y = carPos[1];
    pos.z = carPos[2];
    pos.w = 1000.0f;                    // the radius of what WalkMesh looks for: in effect the whole block
    CWorldStream *ws = &g_worldStreams[0];
    g_debugVertCount = 0;
    CVec4 query;
    query = pos;
    int slot = WorldSectionAt(ws, &query);
    if (d->trackRandomColours) {
        g_debugLastSurfaceId = 0;
        g_debugColourRandom.b = 0x2B9D6F8;
        g_debugColourRandom.a = 0xFD462907;
        SStreamBlock *blk = ws->ReadyB(slot);
        if (!blk)
            return;
        WalkMesh(blk->collision, &pos, (void *)StreamDebugCallbackTris, 0);
    } else {
        void *ctx = (void *)d->trackColourMode;
        SStreamBlock *blk = ws->ReadyB(slot);
        if (!blk)
            return;
        WalkMesh(blk->collision, &pos, (void *)StreamDebugCallbackLines, ctx);
    }
    DrawQueuedDebugVerts();
}

// ==== data this file owns ====
CRandom g_debugColourRandom;                                  // 0x00478A38
int g_unknown4A1DA0 = 0;                                 // 0x004A1DA0 nothing touches it
int g_debugVertCount = 0;                                // 0x004A1DA4
int g_debugLastSurfaceId = 0;                               // 0x004A1DA8
int g_maxEntities = 0;                                   // 0x004A1DAC
int g_maxContacts = 0;                                   // 0x004A1DB0
int g_maxCrashedTraffic = 0;                                     // 0x004A1DB4
int g_maxLooseProps = 0;                                      // 0x004A1DB8
int g_maxLooseParts = 0;                                      // 0x004A1DBC
CVec4 g_debugColour;                                     // 0x005A7F90
// ==== end of data ====
