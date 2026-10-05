// Entity table maintenance and crash-state helpers (config/tu_split.csv tu 376, 0x115FC0-0x116E30).
#include "core/defs.h"
#include "core/conv.h"
#include "vehicle/entitytable.h"
#include "vehicle/debugdisplay.h"
#include "assets/skeldebug.h"
#include "game/racers.h"
#include "vehicle/vehiclesim.h"
#include "world/worldstream.h"
#include "physics/physicsdebug.h"
#include "render/graphicsmgr.h"
#include "core/random.h"
#include "core/colour.h"
#include "fx/fxtypes.h"

extern CEntitySlot g_entitySlots[];     // 0x0064B380
struct CContact { CEntitySlot *a, *b; char pad08[0x30 - 8]; };   // 0x30 bytes, array at 0x00731FC4
extern CContact g_contacts[];           // 0x00731FC4
extern float g_debugPlaneY;             // 0x0073A214
void DrawEntityBoxes();                 // 0x00116310

extern int g_numEntities;               // 0x00667E80 slot count of the entity table
extern int g_numContacts;                 // 0x00734FA0 contact count
extern int g_numSlotsC;                 // 0x00731F9C
extern unsigned __int64 g_maskA;        // 0x00734FB0
extern unsigned __int64 g_maskB;        // 0x00734FA8
extern int g_maxEntities;               // 0x004A1DAC
extern int g_maxContacts;                 // 0x004A1DB0
extern int g_maxSlotsC;                 // 0x004A1DB4
extern int g_maxMaskA;                  // 0x004A1DB8
extern int g_maxMaskB;                  // 0x004A1DBC
void UpdateDebugMaxima();               // 0x00116110

extern int g_debugVertCount;            // 0x004A1DA4 vertices queued by the streamed-mesh debug callbacks
extern int g_debugVertCountB;           // 0x004A1DA8 (placeholder name)
extern CRandom g_random478A38;          // 0x00478A38
extern char g_debugVerts[];             // 0x005A7770 0x20-byte vertices
void __stdcall WalkMesh(int mesh, void *pos, void *fn, void *ctx);          // 0x001AFF70 (ret 0x10)
void SetVSConstant4(int reg, const void *data);                         // 0x0034F8F0 (reg=ECX, data=EDX)
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);    // 0x001D7D50
struct SDebugTri;
bool StreamDebugCallbackTris(SDebugTri *tri);   // 0x00116A10 (WalkMesh callback, cdecl)
void StreamDebugCallbackLines(void);    // 0x00116520 (address only; WalkMesh callback)



// FUNCTION: 0x00116080
// this in EAX. Turns every debug display flag off.
void ResetDebugDisplay(CDebugDisplay *d)
{
    d->f18 = 1.5f;
    d->f1C = 0.3f;
    d->enabled = false;
    d->show07 = false;
    d->show08 = false;
    d->b09 = false;
    d->b0B = false;
    d->show06 = false;
    d->b0A = false;
    d->showCollisionTris = false;
    d->b0D = false;
    d->b0E = false;
    d->b0F = false;
    d->showHulls = false;
    d->b11 = false;
    d->b12 = true;
    d->b13 = true;
    d->i14 = 0;
    d->numTriCars = 0;
    d->numHulls = 0;
    d->b01 = false;
    d->b02 = false;
    d->i20 = 0;
    d->i24 = 0;
    d->i28 = 0;
    d->i2C = 150;
    d->b03 = false;
    d->showSkeletons = false;
    d->b05 = false;
    g_debugDisplay5A7F9C = 5.0f / 6.0f;
}

// FUNCTION: 0x00115fc0 ?ResetRacerSlot@CEntityTable@@ (NONMATCHING table/racer registers swapped (EBP/EDI) and the type byte is reloaded for the ==7 test; tried: &slots[i], s++, IsCarType(char), member IsCar())
// Table on the stack (ret 4), slot index in EAX.
void CEntityTable::ResetRacerSlot(int index)
{
    CONV_STACK_THIS();
    CCarObject *racer = slots[index].obj;
    for (int i = 0; i < Count(); i++) {
        CEntitySlot *s = &slots[i];
        if (s->IsCar() && s->type == 7 && s->obj->target == racer) {
            s->obj->Reset();
            s->dirty = 1;
        }
    }
    for (int i = 0; i < racer->model->parts->count; i++) {
        if (racer->partState->state[i] == 3)
            racer->partState->state[i] = 4;
    }
}

#define COUNT_BIT(mask) { if ((mask) & bit) count++; bit <<= 1; }

// FUNCTION: 0x00116110
// Debug statistics: remembers the highest entity/slot counts and populated mask bits seen so far.
void UpdateDebugMaxima()
{
    if (g_numEntities > g_maxEntities)
        g_maxEntities = g_numEntities;
    if (g_numContacts > g_maxContacts)
        g_maxContacts = g_numContacts;
    if (g_numSlotsC > g_maxSlotsC)
        g_maxSlotsC = g_numSlotsC;

    int count = 0;
    unsigned __int64 bit = 1;
    for (int i = 0; i < 8; i++) {
        COUNT_BIT(g_maskA);
        COUNT_BIT(g_maskA);
        COUNT_BIT(g_maskA);
        COUNT_BIT(g_maskA);
    }
    if (count > g_maxMaskA)
        g_maxMaskA = count;

    count = 0;
    bit = 1;
    for (int i = 0; i < 16; i++) {
        COUNT_BIT(g_maskB);
        COUNT_BIT(g_maskB);
        COUNT_BIT(g_maskB);
        COUNT_BIT(g_maskB);
    }
    if (count > g_maxMaskB)
        g_maxMaskB = count;
}

// FUNCTION: 0x00116270
// Debug pass: draws every car's collision skeleton and mesh normals. `d` is on the stack (ret 4).
void CDebugDisplay::DrawSkeletons()
{
    for (int i = 0; i < g_numEntities; i++) {
        CEntitySlot *s = &g_entitySlots[i];
        CDebugShape *shape;
        if (s->type == 3) {
            if (!s->obj->body)
                continue;
            shape = &s->obj->body->shape;
        } else if (s->IsCar()) {
            shape = s->obj->shape;
        } else {
            continue;
        }
        if (shape) {
            ((CSkeleton *)shape)->DrawDebug(s->model, showSkeletons);
            DrawMeshNormals((CDebugMesh *)shape, s->model, shape->normals, shape->verts, showSkeletons);
        }
    }
}

// FUNCTION: 0x00116310
// Debug pass: outlines each entity's bounding rectangle (white, or magenta when it appears in the
// contact list).
void DrawEntityBoxes()
{
    __declspec(align(16)) CColourF colour;  // escapes (&colour): every store is kept, even g = 0 before the loop (esc21)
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
        for (int j = 0; j < g_numContacts; j++) {
            if (g_contacts[j].a == s || g_contacts[j].b == s)
                colour.g = 1.0f;
        }
        c[0].x = s->x0;
        c[0].z = s->z0;
        c[1].x = s->x1;
        c[1].z = s->z0;
        c[2].x = s->x1;
        c[2].z = s->z1;
        c[3].x = s->x0;
        c[3].z = s->z1;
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

static __forceinline void DrawQueuedDebugVerts()
{
    if (g_debugVertCount > 0) {
        BeginDebugDraw();
        BindShadowTexture(0);
        SetVSConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
        RwXbDrawWithState(5, g_debugVertCount, (int)g_debugVerts, 0x20);
        ResetAlphaBlend();
        g_debugVertCount = 0;
    }
}

// FUNCTION: 0x00116cb0
// Debug pass: runs a callback over the mesh of the streamed block under the first racer (the
// second walk colours it from a random seed), then draws whatever the callback queued.
void DrawStreamDebug(CDebugDisplay *d)
{
    const float *carPos = (const float *)((char *)&g_raceState.racerPool[0] + 0x40);   // first racer's position
    CVec4 pos;
    pos.x = carPos[0];
    pos.y = carPos[1];
    pos.z = carPos[2];
    pos.w = 1000.0f;
    CWorldStream *ws = &g_worldStreams[0];
    g_debugVertCount = 0;
    CVec4 query;
    query = pos;
    int slot = WorldSectionAt(ws, &query);
    if (d->b0A) {
        g_debugVertCountB = 0;
        g_random478A38.b = 0x2B9D6F8;
        g_random478A38.a = 0xFD462907;
        SStreamBlock *blk = ws->ReadyB(slot);
        if (!blk)
            return;
        WalkMesh(blk->m_A0, &pos, (void *)StreamDebugCallbackTris, 0);
    } else {
        void *ctx = (void *)d->i14;
        SStreamBlock *blk = ws->ReadyB(slot);
        if (!blk)
            return;
        WalkMesh(blk->m_A0, &pos, (void *)StreamDebugCallbackLines, ctx);
    }
    DrawQueuedDebugVerts();
}

// What the WalkMesh triangle callback reads of a mesh triangle: the three corners and the surface id.
struct SDebugTri
{
    char  pad00[0x20];
    CVec4 v0;                           // +0x20
    CVec4 v1;                           // +0x30
    CVec4 v2;                           // +0x40
    char  pad50[0x68 - 0x50];
    int   m_68;                         // +0x68 (colour changes when it does)
};
// A queued debug vertex (0x20 bytes at g_debugVerts).
struct SDebugVert
{
    float x, y, z;                      // +0x00
    char  pad0C[0x18 - 0x0C];
    CRGBA colour;                       // +0x18
    char  pad1C[4];
};
typedef char CheckSize_SDebugVert[sizeof(SDebugVert) == 0x20 ? 1 : -1];
extern float g_debugColour[4];          // 0x005A7F90 (xyz random per surface id; w is g_debugDisplay5A7F9C)

// CRandom::Int stepped on the global generator, written out: the game inlines it here although CRGBA::Set below
// is out of line (inline_depth(0) would call Int too).
#define NEXT_RANDOM(r)                                              ((r).a = ((r).a << 16) + ((r).a >> 16), (r).a += (r).b, (r).b += (r).a, (unsigned)(r).a)

// The CRGBA::Set copy (0x11F10) is called out of line here.
#pragma inline_depth(0)
// FUNCTION: 0x00116a10 (NONMATCHING close: same instruction mix, but the game keeps three CVec4 copies at [esp+0x20..0x40] distinct from the colour temp at [esp+0x10] (frame 0x44, ours 0x34 because the temp shares the first copy's slot) and hoists 0.0254 into XMM3 for the three y additions with a different store order; tried: separate col local first, CVec4 p[3] array (worse), local vertex count, forceinline/macro for the random step)
// WalkMesh callback of the streamed-mesh debug pass: queues one triangle lifted 0.0254 above the
// surface, in a random colour per surface id, and flushes the queue past 61 vertices.
bool StreamDebugCallbackTris(SDebugTri *tri)
{
    CVec4 col;
    if (tri->m_68 != g_debugVertCountB) {
        g_debugVertCountB = tri->m_68;
        g_debugColour[0] = (float)NEXT_RANDOM(g_random478A38) * g_breakerRandScale * 0.416667f;
        g_debugColour[1] = (float)NEXT_RANDOM(g_random478A38) * g_breakerRandScale * 0.416667f;
        g_debugColour[2] = (float)NEXT_RANDOM(g_random478A38) * g_breakerRandScale * 0.416667f;
    }
    CVec4 a, b, c;
    a.v = tri->v0.v;
    b.v = tri->v1.v;
    c.v = tri->v2.v;
    int n = g_debugVertCount;
#define V ((SDebugVert *)g_debugVerts)
    V[n].x = a.x;
    V[n].y = a.y + 0.0254f;
    V[n].z = a.z;
    V[n + 1].x = b.x;
    V[n + 1].y = b.y + 0.0254f;
    V[n + 1].z = b.z;
    V[n + 2].x = c.x;
    V[n + 2].y = c.y + 0.0254f;
    V[n + 2].z = c.z;
    float k = 1.2f;
    col.v = _mm_mul_ps(*(const __m128 *)g_debugColour, _mm_load1_ps(&k));
    V[n].colour.Set(col);
    k = 1.0f;
    col.v = _mm_mul_ps(*(const __m128 *)g_debugColour, _mm_load1_ps(&k));
    V[n + 1].colour.Set(col);
    k = 0.8f;
    col.v = _mm_mul_ps(*(const __m128 *)g_debugColour, _mm_load1_ps(&k));
    V[n + 2].colour.Set(col);
    n += 3;
    g_debugVertCount = n;
    if (n > 0x3D) {
        BeginDebugDraw();
        BindShadowTexture(0);
        SetVSConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
        RwXbDrawWithState(5, g_debugVertCount, (int)g_debugVerts, 0x20);
        ResetAlphaBlend();
        g_debugVertCount = 0;
    }
    return true;
}
#undef V
#pragma inline_depth()

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
float g_debugDisplay5A7F9C;                              // 0x005a7f9c
// ==== end datadefs ====
