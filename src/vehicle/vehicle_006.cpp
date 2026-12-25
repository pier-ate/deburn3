// Entity table maintenance and crash-state helpers (config/tu_split.csv tu 376, 0x115FC0-0x116E30).
#define OWN_g_fxContactCount            // (b6x) config/inobject_keep.txt
#include "core/inobject.h"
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

// Contacts: g_fxContacts (0x00731FC4, the +4 view of g_fxContactTable 0x00731FC0) and g_fxContactCount
// (0x00734FA0), both from fx/fxtypes.h (one definition for the final link; esc564/esc566).
#define g_debugPlaneY IN_OBJECT(g_world, 0x12b814, float *)  // 0x0073A214
void DrawEntityBoxes();                 // 0x00116310

#define g_numEntities IN_OBJECT(g_world, 0x59480, int *)  // 0x00667E80 slot count of the entity table
#define g_hudCarCount IN_OBJECT(g_world, 0x12359c, int *)  // 0x00731F9C
#define g_maskA IN_OBJECT(g_world, 0x1265b0, unsigned __int64 *)  // 0x00734FB0
#define g_maskB IN_OBJECT(g_world, 0x1265a8, unsigned __int64 *)  // 0x00734FA8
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
// 0x0034F8F0 d3d8ltcg (reg=ECX, data=EDX; d3d8.h). esc230: was declared as SetVSConstant4, a name with no body
// outside B3_MVP (a trap in the final link).
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant4(int reg, const void *data);
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);    // 0x001D7D50
struct SDebugTri;
bool StreamDebugCallbackTris(SDebugTri *tri);   // 0x00116A10 (WalkMesh callback, cdecl)
bool StreamDebugCallbackLines(SDebugTri *tri, int mode);    // 0x00116520 (WalkMesh callback, cdecl)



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

// FUNCTION: 0x00115fc0 ?ResetRacerSlot@CEntityTable@@
// esc560: 2 -> MATCH (permuter --gen mix, dp mutator: `(a && b && c) != 0`; the bool local is the same code). Earlier
// sessions tried ~25 address forms of the second loop's state read, all 2: the SIB order there follows the FIRST
// loop's condition shape (esc46_sib's branch context), not the address form.
// Table on the stack (ret 4), slot index in EAX.
void CEntityTable::ResetRacerSlot(int index)
{
    CONV_STACK_THIS();
    CCarObject *racer = slots[index].obj;
    int i;
    for (i = 0; i < Count(); i++) {
        CEntitySlot *s = &slots[i];
        // matching (esc560): the test as a bool value (a `bool` local, or `(..) != 0`) gives the second loop's
        // `[ecx+eax+0x4b2]` (counter as SIB base); the plain `if (a && b && c)` swaps it
        bool hit = slots[i].IsCar() && s->type == 7 && s->obj->target == racer;
        if (hit) {
            s->obj->Reset();
            s->dirty = 1;
        }
    }
    for (i = 0; i < racer->model->parts->count; i++) {
        unsigned char *p = (unsigned char *)&racer->partState->state[i];
        if (*p == 3)
            *p = 4;
    }
}

#define COUNT_BIT(mask) { if ((mask) & bit) count++; bit <<= 1; }

// FUNCTION: 0x00116110
// Debug statistics: remembers the highest entity/slot counts and populated mask bits seen so far.
void UpdateDebugMaxima()
{
    if (g_numEntities > g_maxEntities)
        g_maxEntities = g_numEntities;
    if (g_fxContactCount > g_maxContacts)
        g_maxContacts = g_fxContactCount;
    if (g_hudCarCount > g_maxSlotsC)
        g_maxSlotsC = g_hudCarCount;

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
        for (int j = 0; j < g_fxContactCount; j++) {
            if ((CEntitySlot *)g_fxContacts[j].e[0] == s || (CEntitySlot *)g_fxContacts[j].e[1] == s)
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
        D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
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
    char  pad00[0x10];
    CVec4 normal;                       // +0x10
    CVec4 v0;                           // +0x20
    CVec4 v1;                           // +0x30
    CVec4 v2;                           // +0x40
    char  pad50[0x60 - 0x50];
    const struct SDebugSurf *surf;      // +0x60 (surface record; flags at +4)
    int   pad64;
    int   m_68;                        // +0x68 (colour changes when it does)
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

// A queued vertex's position from a vector (f38r: the two callbacks' vertex stores are this setter, called
// after the three in-place 0.0254 lifts; written out field by field in any order they scored 29 / 43).
static __forceinline void SetDebugVertPos(SDebugVert &v, const CVec4 &pos)
{
    v.x = pos.x;
    v.y = pos.y;
    v.z = pos.z;
}
extern float g_debugColour[4];          // 0x005A7F90 (xyz random per surface id; w is g_debugDisplay5A7F9C)

// CRandom::Int stepped on the global generator, written out: the game inlines it here although CRGBA::Set below
// is out of line (inline_depth(0) would call Int too).
#define NEXT_RANDOM(r)                                              ((r).a = ((r).a << 16) + ((r).a >> 16), (r).a += (r).b, (r).b += (r).a, (unsigned)(r).a)

// The CRGBA::Set copy (0x11F10) is called out of line here: only this forwarding wrapper sits under
// inline_depth(0), so the rest of the two callbacks expands normally.
#pragma inline_depth(0)
static __forceinline void SetColourOutOfLine(CRGBA &dst, const CVec4 &col) { dst.Set(col); }
#pragma inline_depth()

// The callbacks' working copy of a triangle's corners (one aggregate: esc373 / esc425).
// (f39e: at file scope. As a local struct of each callback its constructor's symbol carried the callback's whole
// decorated name, so ltcgfull's name lookup found two symbols for 0x116520 and scored it "ambiguous".)
struct STri3 { CVec4 a, b, c; };

// FUNCTION: 0x00116a10 (h16v 6 -> 0 with no source change: the driver no longer escapes g_debugVertCount. History: f38u (6, no change): a LiftVec(CVec4 &) inline for the three lifts, an index-taking setter, the constant as a static const float, `a.y = a.y + K` / `K + a.y`, the count through an `int &`, `float k` above the lifts, the count read between the b and c lifts; worse: unsigned n 9, the count read at the function top 12, `if ((g_debugVertCount = n + 3) > 0x3D)` 14, the lift inside the setter 68, lifts in c,b,a / b,c,a order 58; f38r 43 -> 6:the nine vertex stores are the SetDebugVertPos setter (the sibling 0x116520's fix, MATCH there); left: 2 moved rows, the game loads the 0.0254 constant before the count (`movss xmm3,[K]; mov ebx,[count]`), ours the count first; same 6 with the count read before the copies / after the first copy / after the first lift, a `lift` local, `float k` declared first, `g_debugVertCount = n += 3`; worse: a vertex pointer local 35, the count re-read from the global 26-29, `n + 3` twice / a second count local / the tail compare on the global 14; best score 6. History: w60g: the function-wide inline_depth(0) of both callbacks is replaced by the SetColourOutOfLine wrapper (CRGBA::Set stays a call), identical scores (0x116A10 43, 0x116520 29); close: same instruction mix, but the game keeps three CVec4 copies at [esp+0x20..0x40] distinct from the colour temp at [esp+0x10] (frame 0x44, ours 0x34: our a copy takes [esp+0x10], the colour temp's slot, so a/b/c are not live together with col) and hoists 0.0254 into XMM3 for the three y additions with a different store order; tried: separate col local first, col declared before/after a,b,c, col per-use blocks (90, worse), a,b,c in an inner block, a,b,c copy-assign `a = tri->v0` (148, worse), CVec4 p[3] array (worse), local vertex count, hoisted lift constant, forceinline/macro for the random step; suspect: the game's a/b/c copies are live across the colour sets, our allocator frees a's slot early; best score 84; esc373 84 -> 57: the sibling 0x116520's statement order (`y += 0.0254f` in place, stores y,z,x / x,z,y / x,z,y: 67) and the three copies as members of ONE local aggregate (`struct STri3 { CVec4 a, b, c; } p;`): MSVC packs separate CVec4 locals by liveness (col reused a's slot), an aggregate is one unit, so col gets its own slot and the frame is the game's 0x44 (57); a `CVec4 p[3]` array also gives 0x44 but calls the vector constructor iterator (126); col in an inner block: neutral (kept, as the sibling); left: the x87 fmul of the colour scale scheduled before the add/add pair (game after) and the b/c lift adds scheduled later than the game's; esc530 57 -> 43: each colour as two statements `r = (float)rand * scale; colour = r * k` (the 0.41667 fmul now sits after the next random's adds, as the game's); left: the b.y/c.y adds (game: right after V[n].z, before a.x is loaded into XMM3) and the count load after the 0.0254 load; tried esc530: count read after the adds / after a.y, b/c adds after the V[n].z store (worse), the lift as a store expression (worse), a `lift` local (same), other add orders (worse), an unsigned temp for the random (same))
// WalkMesh callback of the streamed-mesh debug pass: queues one triangle lifted 0.0254 above the
// surface, in a random colour per surface id, and flushes the queue past 61 vertices.
bool StreamDebugCallbackTris(SDebugTri *tri)
{
    if (tri->m_68 != g_debugVertCountB) {
        g_debugVertCountB = tri->m_68;
        float r;
        r = (float)NEXT_RANDOM(g_random478A38) * g_breakerRandScale;
        g_debugColour[0] = r * 0.416666657f;
        r = (float)NEXT_RANDOM(g_random478A38) * g_breakerRandScale;
        g_debugColour[1] = r * 0.416666657f;
        r = (float)NEXT_RANDOM(g_random478A38) * g_breakerRandScale;
        g_debugColour[2] = r * 0.416666657f;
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
        col.v = _mm_mul_ps(*(const __m128 *)g_debugColour, _mm_load1_ps(&k));
        SetColourOutOfLine(V[n].colour, col);
        k = 1.0f;
        col.v = _mm_mul_ps(*(const __m128 *)g_debugColour, _mm_load1_ps(&k));
        SetColourOutOfLine(V[n + 1].colour, col);
        k = 0.8f;
        col.v = _mm_mul_ps(*(const __m128 *)g_debugColour, _mm_load1_ps(&k));
        SetColourOutOfLine(V[n + 2].colour, col);
    }
#undef a
#undef b
#undef c
    n += 3;
    g_debugVertCount = n;
    if (n > 0x3D) {
        BeginDebugDraw();
        BindShadowTexture(0);
        D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
        RwXbDrawWithState(5, g_debugVertCount, (int)g_debugVerts, 0x20);
        ResetAlphaBlend();
        g_debugVertCount = 0;
    }
    return true;
}
#undef V
#undef V
#undef V
#undef V

struct SDebugSurf
{
    char           pad00[4];
    unsigned short flags;               // +0x04 low byte = surface type, high byte = attribute bits
};

// WalkMesh callback of the streamed-mesh debug pass (mode = DrawStreamDebug's i14): queues a
// triangle in a colour picked from the surface type (mode 3: from its attribute bits) and, like
// StreamDebugCallbackTris, flushes past 61 vertices; then draws the triangle's normal as a line.
// FUNCTION: 0x00116520 ?StreamDebugCallbackLines@@YA_NPAUSDebugTri@@H@Z
// f38r 29 -> MATCH: the vertex positions go through the SetDebugVertPos(SDebugVert &, const CVec4 &) setter
// (x, y, z in order) after three plain in-place lifts `a.y += 0.0254f; ..`, count read after the lifts. The
// setter's reference parameter is what loads b.x before a.x is stored and flushes the b/c adds early; the
// same nine stores written out in the function never did (29-56 in 40+ orders). History:
// esc425 88 -> 71: the three copies as one aggregate (`struct STri3 { CVec4 a, b, c; } p;`, the
// sibling 0x116A10's esc373 form): the copies now sit at the game's +0x40/+0x50/+0x60. Left: the
// game stores V[n].y before a.y's stack write-back and adds b.y/c.y after V[n].z (scheduling); tried
// b/c adds moved after the V[n].z store (86, worse).
// f10a 71 -> 29: (1) `type` read from surf->flags BEFORE the `flags` local (the surface pointer as a named
// local): one more temp ahead of the switch, which shifts the EAX/ECX/EDX rotation of every later temp
// (the table index and all the &k leas) onto the game's; (2) the lifted y's as named floats stored to the
// vertex first and written back to the copies after (a at once, b/c before V[n+2].y); (3) the line's two
// scales as two block-scoped floats (one shared `k` CSEs the second `lea` into `mov eax, edx`).
// Left (13 rows): the game adds the b/c lifts right after the V[n].z store and loads a.x (XMM3) after b.x;
// tried 30 orders of the nine stores / three write-backs, x,y,z order, bx/cx locals, count read early.
// f16a (29, no change): the sibling 0x116A10's game code has the SAME schedule (b.x loaded into XMM0, then the
// b/c adds, then a.x into XMM3), so it is not an effect of the copies being read again below: the plain
// `a.y += K; b.y += K; c.y += K;` form scores 41 here (adds lazy, write-backs before the vertex stores), and
// it stays lazy when the centroid reads tri->v0..v2 instead of the copies. The game's adds are flushed because
// a.x needs XMM3 while b.x already sits in XMM0: the open question is what loads b.x (and c.x before the
// V[n+1].y store) one statement early.
bool StreamDebugCallbackLines(SDebugTri *tri, int mode)
{
    __declspec(align(16)) CColourF colour;
    const SDebugSurf *surf = tri->surf;
    unsigned int type = surf->flags & 0xFF;
    unsigned short flags = surf->flags;
    if (mode == 1) {
        if (type == 0x23 || type == 0x22 || (flags & 0x1000))
            return true;
    } else if (mode == 2 || mode == 3) {
        if (type == 0x22 || type == 0x23 || type == 0x24 || type == 0x20)
            return true;
        if (mode == 3) {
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
            goto queue;
        }
    }
    switch (type) {
    case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11:
        colour.r = 0.25f;
        colour.g = 0.25f;
        colour.b = 0.25f;
        break;
    case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 20:
        colour.r = 0.45f;
        colour.g = 0.25f;
        colour.b = 0.0f;
        break;
    case 21: case 22: case 23: case 24: case 25: case 26: case 27: case 28: case 29: case 30: case 31:
        colour.r = 0.0f;
        colour.g = 0.25f;
        colour.b = 0.45f;
        break;
    case 32:
        colour.r = 0.0f;
        colour.g = 0.5f;
        colour.b = 0.0f;
        break;
    case 36:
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
            BeginDebugDraw();
            BindShadowTexture(0);
            D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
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

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
// ==== end datadefs ====

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CRandom g_random478A38;                                  // 0x00478A38
int g_debugVertCount;                                    // 0x004A1DA4
int g_debugVertCountB;                                   // 0x004A1DA8
int g_maxEntities;                                       // 0x004A1DAC
int g_maxContacts;                                       // 0x004A1DB0
int g_maxSlotsC;                                         // 0x004A1DB4
int g_maxMaskA;                                          // 0x004A1DB8
int g_maxMaskB;                                          // 0x004A1DBC
float g_debugColour[4];                                  // 0x005A7F90
// ==== end of data ====
