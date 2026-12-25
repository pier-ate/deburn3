// The entity manager at 0x0060EA00 (config/tu_split.csv tu 517, 0x1A98C0-0x1AEAA0): debug / tweak
// overlays. Xbox build only. The manager is a huge object whose layout is unknown; members are
// reached through Field<T>(this, offset) until it is understood. Names are placeholders.
#include "core/inobject.h"
#include <string.h>
#include "core/rdataconst.h"            // g_k3A5FF0
#include <stddef.h>
#include <xtl.h>
#include "ai/airoad.h"
#include "world/worldenv.h"
#include "vehicle/vehiclesim.h"
#include "core/conv.h"
#include "debug/entitymgr.h"
#include "debug/entitymgr_types.h"
#include <new>
#include "app/racetask.h"
#include "assets/idlist.h"
#include "cg1/cgsid.h"
#include "cg1/raceclock.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "render/graphicsmgr.h"
#include "world/staticworld.h"
#include "world/worldstream.h"
#include "vehicle/netsnapshot.h"
#include "race/flowrecord.h"
#include "world/environment.h"
#include "render/lightvolume.h"
#include "cg1/math_001.h"
#include "physics/physicsdebug.h"
#include "rw/rwcore.h"
#include "app/feloadtask.h"
#include "gamemodes/modec.h"
#include "game/eventrequest.h"
#include "frontend/feview.h"
#include "net/netsession_min.h"         // g_netSession

template <class T>
static __forceinline T &Field(void *base, int offset)
{
    return *(T *)((char *)base + offset);
}

// Offsets inside the entity manager (0x60EA00).
enum
{
    kMgrName        = 0x1984,       // wchar_t[16]
    kMgrNumRacers   = 0x12B7C0,
    kMgrRacers      = 0x12B7D0,     // CRacer[], stride 0x27E0
    kMgrNumViews    = 0x12B79C,
    kMgrViews       = 0x12B7A8,     // pointers to per-view records (+0x18F8 = begin-frame flag)
};

// Leaves called from the functions below (stand-ins in the harness).
void __stdcall EntityMgr_Prepare(CB3World *mgr, int flag);   // 0x1AE340 (mgr on the stack, ret 4, flag=EBX)
void Render_Begin();                                            // 0x38D10
void ResetBlurPassStates();                                     // 0x39140 (src/render/render_009.cpp; tail-called)
#define g_meshRenderer IN_OBJECT(g_world, 0x12adb0, CMeshRenderer *)  // 0x007397B0 (g_flowRecords[2])
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
// The object at g_session+0x1B8 (an interface; only slot 41 is used).
struct ISessionObj
{
    virtual void S00();
    virtual void S01();
    virtual void S02();
    virtual void S03();
    virtual void S04();
    virtual void S05();
    virtual void S06();
    virtual void S07();
    virtual void S08();
    virtual void S09();
    virtual void S10();
    virtual void S11();
    virtual void S12();
    virtual void S13();
    virtual void S14();
    virtual void S15();
    virtual void S16();
    virtual void S17();
    virtual void S18();
    virtual void S19();
    virtual void S20();
    virtual void S21();
    virtual void S22();
    virtual void S23();
    virtual void S24();
    virtual void S25();
    virtual void S26();
    virtual void S27();
    virtual void S28();
    virtual void S29();
    virtual void S30();
    virtual void S31();
    virtual void S32();
    virtual void S33();
    virtual void S34();
    virtual void S35();
    virtual void S36();
    virtual void S37();
    virtual void S38();
    virtual void S39();
    virtual void S40();
    virtual char Slot41();
};

// The embedded objects the constructor 0x1A9930 sets up (placeholders: only their vtables are known;
// the classes are C_vt_003B122C, CB3PlayerCar, CB3AICar and C_vt_003B11C8).

// FUNCTION: 0x001a98c0
bool SVehicleFlags::Func_1A98C0()
{
    return m_216 == -1;
}

// FUNCTION: 0x001a9c40
SVehicleFlags *SVehicleFlags::Func_1A9C40()
{
    return this;
}

// ---- 0x1A98D0: a virtual of the vehicle classes (slot 5) ----
// FUNCTION: 0x001a98d0
int SVehicleFlags::Func_1A98D0()
{
    if (m_216 != -1 && m_1352)
        return 0;
    return 1;
}

// FUNCTION: 0x001aaee0
// Sort callback: descending by the float at +4.
int __cdecl VehicleDistanceQSortCallback(const void *a, const void *b)
{
    if (((const float *)a)[1] > ((const float *)b)[1])
        return -1;
    return 1;
}

// FUNCTION: 0x001a98f0
// Copies a wide-character name (15 characters at most, always terminated) into the manager.
void EntityMgr_SetName(CB3World *mgr, const short *src)
{
    short *dst = &Field<short>(mgr, kMgrName);
    short *end = dst + 15;
    *dst = *src;
    while (dst < end) {
        if (*src == 0)
            return;
        src++;
        dst++;
        *dst = *src;
    }
    *end = 0;
}

// FUNCTION: 0x001ae2f0 ?BeginReplayFrame@CB3World@@QAEXXZ
void CB3World::BeginReplayFrame()
{
    EntityMgr_Prepare(this, false);
    EntityMgr_Prepare(this, true);
    for (int i = 0; i < Field<int>(this, kMgrNumViews); i++)
        (&Field<char *>(this, kMgrViews))[i][0x18F8] = true;
}

// FUNCTION: 0x001ae2a0 ?BeginFrame@CB3World@@QAEXXZ
// (formerly not matching:  M39: two Prepare calls in an if/else (`if (!g) Prepare(0) else Prepare(1)`) now give the branch/xor-mov ebx and the imm-1 store; left: the guard exit of the loop pops EBX before the jle (the game jumps to one shared pop/ret) and lacks the loop-top pad; tried (M39): while loop, guard+do-while, trailing return, flag local; earlier: bool/int/uchar flag, ternary, bool local, !=0)
void CB3World::BeginFrame()
{
    if (!Field<int>(&g_graphicsManager, 0x50))
        EntityMgr_Prepare(this, 0);
    else
        EntityMgr_Prepare(this, 1);
    for (int i = 0; i < Field<int>(this, kMgrNumViews); i++)
        (&Field<char *>(this, kMgrViews))[i][0x18F8] = true;
}

// FUNCTION: 0x001ab5f0
// Clears a 0x24DC-byte buffer (two 0x2A0-dword tables and the counters behind them).
bool EntityMgr_ClearBuffers(void *buf)
{
    Field<int>(buf, 0x24C0) = 0;
    Field<int>(buf, 0x24C4) = 0;
    Field<int>(buf, 0x24C8) = 0;
    Field<char>(buf, 0x24D9) = 0;
    Field<char>(buf, 0x24D8) = 0;
    Field<int>(buf, 0x24D4) = -1;
    memset(buf, 0, 0x2A0 * 4);
    memset((char *)buf + 0xA80, 0, 0x2A0 * 4);
    Field<int>(buf, 0x24CC) = 0;
    Field<short>(buf, 0x24D0) = 0;
    return true;
}

// The debug triangle buffer (the 0x24DC-byte block cleared by EntityMgr_ClearBuffers): 126 vertices
// of 32 bytes from +0x1500 (position, colour at +0x18), the vertex count at +0x24C4.
struct SDebugVertex
{
    float x, y, z;
    char  pad0C[0x18 - 0x0C];
    CRGBA colour;
    char  pad1C[4];
};
struct SDebugTriBuffer
{
    char         pad0000[0x1500];
    SDebugVertex v[126];
    int          m_24C0;
    int          count;                 // +0x24C4
};

// Spelled as a macro: the helper would stay out of line under inline_depth(0) below.
#define AddDebugVertex(buf, p, packed)                  \
    do {                                                \
        SDebugVertex *v = &(buf)->v[(buf)->count];      \
        v->x = (p)->x;                                  \
        v->y = (p)->y;                                  \
        v->z = (p)->z;                                  \
        (buf)->v[(buf)->count].colour = (packed);       \
        (buf)->count++;                                 \
    } while (0)

#pragma inline_depth(0)             // the game calls CRGBA::Set (0x11F10) out of line here
// FUNCTION: 0x001ab650
// Adds one coloured quad (two triangles p1 p2 p3 / p3 p2 p4) to the debug triangle buffer (this=EDI, first
// colour in ECX) if six vertices still fit.
void __stdcall EntityMgr_AddDebugQuad(SDebugTriBuffer *buf, const CVec4 *colour0, const CVec4 *p1, const CVec4 *p2,
                                      const CVec4 *p3, const CVec4 *p4, const CVec4 *colour1,
                                      const CVec4 *colour2, const CVec4 *colour3)
{
    CONV_STACK(p3);
    CRGBA c0, c1, c2, c3;
    c0.Set(*colour0);
    c1.Set(*colour1);
    c2.Set(*colour2);
    c3.Set(*colour3);
    if (buf->count + 6 > 126)
        return;
    AddDebugVertex(buf, p1, c0);
    AddDebugVertex(buf, p2, c1);
    AddDebugVertex(buf, p3, c2);
    AddDebugVertex(buf, p3, c2);
    AddDebugVertex(buf, p2, c1);
    AddDebugVertex(buf, p4, c3);
}
#pragma inline_depth()

// FUNCTION: 0x001aa920
void EntityMgr_Clock(CB3World *mgr)
{
    bool ready = ((CWorldStream *)((char *)mgr + 0x12ADC8))->Follow();
    if (g_numLocalRacers == 2) {
        if (!((CWorldStream *)((char *)mgr + 0x12AF94))->Follow())
            ready = false;
    }
    bool waiting = !ready;
    Field<bool>(mgr, 0x144331) = waiting;
    CRaceClock *clock = (CRaceClock *)mgr;
    if (waiting) {
        if (clock->m_running) {
            clock->Update();
            clock->m_running = false;
        }
    } else if (!Field<bool>(mgr, 0x144330) && !clock->m_running) {
        clock->Update();
        clock->m_running = true;
    }
}

extern CLightVolume g_lightVolume;              // 0x00549E50
extern "C" void LightDraw(int a, int b, int c); // 0x1D7D10

// FUNCTION: 0x001ad350
// Draws every mesh group of the lists [first, last) selected by mode (0, 1, else) whose light-volume type isn't 2.
void __stdcall EntityMgr_DrawMeshLists(CMeshRenderer *renderer, int mode)
{
    Render_Begin();
    int first, last;
    switch (mode) {
    case 0:
        first = 0;
        last = Field<signed char>(Field<char *>(renderer, 4), 0x14);
        break;
    case 1:
        first = Field<signed char>(Field<char *>(renderer, 4), 0x14);
        last = Field<signed char>(Field<char *>(renderer, 4), 0x15);
        break;
    default:
        first = Field<signed char>(Field<char *>(renderer, 4), 0x15);
        last = Field<short>(Field<char *>(renderer, 4), 0x1C);
        break;
    }
    for (int i = first; i < last; i++) {
        CMeshGroupList *list = (CMeshGroupList *)(Field<char *>(Field<char *>(renderer, 4), 0x24) + i * 8);
        for (int g = 0; g < list->count; g++) {
            CMeshGroup *group = &list->groups[g];
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)&group->batch, 0x1C);
            for (int k = 0; k < group->batch.numParts; k++) {
                CMeshPart *part = &group->batch.parts[k];
                short idx = ((short *)group->data)[k];
                int *type = (int *)(Field<char *>(Field<char *>(renderer, 4), 8) + idx * 0x28);
                if (*type != 2) {
                    g_lightVolume.SetTypeB(type);
                    LightDraw(Field<int>(part, 0x80), Field<int>(part, 0x84), Field<int>(part, 0x88));
                }
            }
        }
    }
    ResetBlurPassStates();
}

// FUNCTION: 0x001ad4a0
// The ring slot (0..m_numB-1) of the lighting block containing pos, searched over the nine slots
// around the camera's, or -1.
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    if (!Field<char>(stream, 0x44))
        return -1;
    int first = Field<int>(stream, 0x4C) - 4;
    if (first < 0)
        first += stream->m_numB;
    int last = first + 9;
    int slot;
    if (first < last) {
        int n = stream->m_numB;
        int i = first;
        do {
            slot = i % n;
            if (BlockContains((const SBlockBounds *)((char *)Field<void *>(stream, 0x17C + slot * 4) + 0x70), pos))
                return slot;
            i++;
        } while (i < last);
    }
    return -1;
}

// FUNCTION: 0x001ab560
// Late in a race (past 1800 s, 2400 s with the front-end flag) retires every racer that hasn't finished.
void EntityMgr_RetireLate(CB3World *mgr)
{
    float limit = g_k3A5FF0;
    if (g_fe_5A3759)
        limit = g_k3A5FF4;
    if (!Field<bool>(mgr, 0x144333) && Field<float>(mgr, 0x20) > limit) {
        for (int i = 0; i < Field<int>(mgr, kMgrNumRacers); i++) {
            CRacer *racer = (CRacer *)((char *)mgr + kMgrRacers + i * 0x27E0);
            if (Field<int>(racer, 0x10D8) == 0) {
                Field<short>(racer, 0x10D0) = 6 - Field<short>(racer, 0x27D0);
                racer->Retire(2);
                Field<float>(racer, 0x16DC) = Field<float>(mgr, 0x20);
            }
        }
    }
}

// FUNCTION: 0x001ae200 ?EntityMgr_RenderStream@@YAXPAX@Z
void EntityMgr_RenderStream(void *task)
{
    if (!Field<char>(task, 0x44))
        return;
    SStreamIndex *index = g_streamIndex;
    if (Field<signed char>(Field<void *>(task, 0x1C8), 0x7D) < 0)
        return;
    if (Field<char>(&g_graphicsManager, 0x56)
        && !(&g_hudHidden)[Field<int>(task, 0x1C) * 0x27E0]
        && !g_noFrontEndReturn
        && (!g_game.IsShowingReplay()
            || !Field<ISessionObj *>(g_session, 0x1B8)->Slot41())) {
        Render_Begin();
        CMeshGroupList *list = (CMeshGroupList *)(Field<char *>(index, 0x28) + Field<signed char>(Field<void *>(task, 0x1C8), 0x7D) * 8);
        g_meshRenderer.RenderList(list);
        ResetBlurPassStates();
    }
}

// FUNCTION: 0x001aae30
void __stdcall EntityMgr_SetTrack(CB3World *mgr, CgsID track)
{
    Field<CgsID>(mgr, 0x12B790) = track;
    if (track != 0) {
        char name[16];
        CgsIDToString(track, name);
        Field<bool>(mgr, 0x12B799) = name[3] == 'M';
        Field<bool>(mgr, 0x12B798) = g_game.trackList.IsEnabled(track);
        bool v;
        if (g_game.trackList.Find(track) < 0)
            v = true;
        else
            v = g_game.trackList.enabled[g_game.trackList.Find(track) + 0x80] != 0;
        Field<bool>(mgr, 0x12B79A) = v;
    }
}

// ---- 0x1A99F0: the constructor of the manager's CEntTypeE block (this=EBX; 0xEE950 bytes at +0x3C910) ----
// Only the embedded vehicle-record classes are constructed: 2 + 5 + 5 + 0x40 objects of one wheel-bearing
// base class (vtable 0x3B1188 while its arrays are built), then 0x20 + 0x40 plain vtable-only records.
// 0x1A9C40 (return this) is the element constructor handed to the vector constructor iterator.
// FUNCTION: 0x001a99f0 ??0SEntTypeEBody@@QAE@XZ (this=EBX; the member arrays are declared in debug/entitymgr_types.h)
SEntTypeEBody::SEntTypeEBody()
{
}
// The header's CEntTypeE (opaque bytes) constructs the body in place through this.
inline void EntityMgr_InitBuffers(void *p)
{
    ((SEntTypeEBody *)p)->SEntTypeEBody::SEntTypeEBody();
}
// FUNCTION: 0x001a9930 ??0SEntityLayout@@QAE@XZ
SEntityLayout::SEntityLayout()
{
}

// ---- light-volume / debug-draw helpers (0x1AABD0-0x1AD797; placeholder names) ----
extern D3DSurface *g_effectTarget;              // 0x004A1D04 (render/render_004.cpp)
extern D3DSurface *g_effectSavedTarget;         // 0x004A1D08
// Link-only: the game reloads g_effectTarget after stores (its address is never taken); the harness escapes it, but
// in the final link it is a plain extern whose load LTCG would hoist. Removed by /OPT:REF (no image bytes).
__declspec(selectany) void *volatile g_linkEscapeEntityMgr[] = { &g_effectTarget };
extern unsigned char g_fe_4A1D2B;              // 0x004A1D2B
extern struct CLock g_snapBufferLock;  // 0x003F9D24
#define g_unk3F9D24 IN_OBJECT(g_snapBufferLock, 0, int *)  // 0x003F9D24
extern int g_cullTotals[2][6];                  // 0x00479530 / 0x00479548 (interleaved zeroing)
extern CLightVolume g_lightVolume;              // 0x00549E50

// RenderWare/XDK helpers outside LTCG (cdecl).
int  FrustumTest(void *frustum, const void *corners);       // 0x1B23F0 the frustum at g_graphicsManager+0x680 vs 8 corners
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x1D7D50
extern "C" void LightDraw(int a, int b, int c);             // 0x1D7D10
void SetBlendMode(int mode);                                // 0x43D40 (mode=EAX), render/shadow.cpp

static __forceinline void *Frustum()
{
    return (char *)&g_graphicsManager + 0x680;
}

// FUNCTION: 0x001ad050
// Draws the lit parts of a mesh group that the frustum sees.
void CMeshRenderer::RenderGroup(CMeshGroup *group)
{
    CBoxCorners box;
    box.Build((const CBoxBasis *)group);
    if (FrustumTest(Frustum(), &box)) {
        D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)&group->batch, 0x1C);
        for (int i = 0; i < group->batch.numParts; i++) {
            CMeshPart *part = &group->batch.parts[i];
            short idx = ((short *)group->data)[i];
            g_lightVolume.SetType((int *)(Field<char *>(Field<void *>(this, 4), 8) + idx * 0x28));
            LightDraw(Field<int>(part, 0x80), Field<int>(part, 0x84), Field<int>(part, 0x88));
        }
    }
}

#include "render/water.h"
#include "gamemodes/gamemode.h"
#include <math.h>

// RenderGroup keeps its EBX parameter only when called from a frame without forced-alignment objects (esc44).
static __forceinline void RenderReflGroup(CMeshRenderer *r, CMeshGroup *g)
{
    r->RenderGroup(g);
}

// i8v (12 -> MATCH): the material type's flags at +0x24 are a 16-bit word tested with 0x200, not a byte at +0x25 tested with 2.
// VC narrows the test to `test byte [ty+0x25],2` late, and then folds the address and puts the test before the `lea`.
// FUNCTION: 0x001ad120
// Older notes: (score 12 (h13v: 52 forms of the water-group block, idx / part order, type pointer or full path, scroll forms: 12 at best; esc253, was 83): ddc's form - one function-scope `int i` for all four loops, part read before ty, a SetVertexShaderConstant1 call per arm - plus the driver pinning the D3D stand-in's ECX/EDX fastcall. Left: the game tests [ecx+eax*8+0x25] before the lea ebx,ty (ours lea first; 1 moved + branch offsets, ddc 12 too); tried: ty only inside the scroll arm (49); w54d: the flag test through its own base + idx * 0x28 + 0x25 expression while ty stays (25), ty declared before part (31))
// The stream's water: frustum-tests the water groups (one bit each), draws the visible ones with the
// blur-pass states, the reflected groups through ReflectView(fov)/SetViewTransforms, then the visible
// water again with the trail-pass states and the type's UV scroll in VS constant 0x63.
void CMeshRenderer::RenderWater(float fov, CMeshGroupList *list, CMeshGroupList *refl)
{
    unsigned mask = 0;
    int i;
    for (i = 0; i < list->count; i++) {
        CBoxCorners box;
        box.Build((const CBoxBasis *)&list->groups[i]);
        if (FrustumTest(Frustum(), &box))
            mask |= 1u << i;
    }
    if (!mask)
        return;
    SetBlurPassStates();
    for (i = 0; i < list->count; i++) {
        if (mask & (1u << i)) {
            CMeshGroup *g = &list->groups[i];
            CMeshPart *part = g->batch.parts;
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)&g->batch, 0x1C);
            LightDraw(Field<int>(part, 0x80), Field<int>(part, 0x84), Field<int>(part, 0x88));
        }
    }
    if (refl) {
        g_graphicsManager.ReflectView(fov);
        for (i = 0; i < refl->count; i++)
            RenderReflGroup(&g_meshRenderer, &refl->groups[i]);
        SetViewTransforms((SWaterView *)&g_graphicsManager);
    }
    SetTrailPassStates();
    for (i = 0; i < list->count; i++) {
        if (mask & (1u << i)) {
            CMeshGroup *g = &list->groups[i];
            int idx = *(short *)g->data;
            CMeshPart *part = g->batch.parts;
            char *ty = Field<char *>(Field<void *>(this, 4), 8) + idx * 0x28;
            if (Field<unsigned short>(ty, 0x24) & 0x200) {
                CVec4 scroll;
                scroll.x = 1.0f - (Field<float>(ty, 0x1C) - (float)floor(Field<float>(ty, 0x1C)));
                scroll.y = 0.0f;
                scroll.z = 0.0f;
                D3DDevice_SetVertexShaderConstant1(0x63, &scroll);
            } else {
                CVec4 still;
                still.x = 0.0f;
                still.y = 0.0f;
                still.z = 0.0f;
                D3DDevice_SetVertexShaderConstant1(0x63, &still);
            }
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)&g->batch, 0x1C);
            LightDraw(Field<int>(part, 0x80), Field<int>(part, 0x84), Field<int>(part, 0x88));
        }
    }
}

// FUNCTION: 0x001ad510
// Walks one chain of lighting records (linked by signed bytes at +0x8C) of the block at
// [stream->m_near[0][a]] starting at the entry in the link table; draws those the frustum sees.
void __stdcall DrawLightChainA(CWorldStream *ws, int a, int b, bool all)
{
    bool started = false;
    signed char c = Field<signed char>(Field<char *>(ws, 0x1C4), a * 0xA9 + b + 0x12D);
    while (c >= 0) {
        char *rec = Field<char *>(ws->m_near[0][a], 0x5C) + c * 0x90;
        if (all || FrustumTest(Frustum(), rec)) {
            if (!started) {
                short idx = Field<short>(Field<char *>(ws, 0x1C4), 0x84 + b * 2);
                g_lightVolume.SetType((int *)(Field<char *>(g_streamIndex, 8) + idx * 0x28));
                started = true;
            }
            LightDraw(Field<int>(rec, 0x80), Field<int>(rec, 0x84), Field<int>(rec, 0x88));
        }
        c = rec[0x8C];
    }
}

// FUNCTION: 0x001ad5e0
// The same walk over the second block row (m_near[1], links at +0x180) with the other volume type.
void __stdcall DrawLightChainB(CWorldStream *ws, int a, int b, bool all)
{
    bool started = false;
    signed char c = Field<signed char>(Field<char *>(ws, 0x1C4), a * 0xA9 + b + 0x180);
    while (c >= 0) {
        char *rec = Field<char *>(ws->m_near[1][a], 0x5C) + c * 0x90;
        if (all || FrustumTest(Frustum(), rec)) {
            if (!started) {
                short idx = Field<short>(Field<char *>(ws, 0x1C4), 0x84 + b * 2);
                g_lightVolume.SetTypeB((int *)(Field<char *>(g_streamIndex, 8) + idx * 0x28));
                started = true;
            }
            LightDraw(Field<int>(rec, 0x80), Field<int>(rec, 0x84), Field<int>(rec, 0x88));
        }
        c = rec[0x8C];
    }
}

// The debug buffer's wall table: 42 triangles (three corners and the normal, 64 bytes each) from +0xA80, the
// count at +0x24C8 and the road position (segment, node) the walls start from at +0x24CC / +0x24D0. Filled by
// BuildWalls for one local player's section of the track.
struct SWallTri
{
    CVec4 p0, p1, p2, n;
};
struct SDebugWallBuffer
{
    SWallTri       quad[42];            // +0x000 the near-player quads (GatherWalls, two triangles each)
    SWallTri       tri[42];             // +0xA80
    char           pad1500[0x24C0 - 0x1500];   // the debug vertex buffer (SDebugTriBuffer::v)
    int            quadCount;           // +0x24C0 entries used in quad[]
    int            vertCount;           // +0x24C4 (SDebugTriBuffer::count)
    int            count;               // +0x24C8
    CRoadSeg      *seg;                 // +0x24CC
    unsigned short node;                // +0x24D0
    int            lastSplit;           // +0x24D4 the split the walls were last anchored at
    bool           fadeIn;              // +0x24D8
    bool           nearPlayer;          // +0x24D9 the player is within 6 splits of the anchor

    void GatherWalls(int player);       // 0x1AB820 (this=ECX, ret 4)
    void BuildWalls(int player);        // 0x1AC430 (this=ESI, ret 4)
};
typedef char CheckOff_WallCount[offsetof(SDebugWallBuffer, count) == 0x24C8 ? 1 : -1];
typedef char CheckOff_WallTri[offsetof(SDebugWallBuffer, tri) == 0xA80 ? 1 : -1];
typedef char CheckOff_WallQuadCount[offsetof(SDebugWallBuffer, quadCount) == 0x24C0 ? 1 : -1];
typedef char CheckOff_WallLast[offsetof(SDebugWallBuffer, lastSplit) == 0x24D4 && offsetof(SDebugWallBuffer, nearPlayer) == 0x24D9 ? 1 : -1];

// The racer record fields GatherWalls reads: the road position (segment, node, fraction) and the split.
struct SRacerRoadView
{
    char           pad0000[0x18C4];
    CRoadSeg      *seg;                 // +0x18C4
    unsigned short node;                // +0x18C8
    float          frac;                // +0x18CC fraction from the previous split to the next
    int            split;               // +0x18D0
    char           pad18D4[0x18FA - 0x18D4];
    bool           m_18FA;
};
typedef char CheckOff_RacerRoad[offsetof(SRacerRoadView, m_18FA) == 0x18FA ? 1 : -1];

// A CVec4 built from four stores (the wall colours are set up by the function, not by data).
struct SWallColour : CVec4
{
    __forceinline SWallColour(float a, float b, float c, float d) { x = a; y = b; z = c; w = d; }
};

// Section ranges that switch the walls on, keyed by the race's two header words (0x3F7660, two entries).
struct SWallSection
{
    CgsID key;                          // +0x00 compared with the id at g_raceState.f0c / f10
    int lo1, hi1, a1, b1;               // +0x08 section range, node offset, flip flag
    int lo2, hi2, a2, b2;               // +0x18
};
SWallSection g_wallSections[2] = {      // 0x003F7660
    { 0x50534190691D4000ui64, 0x1C, 0x27, 0x4B0, 0, 0x50, 0x5C, 0x2BB, 1 },
    { 0x5053419069445000ui64, 0x48, 0x55, 0x46A, 1, 0x7D, 0x88, 0x274, 0 },
};

#include "core/maths.h"

// The game calls these small helpers out of line at some sites of the wall code and expands them at others.
#pragma inline_depth(0)
static __forceinline void WallRaise(CVec4 &p, float dy) { p.SetY(p.GetY() + dy); }
static __forceinline void WallDrop(CVec4 &p, float dy) { p.SetY(p.GetY() - dy); }
static __forceinline int WallClampCall(int x, int lo, int hi) { return Clamp(x, lo, hi); }
struct SNormaliseCall { static __forceinline void Do(CVec4 &v) { v.Normalise(); } };
struct SCrossCall { static __forceinline void Do(CVec4 &n, const CVec4 &a, const CVec4 &b) { n.v = Vec4Cross(a, b).v; } };
#pragma inline_depth()
static __forceinline int WallClamp(int x, int lo, int hi) { return Min(Max(x, lo), hi); }
struct SNormaliseInline { static __forceinline void Do(CVec4 &v) { v.Normalise(); } };
struct SCrossInline { static __forceinline void Do(CVec4 &n, const CVec4 &a, const CVec4 &b) { n.v = Vec4Cross(a, b).v; } };

// The two triangles of one wall quad (q0, q1 the lower corners, q2, q3 above them), wound the other way when `flip`
// is set. Every statement goes through tri[count] again; the first corner and the last count++ stand in both arms.
template <class N>
static __forceinline void AddWallQuad(N, SDebugWallBuffer *w, const CVec4 &q0, const CVec4 &q1, const CVec4 &q2,
                                      const CVec4 &q3, int flip)
{
    if (flip == 0) {
        w->tri[w->count].p0.v = q0.v;
        w->tri[w->count].p1.v = q1.v;
        w->tri[w->count].p2.v = q2.v;
        w->tri[w->count].n = Vec4Cross(Vec4Sub(q2, q0), Vec4Sub(q1, q0));
        N::Do(w->tri[w->count].n);
        w->count++;
        w->tri[w->count].p0.v = q2.v;
        w->tri[w->count].p1.v = q1.v;
        w->tri[w->count].p2.v = q3.v;
        w->tri[w->count].n = Vec4Cross(Vec4Sub(q3, q2), Vec4Sub(q1, q2));
        N::Do(w->tri[w->count].n);
        w->count++;
    } else {
        w->tri[w->count].p0.v = q0.v;
        w->tri[w->count].p1.v = q2.v;
        w->tri[w->count].p2.v = q1.v;
        w->tri[w->count].n = Vec4Cross(Vec4Sub(q1, q0), Vec4Sub(q2, q0));
        N::Do(w->tri[w->count].n);
        w->count++;
        w->tri[w->count].p0.v = q1.v;
        w->tri[w->count].p1.v = q2.v;
        w->tri[w->count].p2.v = q3.v;
        CVec4 a = Vec4Sub(q1, q2), b = Vec4Sub(q3, q2);
        w->tri[w->count].n = Vec4Cross(a, b);
        N::Do(w->tri[w->count].n);
        w->count++;
    }
}

// The wall quad over road node `nd` of segment `rs`: its two road points dropped 30, and the same two raised 2020.
template <class N>
static __forceinline void AddWallAt(N how, SDebugWallBuffer *w, const CRoadSeg *rs, unsigned short nd, int flip,
                                    CVec4 &q0, CVec4 &q1, CVec4 &q2, CVec4 &q3)
{
    const unsigned short *pr = (const unsigned short *)rs->m_track->m_points + nd * 2;
    const CVec4 *pts = (const CVec4 *)g_pickupState[4];
    q0.v = pts[pr[0]].v;
    q1.v = pts[pr[1]].v;
    q2.v = q0.v;
    q3.v = q1.v;
    WallDrop(q0, 30.0f);
    WallDrop(q1, 30.0f);
    WallRaise(q2, 2020.0f);
    WallRaise(q3, 2020.0f);
    AddWallQuad(how, w, q0, q1, q2, q3, flip);
}

// The section of the ready B block in `lane`, or -1.
static __forceinline int ReadySection(CWorldStream *ws, int lane)
{
    if (lane >= 0) {
        SStreamBlock *blk = ws->ReadyB(lane);
        if (blk)
            return blk->section;
    }
    return -1;
}

static __forceinline float ClampFi(float x, float lo, float hi) { return ClampF(x, lo, hi); }   // inlined by the game

// One near-wall triangle: a, b, c, then the normal (c - a) x (b - a). The first quad calls Vec4Cross, the loop's
// expand it (C).
template <class C>
static __forceinline void AddNearTri(C, SDebugWallBuffer *w, const CVec4 &a, const CVec4 &b, const CVec4 &c, CVec4 &da)
{   // da: the caller's work vector (one stack slot with the ribbon direction, as in the game)
    __m128 va = a.v, vb = b.v, vc = c.v;
    w->quad[w->quadCount].p0.v = va;
    w->quad[w->quadCount].p1.v = vb;
    w->quad[w->quadCount].p2.v = vc;
    CVec4 db;
    db.v = _mm_sub_ps(vc, va);
    da.v = _mm_sub_ps(vb, va);
    C::Do(w->quad[w->quadCount].n, db, da);
    SNormaliseCall::Do(w->quad[w->quadCount].n);
    w->quadCount++;
}

// One quad of the walls ahead of the player (node `nd` of segment `rs`): the node's two road points dropped 5 and
// raised 20; if the player is near, two wall triangles; then one coloured debug quad, faded outwards (along the
// edge, at most 15 long) on whichever sides continue the road. d is the caller's work vector. Returns the node.
template <class C>
static __forceinline const CRoadNode *GatherQuad(C how, SDebugWallBuffer *w, const CRoadSeg *rs, unsigned short nd, const CVec4 &wall,
                                     const CVec4 &fade, CVec4 &q0, CVec4 &q1, CVec4 &q2, CVec4 &q3, CVec4 &d)
{
    const unsigned short *pr = &((const unsigned short *)rs->m_track->m_points)[nd * 2];
    unsigned short a = pr[0], b = pr[1];
    if (b == a)
        return &rs->m_track->m_nodes[nd];
    CVec4 p0, p1;
    p0.v = ((const CVec4 *)g_pickupState[4])[a].v;
    p1.v = ((const CVec4 *)g_pickupState[4])[b].v;
    q0.v = p0.v;
    q1.v = p1.v;
    q2.v = p0.v;
    q3.v = p1.v;
    q0.y -= 5.0f;
    q1.y -= 5.0f;
    q2.y += 20.0f;
    q3.y += 20.0f;
    if (w->nearPlayer) {
        AddNearTri(how, w, q0, q1, q2, d);
        AddNearTri(how, w, q2, q1, q3, d);
    }
    const CRoadNode *gn = &rs->m_track->m_nodes[nd];
    if ((gn->m_flags & 7) == 5) {
        CVec4 e1, e2;
        bool hasA = false, hasB = false;
        if (gn->m_seg[0] != 0xFF)
            hasA = true;
        if (gn->m_seg[1] != 0xFF)
            hasB = true;
        if (hasA) {
            if (hasB) {
                d.v = _mm_sub_ps(q1.v, q0.v);
                d.y = 0.0f;
                if (30.0f > d.NormaliseLength()) {
                    EntityMgr_AddDebugQuad((SDebugTriBuffer *)w, &wall, &q0, &q1, &q2, &q3, &wall, &wall, &wall);
                    return gn;
                }
            }
            d.v = _mm_sub_ps(q1.v, q0.v);
            d.y = 0.0f;
            float len = d.NormaliseLength();
            len = len > 15.0f ? 15.0f : len;
            e1 = Vec4Add(q0, d * len);
            e2 = Vec4Add(q2, d * len);
            EntityMgr_AddDebugQuad((SDebugTriBuffer *)w, &wall, &q0, &e1, &q2, &e2, &fade, &wall, &fade);
        }
        if (hasB) {
            d.v = _mm_sub_ps(q0.v, q1.v);
            d.y = 0.0f;
            float len = d.NormaliseLength();
            len = len > 15.0f ? 15.0f : len;
            e1 = Vec4Add(q1, d * len);
            e2 = Vec4Add(q3, d * len);
            EntityMgr_AddDebugQuad((SDebugTriBuffer *)w, &fade, &e1, &q1, &e2, &q3, &wall, &fade, &wall);
        }
    } else {
        EntityMgr_AddDebugQuad((SDebugTriBuffer *)w, &wall, &q0, &q1, &q2, &q3, &wall, &wall, &wall);
    }
    return gn;
}

// Splits from `idx` to `c`, the shorter way round the circuit. (The differences written out again at the returns: a local
// for them merges the two `return` tails, 0x1AB9D0.)
static __forceinline int SplitsAhead(int c, int idx)
{
    if (c >= idx) {
        if (c - idx < g_raceState.numSplits / 2)
            return c - idx;
        return g_raceState.numSplits - c + idx;
    }
    if (idx - c > g_raceState.numSplits / 2)
        return c - idx + g_raceState.numSplits;
    return idx - c;
}

// m12l (183, 18 forms): `da` before `db` in AddNearTri gives the game's order there, but a and b stay in each other's XMM register (208).
// m14l (183): in the first quad the game puts the node address in a register before it reads the flags (0x1ABD74), ours folds it,
// which shifts the EAX/ECX/EDX rotation behind it; node returned per exit 244, equal arms 244-329, load orders 244-460; 25 forms.
// m4p (183): the points through references or stored one by one, the node by offset, the flags in another order 183-199; 12 forms.
// FUNCTION: 0x001ab820 ?GatherWalls@SDebugWallBuffer@@QAEXH@Z (NONMATCHING 183; l1w 211 -> 183: d shared by the triangles' edge and the
// ribbon direction, e1 / e2 in the coloured arm (frame 0xa4 and all slots as in the game), both points read before the stores. Left:
// the near triangle's corner a in XMM0 (ours XMM2), and in the loop hasB in a slot and nd * 10 in ESI: `&rs->m_track->m_nodes[nd]`
// returned from each exit gives both and the game's code behind the loop's quad, but scores 244 as EAX/ECX/EDX rotate from
// 0x1ABD74 on; about 95 forms. i6v 278 -> 211: the clamp arm's count through a 16-bit local (one more scratch register, which turns the rotation of the
// first quad), both point indices read into locals before the compare, the node returned by GatherQuad, SplitsAhead without a difference local, `goto ahead`
// (about 700 climbed and 130 listed forms). Left: the second point is stored before the first is loaded, the near triangle's first corner in XMM0 (ours XMM2),
// hasB in a slot in the loop's quad, nd * 10 in ESI, frame 0xb4 / 0xa4. i2v 1266 -> 278: rewritten from the game's code at normal inline depth (only Clamp, Normalise and the first quad's Vec4Cross in depth(0) helpers), the near normal's operands the other way round (the draft had it negated), the three vertices read before the stores, pr[] read again for the points, `dist` through two gotos, this pinned to ECX in the driver. Left: frame 0xc4 vs 0xa4: rs is spilled and hasB sits in BL where the game keeps rs in EBX, hasB at [esp+0x13] and nd * 10 in ESI. When the loop's quad returns &rs->m_track->m_nodes[nd] from each exit, frame (0xb4), rs, hasB and ESI are as in the game, but the scratch registers from the clamp on (game `movzx edx,[ecx+0xc]`, ours ecx) keep the early exit apart: 336-392. History: h12v 1374 -> 1266: the two constructors and the fade's clamp expanded, fade first. Older: whole body differs (766 of ~770 lines): this arrives in EAX (game ECX), frame 0x104 vs 0xa4, the SWallColour/CVec4 constructors and the AddDebugQuad calls stay out of line under inline_depth(0) (the game inlines the colour set-up as four movss stores and keeps the 0x754B30 guard bit); control flow written from the disassembly, not yet aligned; tried: 2 compiles (forceinline colour ctor: no change))
// Per frame for local player `player` (car+0x1590, from PlayerCar update 0x117870): anchors the wall window at
// the player's road position (re-anchoring when the split changed by a sensible step), sets the fade of the
// wall colour from the distance (in track length) to the anchor, then walks the road graph from 15 nodes before
// the end of the first link chain and emits the near wall triangles and the debug quads along the second link
// chain, and finally builds the wall triangles (BuildWalls).
void SDebugWallBuffer::GatherWalls(int player)
{
    CONV_STACK(player);
    CONV_DECLARED(SDebugWallBuffer::GatherWalls);   // i9t: this in ECX in the link too (its caller 0x117870 matches there)
    SWallColour fade(0.5f, 0.0f, 0.0f, 0.0f);
    static SWallColour wallColour(0.5f, 0.0f, 0.0f, 1.0f);    // 0x754B30 (guard 0x754B40)
    struct { CVec4 p0, p1, p2, p3; } q;
    CVec4 d;
    quadCount = 0;
    vertCount = 0;
    SRacerRoadView *rec = (SRacerRoadView *)((char *)&g_raceState.racerPool[0] + player * 0x27E0);
    CRoadSeg *rseg = rec->seg;
    if (rseg == 0)
        return;
    if (g_raceState.numSplits <= 0)
        return;
    int cur = rec->split;
    int prev = lastSplit;
#define WALL_ANCHOR() do { seg = rseg; node = rec->node; lastSplit = rec->split; } while (0)
    if (cur != prev) {
        if (prev < 0) {
            WALL_ANCHOR();
        } else if (g_raceState.pointToPoint) {
            if (cur > prev)
                WALL_ANCHOR();
        } else if (cur > prev) {
            if (cur - prev < g_raceState.numSplits / 2)
                WALL_ANCHOR();
        } else {
            if (prev - cur > g_raceState.numSplits / 2)
                WALL_ANCHOR();
        }
    }
#undef WALL_ANCHOR
    int idx = (lastSplit + g_raceState.numSplits - 10) % g_raceState.numSplits;
    float anchor = idx == 0 ? 0.0f : g_raceState.splits[idx - 1].distance;
    int sp;
    if (g_raceState.pointToPoint) {
        sp = rec->split - idx;
    } else {
        sp = SplitsAhead(rec->split, idx);
    }
    if (sp < 6)
        nearPlayer = true;
    else
        nearPlayer = false;
    int s2 = rec->split;
    float lo = s2 == 0 ? 0.0f : g_raceState.splits[s2 - 1].distance;
    float hi = g_raceState.splits[s2].distance;
    float total = g_raceState.splits[g_raceState.numSplits - 1].distance;
    float pos = (hi - lo) * rec->frac + lo;
    float dist;
    if (g_raceState.pointToPoint) {
        if (s2 >= idx)
            goto behind;
    } else {
        int half = g_raceState.numSplits / 2;
        if (s2 >= idx) {
            if (s2 - idx >= half)
                goto ahead;
            goto behind;
        } else if (idx - s2 > half) {
            goto behind;
        }
    }
ahead:
    if (anchor >= pos)              // the anchor lies ahead of the player
        dist = anchor - pos;
    else
        dist = total + anchor - pos;
    goto measured;
behind:
    if (pos >= anchor)
        dist = pos - anchor;
    else
        dist = pos + total - anchor;
measured:
    if (dist > 20.0f) {
        wallColour.w = 0.0f;
        fadeIn = false;
    } else {
        wallColour.w = ClampFi((20.0f - dist) * 0.05f, 0.0f, 0.2f);
        fadeIn = rec->m_18FA == 0;
    }
    // Walk to the end of the first link chain, then back 15 nodes.
    CRoadSeg *rs = seg;
    unsigned short nd = node;
    CRoadNode *rn = &rs->m_track->m_nodes[nd];
    unsigned short s = rn->m_seg[0];
    unsigned short n = rn->m_next[0];
    while (s != 0xFF) {
        rs = &g_roadSegs[s];
        nd = n;
        rn = &rs->m_track->m_nodes[nd];
        s = rn->m_seg[0];
        n = rn->m_next[0];
    }
    int x = nd - 15;
    if (rs->m_track->m_loops) {
        x += rs->m_track->m_count;
        x %= rs->m_track->m_count;
    } else {
        unsigned short count = rs->m_track->m_count;    // 16 bits: the game takes a fresh register for it (0x1ABB9B)
        x = WallClampCall(x, 0, count - 1);
    }
    nd = (unsigned short)x;
    GatherQuad(SCrossCall(), this, rs, nd, wallColour, fade, q.p0, q.p1, q.p2, q.p3, d);
    rn = &rs->m_track->m_nodes[nd];
    s = rn->m_seg[1];
    n = rn->m_next[1];
    while (s != 0xFF) {
        rs = &g_roadSegs[s];
        nd = n;
        const CRoadNode *walked = GatherQuad(SCrossInline(), this, rs, nd, wallColour, fade, q.p0, q.p1, q.p2, q.p3, d);
        s = walked->m_seg[1];
        n = walked->m_next[1];
    }
    BuildWalls(player);
}

// FUNCTION: 0x001ac430 ?BuildWalls@SDebugWallBuffer@@QAEXH@Z (i2v 940 -> 0: normal inline depth, only the out-of-line calls in depth(0) helpers (536); the first quad's Normalise called, the loop's expanded (350); the first corner and the last count++ written in both arms (75); a / b as named vectors in the flipped arm's second triangle (35); rs->m_track read at each use, no track local (8); g_localCountA escaped in the driver (0))
// Builds the wall triangles beside the road for local player `player`: finds the track section the player's
// stream is in, looks it up in g_wallSections, walks the road graph to the end of its first link chain and
// emits one quad per node along the second link chain from there (shifted by the section's node offset).
void SDebugWallBuffer::BuildWalls(int player)
{
    CONV_STACK(player);
    struct { CVec4 p0, p1, p2, p3; } q;     // one block: the four points sit in ascending slots
    count = 0;
    CLocalSlot *slot = player < g_localCountA ? &g_localSlotA + player : 0;
    int stream = *((signed char *)slot + 0x217);
    int lane = *((signed char *)slot + 0x216);
    int section = ReadySection(&g_worldStreams[stream], lane);
    int i;
    int want, flip;
    for (i = 0; i < 2; i++) {
        if (g_wallSections[i].key == *(const CgsID *)&g_raceState.f0c) {    // one 64-bit id (f0c, f10)
            if (section > g_wallSections[i].lo1 && section < g_wallSections[i].hi1) {
                want = g_wallSections[i].a1;
                flip = g_wallSections[i].b1;
                goto found;
            }
            if (section > g_wallSections[i].lo2 && section < g_wallSections[i].hi2) {
                want = g_wallSections[i].a2;
                flip = g_wallSections[i].b2;
                goto found;
            }
        }
    }
    return;
found:
    CRoadSeg *rs = seg;
    unsigned short nd = node;
    CRoadNode *rn = &rs->m_track->m_nodes[nd];
    int off = want - *(short *)rn;
    unsigned char s = rn->m_seg[0];
    unsigned short n = rn->m_next[0];
    while (s != 0xFF) {
        rs = &g_roadSegs[s];
        nd = n;
        rn = &rs->m_track->m_nodes[nd];
        s = rn->m_seg[0];
        n = rn->m_next[0];
    }
    if ((short)off) {
        int x = (short)off + nd;
        if (rs->m_track->m_loops)
            x = (x + rs->m_track->m_count) % rs->m_track->m_count;
        else
            x = WallClamp(x, 0, rs->m_track->m_count - 1);
        nd = (unsigned short)x;
    }
    AddWallAt(SNormaliseCall(), this, rs, nd, flip, q.p0, q.p1, q.p2, q.p3);
    rn = &rs->m_track->m_nodes[nd];
    s = rn->m_seg[1];
    n = rn->m_next[1];
    while (s != 0xFF) {
        rs = &g_roadSegs[s];
        nd = n;
        AddWallAt(SNormaliseInline(), this, rs, nd, flip, q.p0, q.p1, q.p2, q.p3);
        rn = &rs->m_track->m_nodes[nd];
        s = rn->m_seg[1];
        n = rn->m_next[1];
    }
}

// FUNCTION: 0x001acd20
// Draws the buffered debug triangles (count at +0x24C4, vertices at +0x1500) when enabled (+0x24D8).
void EntityMgr_DrawDebugBuffer(CB3World *mgr)
{
    if (Field<bool>(mgr, 0x24D8) && Field<int>(mgr, 0x24C4) > 0) {
        BeginDebugDraw();
        BindShadowTexture(0);
        SetBlendMode(0);
        g_fe_4A1D2B = 0;
        RwXbSetRenderState(0x93, 0);
        RwXbSetRenderState(0x40, 0);
        int n = Field<int>(mgr, 0x24C4);
        D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);   // 0x34F8F0 (reg=ECX, data=EDX)
        RwXbDrawWithState(5, n, (int)((char *)mgr + 0x1500), 0x20);
        ResetAlphaBlend();
    }
}

// Instanced light-volume draws (render_010): 0x3A840 for plain volumes, 0x3AAD0 for spinning ones and type 9.
void __stdcall LightVolumeDrawInstances(CLightVolume *lv, char count, const float *m, char all);   // 0x3A840
void __stdcall LightVolumeDrawInstancesLit(char count, const float *m, CLightVolume *lv, char all); // 0x3AAD0 (count=AL, m=ECX, lv/all on the stack, ret 8)

static __forceinline void DrawCrashProp(const CMatrix *mat)
{
    if (!g_lightVolume.hasMatrix && *g_lightVolume.type != 9)
        LightVolumeDrawInstances(&g_lightVolume, 1, (const float *)mat, 0);
    else
        LightVolumeDrawInstancesLit(1, (const float *)mat, &g_lightVolume, 0);
}

// CLightVolume::Setup (0x3A740) without the spin, as the game expands it here.
static __forceinline void SetupVolume(CLightVolume &lv, void *vb, int mode, float nearSq, float farSq, bool rotate,
                                      const CLightBox &box, int *type)
{
    lv.vertexBuffer = vb;
    lv.rangeMode = mode;
    lv.nearSq = nearSq;
    lv.farSq = farSq;
    lv.hasMatrix = rotate;
    lv.SetBox(box);
    lv.SetType(type);
}

// FUNCTION: 0x001ace00 (h16v 3 -> 0: the session test through a named bool in front of the loops turns the three SIB forms. History: h13v 192 -> 3: the light-volume set-up through an inline helper with full member paths as arguments, one `short sec` reused, lists[sec][t][e] written out, the session read before g_streamIndex. Left: three SIB forms, game `[eax+esi]` (list + sec*4), ours `[esi+eax]`; 25 forms of the two reads all 3. Before: register allocation: the game keeps g_streamIndex in EBX (spilled to [esp+0x1c]) and rec offset in [esp+0x14] with the object loads reordered (session first, index second); ours holds index in a different register and re-reads it from the stack; frame (ebp, and esp,-16) and the SetStreamSource/Lit/plain branches now match; tried: stride ternary vs two calls, index local, CB3GameMode::Slot44 thiscall, CONV_ALIGN16_OBJ; esc554 223 -> 192: the game loads rec+0x68, rec+0x64 and computes the SetType pointer BEFORE the g_lightVolume stores (esc540: loads above stores stay in source order), so they are locals read first (farR, nearR, type); left: the squares (game `mulss x,x` in place, ours `movaps` copy then mulss; `x *= x` identical), index in EBX vs ours reloaded from [esp+0x10] each pass)
// The crash props (gm+0x5B): per light-volume type of the stream, the props still standing in the 17 linked
// sections (state 2 = knocked loose, drawn as an object) and the loose ones. Skipped while the session's
// mode object (slot 44) says so. this = the table (EDI); numLinks, the base section and the link offsets.
void SCrashPropTable::Draw(char numLinks, short base, const signed char *offs)
{
    CONV_ALIGN16_OBJ();
    CB3GameMode *obj = Field<CB3GameMode *>(g_session, 0x1B8);
    SStreamIndex *index = g_streamIndex;
    bool skip = obj && obj->Slot44();       // a named bool: with the test written in the if, three [list + sec*4] reads swap base and index
    if (skip)
        return;
    for (int t = 0; t < typeCount; t++) {
#define PROP_REC (Field<char *>(index, 0x3C) + t * 0x70)    // written out at each use
        SetupVolume(g_lightVolume, PROP_REC + 0x20, 0, Field<float>(PROP_REC, 0x64) * Field<float>(PROP_REC, 0x64),
                    Field<float>(PROP_REC, 0x68) * Field<float>(PROP_REC, 0x68), false, *(const CLightBox *)PROP_REC,
                    (int *)(Field<char *>(index, 8) + Field<short>(PROP_REC, 0x5C) * 0x28));
#undef PROP_REC
        if (*g_lightVolume.type == 9)
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)g_lightVolume.vertexBuffer, 0x18);
        else
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)g_lightVolume.vertexBuffer, 0x14);
        for (int k = 0; k < numLinks; k++) {
            short sec = (short)(offs[k] + base);
            if (sec < 0)
                sec += index->m_numSections;
            sec %= index->m_numSections;
            for (short e = 0; e < counts[sec][t]; e++) {
                if (lists[sec][t][e].state != 2)
                    DrawCrashProp(&mats[lists[sec][t][e].matrix]);
            }
        }
        for (short e = 0; e < looseCount; e++) {
            if (loose[e].type != t || loose[e].state == 2)
                continue;
            DrawCrashProp(&mats[loose[e].matrix]);
        }
    }
}

// FUNCTION: 0x001aabd0
// Resets the debug counters and the effect render targets (this=ESI).
void EntityMgr_ResetEffects(CB3World *mgr)
{
    for (int i = 0; i < 6; i++) {
        g_cullTotals[0][i] = 0;
        g_cullTotals[1][i] = 0;
    }
    Field<char>(mgr, 0x126B49) = 0;
    Field<char>(mgr, 0x126B4A) = 0;
    Field<int>(mgr, 0x126B3C) = 9;
    Field<int>(mgr, 0x126B40) = 3;
    Field<char>(mgr, 0x126B4B) = 0;
    g_unk3F9D24 = 2;
    Field<int>(&g_environment, 0x140) = 0x19;
#pragma inline_depth(0)     // the game calls the library's function here (0x1AABD0 159 -> 0 with d3d8ltcg.lib linked)
    if (g_effectTarget)
        D3DResource_Release((D3DResource *)g_effectTarget);
    if (g_effectSavedTarget)
        D3DResource_Release((D3DResource *)g_effectSavedTarget);
#pragma inline_depth()
    Field<char>(mgr, 0x129D59) = 0;
    Field<char>(mgr, 0x12ADA9) = 0;
    Field<int>(mgr, 0x12ADB8) = 0x19;
    if (Field<CgsID>(mgr, 0x12B790) != 0) {
        Field<int>(mgr, 0x12ADD8) = 0x19;
        Field<int>(mgr, 0x12AFA4) = 0x19;
        Field<int>(mgr, 0x12B250) = 0x19;
    }
}

// FUNCTION: 0x001ad6b0
// Clears the 17 visibility flags (+0x58) and sets bits 0-1 of each from the frustum test of its
// block's bounding box (the block pointers at +0x7C); this=EAX.
void WorldStream_CullBlocks(void *self)
{
    unsigned short *flags = &Field<unsigned short>(self, 0x58);
    memset(flags, 0, 17 * sizeof(unsigned short));
    void **blocks = &Field<void *>(self, 0x7C);
    for (int n = 17; n != 0; n--, blocks++, flags++) {
        char *b = (char *)*blocks;
        if (b) {
            CVec4 off;
            off.v = _mm_setzero_ps();
            off.y = Field<float>(b, 0x1C);
            CVec4 c[8];
            CVec4 c0, c1, c2, c3;
            c0 = Field<CVec4>(b, 0x10);
            c1 = Field<CVec4>(b, 0x20);
            c2 = Field<CVec4>(b, 0x30);
            c3 = Field<CVec4>(b, 0x40);
            c[0] = c0;
            c[1] = c1;
            c[2] = c2;
            c[3] = c3;
            c[4] = Vec4Add(c0, off);
            c[5] = Vec4Add(c1, off);
            c[6] = Vec4Add(c2, off);
            c[7] = Vec4Add(c3, off);
            int vis = FrustumTest(Frustum(), c);
            *flags = (*flags & 0xFFFC) | vis;
        } else {
            *(unsigned char *)flags &= 0xFC;
        }
    }
}

// ---- 0x1AD7A0: the track's lit stream ----
// Culls the 17 stream blocks (0x1AD6B0), then for every visible block binds its vertex buffer and
// draws its light chains (0x1AD510) with stage 0 address mode 3; then the 8 near mesh-group lists
// (RenderGroup 0x1AD050) and the sky/backdrop group (0x1AD120) between Render_Begin/Render_End.
// stream=stack, ret 4. (Promoted from the MVP draft Mvp_RenderStreamLit_1AD7A0.)
static __forceinline float StreamCameraFov(char *cam)
{
    if (!cam)
        return 0.0f;
    return Field<float>(cam, 0x80);
}

// FUNCTION: 0x001ad7a0
// M33: RenderWater is declared (fov, list, refl): list is the register arg (EDI), refl and fov are the stack args, and
// the game's call site evaluates refl, then list, then fov (right to left over the declaration), not list first.
void __stdcall EntityMgr_RenderStreamLit(CWorldStream *stream)
{
    SStreamIndex *index = g_streamIndex;
    if (!Field<char>(stream, 0x44))
        return;
    WorldStream_CullBlocks(stream);
    Render_Begin();
    RwXbSetStageState(0, 3, 3);
    RwXbSetStageState(0, 4, 3);
    RwXbSetStageState(0, 8, 4);
    for (int j = 0; j < 17; j++) {
        int vis = Field<unsigned char>(stream, 0x58 + j * 2) & 3;
        if (vis && Field<char>(&g_graphicsManager, 0x57)) {
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)(Field<char *>(stream, 0x7C + j * 4) + 0x50), 0x1C);
            for (int i = 0; i < Field<signed char>(Field<char *>(stream, 0x1C4), 0x73); i++)
                DrawLightChainA(stream, j, i, vis == 2);
        }
    }
    RwXbSetStageState(0, 3, 2);
    RwXbSetStageState(0, 4, 2);
    for (int k = 0; k < 8; k++) {
        signed char c = Field<signed char>(Field<char *>(stream, 0x1C8), 0x74 + k);
        if (c >= 0 && Field<char>(&g_graphicsManager, 0x55)) {
            char *list = Field<char *>(index, 0x24) + c * 8;
            for (int g = 0; g < Field<short>(list, 0); g++)
                g_meshRenderer.RenderGroup((CMeshGroup *)(Field<char *>(list, 4) + g * 0x60));
        }
    }
    if (Field<char>(&g_graphicsManager, 0x55)) {
        char *t = Field<char *>(stream, 0x1C4);
        signed char wc = Field<signed char>(t, 0x7E);
        if (wc >= 0) {
            void *list2 = 0;
            if (Field<signed char>(t, 0x7F) >= 0)
                list2 = Field<char *>(index, 0x30) + Field<signed char>(t, 0x7F) * 8;
            float fov = StreamCameraFov(Field<char *>(stream, 0x1C4));
            g_meshRenderer.RenderWater(fov, (CMeshGroupList *)(Field<char *>(index, 0x2C) + wc * 8),
                                       (CMeshGroupList *)list2);
        }
    }
    ResetBlurPassStates();
}

// ---- 0x1ADA40: the stream's environment-cube pass ----
// Called per cube face by 0x3FA20 (render/water.cpp). Culls the blocks against the face frustum, sets
// RS 0x43 (wrap) = 0x10101 and stage-0 address states 3/4 = 2, 5 = 1, then draws the second block row's
// light chains (0x1AD5E0, block at stream+0xC4) [0, +0x71) when gm+0x58, and the light-volume instances
// (gm+0x5A): per record of g_streamIndex (+0x38, 0x70 bytes) with flag 2, set up its volume and draw the
// instances of every visible row-2 block whose link offset is within 2 (CLightVolume::Setup 0x3A740,
// 0x3A840 / 0x3AAD0).
extern CLightVolume g_lightVolume;              // 0x00549E50
void __stdcall LightVolumeDrawInstances(CLightVolume *lv, char count, const float *m, char all);   // 0x3A840
void __stdcall LightVolumeDrawInstancesLit(char count, const float *m, CLightVolume *lv, char all); // 0x3AAD0 (count=AL, m=ECX, lv/all on the stack, ret 8)

static __forceinline void DrawInstanceBlock(char count, const float *m, bool all)
{
    if (!g_lightVolume.hasMatrix && *g_lightVolume.type != 9)
        LightVolumeDrawInstances(&g_lightVolume, count, m, all);
    else
        LightVolumeDrawInstancesLit(count, m, &g_lightVolume, all);
}

// A row-2 block of the stream (+0x10C): the instance count and the matrices of each light-volume type. Always read
// through the full expression: the game loads the block pointer and the count again for the call's arguments.
struct SInstanceBlock { char *counts; float **mats; };
struct SInstanceRow   { char pad[0x10C]; SInstanceBlock *blocks[17]; };
#define INST_BLOCK(k) (((SInstanceRow *)stream)->blocks[k])

// The instances of type `type` in the visible row-2 blocks within two sections of the current one, block 16 down to 0.
static __forceinline void DrawCubeBlocks(CWorldStream *stream, int type)
{
    for (int k = 16; k >= 0; k--) {
        int link = Field<signed char>(Field<char *>(stream, 0x1C4), 0x12A + k * 0xA9);
        int vis = Field<unsigned char>(stream, 0x58 + k * 2) & 3;
        if (link >= -2 && link <= 2 && vis && INST_BLOCK(k)->counts[type] != 0)
            DrawInstanceBlock(INST_BLOCK(k)->counts[type], INST_BLOCK(k)->mats[type], vis == 2);
    }
}

// FUNCTION: 0x001ada40 ?RenderStreamCube@@YGXPAVCWorldStream@@@Z (h13v 101 -> MATCH: the block and its count written as full member paths at each use (INST_BLOCK), 101 -> 20; `rotate` set before `spin`, the block pointer loaded and tested after the visibility test, 20 -> 0. History: 101 (esc379): stream in EBP and both outer loops now match; what is left is DrawCubeBlocks' inner loop: after the `counts[type] != 0` test the game reloads the block pointer and counts (`mov eax,[esi]` again; all four inner loops of 0x1ADD60 do the same), ours CSEs counts into EBX and spills the block-pointer induction variable (frame 0x18 vs 0x14, every slot 4 off); tried esc379: unsigned char test (101), `bool all` local first (101), `m` local (115), a forceinline helper taking blk/type/all with blk as a local or passed directly (101); earlier: open-coded 17-block loop vs forceinline DrawCubeBlocks)
void __stdcall RenderStreamCube(CWorldStream *stream)
{
    SStreamIndex *index = g_streamIndex;
    if (!Field<char>(stream, 0x44))
        return;
    WorldStream_CullBlocks(stream);
    Render_Begin();
    RwXbSetRenderState(0x43, 0x10101);
    RwXbSetStageState(0, 3, 2);
    RwXbSetStageState(0, 4, 2);
    RwXbSetStageState(0, 5, 1);
    if (Field<char>(&g_graphicsManager, 0x58)) {
        for (int j = 0; j < 17; j++) {
            int vis = Field<unsigned char>(stream, 0x58 + j * 2) & 3;
            if (!vis)
                continue;
            char *block = Field<char *>(stream, 0xC4 + j * 4);
            if (!block)
                continue;
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)(block + 0x50), 0x1C);
            for (int i = 0; i < Field<signed char>(Field<char *>(stream, 0x1C4), 0x71); i++)
                DrawLightChainB(stream, j, i, vis == 2);
        }
    }
    if (Field<char>(&g_graphicsManager, 0x5A)) {
        for (int i = 0; i < index->m_34; i++) {
#define CUBE_REC (Field<char *>(index, 0x38) + i * 0x70)   // re-read: the game reloads the table pointer each use
            bool rotate = false;
            float spin = 0.0f;
            if (Field<unsigned short>(CUBE_REC, 0x62) & 4) {
                rotate = true;
                spin = Field<float>(CUBE_REC, 0x6C);
            }
            if (Field<unsigned short>(CUBE_REC, 0x62) & 2) {
                g_lightVolume.Setup(CUBE_REC + 0x48, 0, *(const CLightBox *)CUBE_REC,
                                    (int *)(Field<char *>(index, 8) + Field<short>(CUBE_REC, 0x60) * 0x28),
                                    Field<float>(CUBE_REC, 0x64) * Field<float>(CUBE_REC, 0x64),
                                    Field<float>(CUBE_REC, 0x68) * Field<float>(CUBE_REC, 0x68) * 0.25f, spin, rotate);
                DrawCubeBlocks(stream, i);
            }
#undef CUBE_REC
        }
    }
    ResetBlurPassStates();
}

// ---- 0x1ADD60: the stream's second pass (decals) ----
// Light chains [t+0x73, t+0x71) of every visible block, walked from block 16 down to 0 (gm+0x57); then
// the instanced scenery (gm+0x59): per type of g_streamIndex (+0x38 records) set up its near mesh (and its far
// LOD when flags & 1) and draw the instances of every visible row-2 block (stream+0x10C): forward when the
// material has flag 0x10, else from block 16 down; then the crash props (gm+0x5B).
#define g_crashPropTable IN_OBJECT(g_world, 0x128c74, SCrashPropTable *)  // 0x00737674

// (h18v: takes the material number, not its byte offset: the game multiplies the 16-bit field itself, 0x1ADE96)
static __forceinline void DrawTypeBlocks(CWorldStream *stream, int type, SStreamIndex *index, short material)
{
    if (Field<unsigned char>(Field<char *>(index, 8) + material * 0x28, 0x24) & 0x10) {
        for (int k = 0; k < 17; k++) {
            int vis = Field<unsigned char>(stream, 0x58 + k * 2) & 3;
            if (vis && INST_BLOCK(k)->counts[type] != 0)
                DrawInstanceBlock(INST_BLOCK(k)->counts[type], INST_BLOCK(k)->mats[type], vis == 2);
        }
    } else {
        for (int k = 16; k >= 0; k--) {
            int vis = Field<unsigned char>(stream, 0x58 + k * 2) & 3;
            if (vis && INST_BLOCK(k)->counts[type] != 0)
                DrawInstanceBlock(INST_BLOCK(k)->counts[type], INST_BLOCK(k)->mats[type], vis == 2);
        }
    }
}

// h13v / h18v: full member paths in the block loops, the material index read first, one 16-bit material local.
// m9l (110 -> 0): two things. The mode's two equal arms on `index` (no instruction, no other behaviour: index has been read
// through before) count as one more use of `index` inside the loop, which gives it EDI, stream EBP and the counter EBX; the
// cast to int in both arms keeps the `movsx`. The first record address in a local of its own (`rec`), all others from the
// table again, gives [table + offset] instead of [offset + table] in the five accesses that are read once.
// FUNCTION: 0x001add60 ?RenderStreamDecals@@YGXPAVCWorldStream@@@Z (MATCH)
// Light chains, instanced scenery and crash props of the stream's second pass; see the notes above.
void __stdcall RenderStreamDecals(CWorldStream *stream)
{
    SStreamIndex *index = g_streamIndex;
    if (!Field<char>(stream, 0x44))
        return;
    Render_Begin();
    for (int j = 16; j >= 0; j--) {
        int vis = Field<unsigned char>(stream, 0x58 + j * 2) & 3;
        if (vis && Field<char>(&g_graphicsManager, 0x57)) {
            D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)(Field<char *>(stream, 0x7C + j * 4) + 0x50), 0x1C);
            for (int i = Field<signed char>(Field<char *>(stream, 0x1C4), 0x73);
                 i < Field<signed char>(Field<char *>(stream, 0x1C4), 0x71); i++)
                DrawLightChainA(stream, j, i, vis == 2);
        }
    }
    if (Field<char>(&g_graphicsManager, 0x59)) {
        for (int i = 0; i < index->m_34; i++) {
#define DECAL_REC (Field<char *>(index, 0x38) + i * 0x70)   // re-read: the game reloads the table pointer each use
            char *rec = DECAL_REC;
            short material = Field<short>(rec, 0x5C);
            bool rotate = false;
            float spin = 0.0f;
            if (Field<unsigned char>(DECAL_REC, 0x62) & 4) {
                rotate = true;
                spin = Field<float>(DECAL_REC, 0x6C);
            }
            // matching: equal arms, see the note above
            g_lightVolume.Setup(DECAL_REC + 0x20, (index ? (int)Field<signed char>(DECAL_REC, 0x62)
                                                         : (int)Field<signed char>(DECAL_REC, 0x62)) & 1,
                                *(const CLightBox *)DECAL_REC, (int *)(Field<char *>(index, 8) + material * 0x28),
                                Field<float>(DECAL_REC, 0x64) * Field<float>(DECAL_REC, 0x64),
                                Field<float>(DECAL_REC, 0x68) * Field<float>(DECAL_REC, 0x68), spin, rotate);
            DrawTypeBlocks(stream, i, index, material);
            if (Field<unsigned char>(DECAL_REC, 0x62) & 1) {
                material = Field<short>(DECAL_REC, 0x5E);
                g_lightVolume.Setup(DECAL_REC + 0x34, 2, *(const CLightBox *)DECAL_REC,
                                    (int *)(Field<char *>(index, 8) + material * 0x28),
                                    Field<float>(DECAL_REC, 0x64) * Field<float>(DECAL_REC, 0x64),
                                    Field<float>(DECAL_REC, 0x68) * Field<float>(DECAL_REC, 0x68), spin, rotate);
                DrawTypeBlocks(stream, i, index, material);
            }
#undef DECAL_REC
        }
    }
    if (Field<char>(&g_graphicsManager, 0x5B)) {
        char *blk = Field<char *>(stream, 0x1C8);
        signed char offs[17];
        for (int k = 0; k < 17; k++)
            offs[k] = Field<signed char>(blk, 0x12A + k * 0xA9);
        g_crashPropTable.Draw(17, Field<short>(blk, 4), offs);
    }
    ResetBlurPassStates();
}

// ---- 0x1AAF00 CB3World::RenderRaceCars ----
// Collects the race cars to draw for view `view` (the local player's own car is dropped while its
// flow cannot continue), drops cars in culled stream sections, preps each (PrepareTrafficView 0x314F0:
// frustum test + wheel flags), samples the stream light at each car, sorts by distance and draws them
// between the model-blur set-up and reset. mgr/player/view on the stack, ret 0xC.
// (Promoted from the MVP draft Mvp_RenderRaceCars.)
#include <stdlib.h>
#include "race/playerflow.h"
#include "render/radialblur.h"
#include "vehicle/vehiclesim.h"
extern char g_blurSlotTable[];                                      // 0x004D6C90
struct CModelDrawView;
void DrawModel(CModelDrawView *m);                                  // 0x18DE00 (vehiclemodel.cpp; m=ESI)
struct SCarDrawSort { char *car; float dist; };
struct SVec4Raw { int x, y, z, w; };   // dword-wise copy of the camera position (no SSE load)

// FUNCTION: 0x001aaf00 ?EntityMgr_RenderRaceCars@@YGXPAVCB3World@@HH@Z
// Draws the race cars for one view: picks the visible cars (the player's own car only while its flow can
// continue), drops the ones in hidden world sections or not in view, sorts them by distance to the camera,
// samples their section lighting and draws them with the model blur set up. The second loop tests the
// first loop's count and re-reads the field at the bottom (`n = count` in the increment: the game's shape).
void __stdcall EntityMgr_RenderRaceCars(CB3World *mgr, int player, int view)
{
    char *m = (char *)mgr;
    SCarDrawSort list[6];
    int n = Field<int>(m, 0x12B79C);
    for (int i = 0; i < n; i++) {
        char *car = Field<char *>(m, 0x12B7A8 + i * 4);
        if (Field<int>(car, 0x1920) != 0)
            list[i].car = car;
        else if (Field<int>(car, 0x27D0) != player)
            list[i].car = car;
        else
            list[i].car = g_playerFlows[player].CanContinue() ? car : 0;
    }
    for (int i = 0; i < n; n = Field<int>(m, 0x12B79C), i++) {
        char *car = list[i].car;
        if (!car)
            continue;
        CWorldStream *stream = (CWorldStream *)(m + view * 0x1CC + 0x12ADC8);
        Field<signed char>(car, 0x6A) = (signed char)WorldSectionAt(stream, (const CVec4 *)(car + 0x40));
        int section = Field<signed char>(list[i].car, 0x6A);
        if (!Field<char>(stream, 0x44))
            continue;
        if (section == -1) {
            list[i].car = 0;
            continue;
        }
        for (int j = 0; j < 0x11; j++) {
            if (Field<int>(stream, 0xC4 + j * 4) == Field<int>(stream, 0x17C + section * 4)) {
                if ((Field<unsigned char>(stream, 0x58 + j * 2) & 3) == 0)
                    list[i].car = 0;
                break;
            }
        }
    }
    for (int i = 0; i < Field<int>(m, 0x12B79C); i++) {
        char *car = list[i].car;
        if (!car)
            continue;
        PrepareTrafficView(car + 0x10, car + 0x90);
        car = list[i].car;
        if (!Field<char>(car, 0x6B) && !Field<char>(car, 0x10B2))
            list[i].car = 0;
    }
    __declspec(align(16)) SVec4Raw camRaw = Field<SVec4Raw>(Field<char *>(g_currentView, 0x68), 0x30);
    const CVec4 &camPos = *(const CVec4 *)&camRaw;
    n = Field<int>(m, 0x12B79C);
    for (int i = 0; i < n; i++) {
        char *car = list[i].car;
        if (car)
            list[i].dist = LengthSq(Vec4Sub(Field<CVec4>(car, 0x40), camPos));
        else
            list[i].dist = 0.0f;
    }
    qsort(list, n, 8, VehicleDistanceQSortCallback);
    for (int i = 0; i < Field<int>(m, 0x12B79C); i++) {
        char *car = list[i].car;
        if (!car)
            continue;
        char *vs = m + view * 0x1CC + 0x12ADC8;
        if (Field<char>(vs, 0x44) && Field<signed char>(car, 0x6A) >= 0) {
            CWorldStream *ls = &g_worldStreams[Field<int>(vs, 0x1C)];
            ls->SampleLight(Field<signed char>(car, 0x6A), (const CVec4 *)(car + 0x40), (SLight *)(car + 0x6C), 20.0f);
        }
    }
    SetupModelBlur((SModelBlurLights *)g_blurSlotTable);
    // matching: the draw loop counts in `view`'s slot (dead by now), as the game does; a fresh counter
    // swaps the ECX/ESI reloads after CanContinue (score 6)
    for (view = 0; view < Field<int>(m, 0x12B79C); view++)
        if (list[view].car)
            DrawModel((CModelDrawView *)list[view].car);
    ResetBlurDeviceState();
}

// Disabled until the callee conventions below are stood in: compiled for real, the harness's own
// EntityMgr_Prepare stand-in (EBX flag) is replaced and BeginFrame/BeginReplayFrame (0x1AE2A0/0x1AE2F0)
// then get the flag in EDI instead of EBX, because the callee stubs do not take `this` in ESI/EDI the
// way the originals do. Define B3_ENTITYMGR_PREPARE_BODY (and give the Prep_* stubs ESI/EDI inputs) to build it.
#ifdef B3_ENTITYMGR_PREPARE_BODY
// ---- EntityMgr_Prepare (0x1AE340): one view's frame ----
// Callees are named by address until they are decompiled (stand-ins in the harness).
extern struct CB3EffectsManager g_effectsManager;  // 0x005A9A00
#define g_corona IN_OBJECT(g_effectsManager, 0, char (*)[])  // 0x005A9A00 (CB3EffectsManager)
extern bool  g_viewHasWorld;                                // 0x004D61C4 (g_graphicsManager+0x54)
#define g_playersDrawn IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759
#define g_fe_4D537C IN_OBJECT(g_game, 0x2e1dc, int *)  // 0x004D537C (g_game+0x2E1DC)
#define g_flowFlagC46 IN_OBJECT(g_game, 0x295c6, unsigned char (*)[])  // 0x004D0766 (g_playerFlows[n]+0xC46, stride 0xC50)
extern bool  g_envFlag14C, g_envFlag13C;                    // 0x0060E18C / 0x0060E17C
extern int   g_envView;                                     // 0x0060E170 (g_environment+0x130)
extern char  g_hudBuf[];                                    // 0x0060E680
void __stdcall Prep_1AD7A0(void *stream);                                   // ret 4
void __stdcall Prep_3FA20(void *gm, void *a, int flag);                     // ret 0xC
void __stdcall Prep_40500(float f);                                         // this=ESI, ret 4
void __stdcall Prep_405F0(void *gm);                                        // SetViewTransforms
void __stdcall Prep_34CBF0(void *rt, void *ds);                             // D3D
void __stdcall Prep_34D530(void *p);                                        // D3D
void __stdcall Prep_34C8A0(void *res);                                      // D3DResource_Release
void __stdcall Prep_34C2E0(int a, int b, int flags, int c, float z, int d); // D3D Clear, ret 0x18
void __stdcall Prep_1A4710(void *p, int flag);
void __stdcall Prep_1AAF00(void *mgr, int a, int b);                        // RenderRaceCars
void __stdcall Prep_1ADD60(void *stream);
void __stdcall Prep_19A580(void *p, int flag);
void __stdcall Prep_17F7E0(void *corona, int flag);
void __stdcall Prep_17E100(void *tags);                                     // CRacerTags::Render
void __stdcall Prep_18EA50(void *p);                                        // this=EAX (flag), ret 4
void __stdcall Prep_18EE10(void *p);                                        // DrawHudCarTags
void __stdcall Prep_3DA90(void *view);                                      // this=EAX (gm), ret 4
bool Prep_459C0(int flag, void *view);                                      // flag=EAX, view=EDI
void Prep_461C0(void *view);                                                // view=EAX
void Prep_474D0();
void Prep_42AD0(void *view);                                                // view=EAX
void Prep_33740();
void Prep_1891F0();                                                         // this=EAX (g_environment)
void Prep_189040();                                                         // this=ESI
void Prep_188E10();
void Prep_189150();
void Prep_188EE0();
void Prep_17F670();                                                         // this=EDI (g_corona)
void Prep_17F6E0();                                                         // this=EAX (g_corona)
void __stdcall Prep_17F770(int flag);                                       // this=ESI (g_corona)
void __stdcall Prep_18BF70(int flag);                                       // this=ESI
void Prep_13FB0();                                                          // this=EDI (g_app)
void Prep_RestoreBackBuffer(void *gm);                                      // 0x402C0
void Prep_FeReleaseHandle(void *handle);                                    // 0x1D9280
void Prep_LinkStream(void *stream);                                         // 0x19D100, this=ESI
void Prep_RenderWater(int pass);                                            // 0x3D9E0, this=ESI, pass=EDI
void Prep_PushRenderTarget(int target);                                     // 0x3C810, this=EDI, ret 4
bool Prep_IsShowingReplay();                                                // 0x17310, this=EAX (g_game)
void Prep_DrawDebugBuffer(void *buf);                                       // 0x1ACD20, this=EAX

static __forceinline bool CallSessionSlot(void *obj, int slot)
{
    typedef bool (__fastcall *PFN)(void *, int);     // __thiscall: this=ECX
    return ((PFN)(*(void ***)obj)[slot])(obj, 0);
}

// (the annotated version of 0x1AE340 is the one further down, which calls the real functions; this older
// address-stand-in version is kept only as the harness experiment behind B3_ENTITYMGR_PREPARE_BODY)
void __stdcall EntityMgr_Prepare(CB3World *mgr, int flag)
{
    char *base = (char *)mgr;
    char *racer = base + flag * 0x27E0;
    char *view = base + flag * 0x1CC;
    char *stream = view + 0x12ADC8;

    Prep_LinkStream(stream);
    g_envView = flag;
    Prep_1891F0();
    Prep_3FA20(&g_graphicsManager, racer + 0x12B810, flag);
    Prep_RenderWater(flag + 1);
    Prep_PushRenderTarget(1);
    void *cam = *(void **)(stream + 0x1C4);
    float fov = cam ? *(float *)((char *)cam + 0x80) : 0.0f;
    Prep_40500(fov);
    Prep_189040();
    Prep_405F0(&g_graphicsManager);
    Prep_34CBF0(g_graphicsManager.m_savedRenderTarget, g_graphicsManager.m_savedDepthStencil);
    Prep_34D530(&g_graphicsManager.m_trailPS);
    Prep_34C8A0(g_graphicsManager.m_savedRenderTarget);
    Prep_34C8A0(g_graphicsManager.m_savedDepthStencil);
    g_graphicsManager.m_savedRenderTarget = 0;
    g_graphicsManager.m_savedDepthStencil = 0;
    int clearFlags = 3;
    if (g_feClearedFlag) {
        clearFlags = 0xF3;
        g_feClearedFlag = false;
    }
    Prep_34C2E0(0, 0, clearFlags, 0, 1.0f, 0);
    Prep_1AD7A0(stream);
    Prep_188E10();
    Prep_17F670();
    if (*(bool *)(view + 0x12AE0C))
        Prep_1A4710(base + 0x4DE0, flag);
    Prep_1AAF00(mgr, flag, flag);
    Prep_17F6E0();
    Prep_1ADD60(stream);
    Prep_19A580(g_hudBuf, flag);
    Prep_17F770(flag);
    Prep_17F7E0(g_corona, flag);
    Prep_18BF70(flag);
    EntityMgr_RenderStream(stream);
    if (g_playersDrawn) {
        for (int i = 0; i < g_netSession.m_numPlayers; i++)
            if (!g_netSession.m_players[i])
                break;
    }
    if (!*(bool *)(base + 0x144333) && g_viewHasWorld) {
        if (Prep_IsShowingReplay())
            Prep_17E100(base + 0x12B260);
        else
            Prep_18EA50(base + 0x126B50);
    }
    void *obj = *(void **)((char *)g_session + 0x1B8);
    if (obj && CallSessionSlot(obj, 47))
        Prep_18EE10(base + 0x126B50);
    if (flag < g_localCountA) {
        CLocalSlot *slot = &g_localSlotA + flag;
        if (slot)
            Prep_DrawDebugBuffer((char *)slot + 0x1590);
    }
    Prep_189150();
    Prep_13FB0();
    if (g_fe_4D537C == -1)
        RenderBloom(&g_graphicsManager, (const float *)((char *)g_currentView2 + 0x50), g_flowFlagC46[flag * 0xC50]);
    Prep_188EE0();
    if (g_envFlag14C && g_envFlag13C)
        Prep_33740();
    g_envView = -1;
    Prep_3DA90((char *)g_currentView2 + 0x50);
    void *blurView = (char *)g_currentView2 + 0x60;
    if (Prep_459C0(flag, blurView)) {
        CSnapSession *sess = g_session;
        if (sess && (void *)sess == (void *)&g_game.crashSetup2P) {
            if (Prep_IsShowingReplay()) {
                if (!CallSessionSlot(*(void **)((char *)g_session + 0x1B8), 41)) {
                    if ((void *)g_session == (void *)&g_tracker)
                        goto done;
                }
            }
            sess = g_session;
        }
        blurView = (char *)g_currentView2 + 0x60;
        if (g_feViewPasses && (void *)sess != (void *)&g_game.crashSetup2P) {
            Prep_461C0(blurView);
            Prep_474D0();
        }
    } else if (!*(bool *)(racer + 0x12D0CA) && (void *)g_session != (void *)&g_tracker) {
        Prep_42AD0(g_currentView2);
    }
done:
    Prep_FeReleaseHandle(*(void **)((char *)g_currentView + 0x58));
    g_currentView = 0;
    g_currentView2 = 0;
    Prep_RestoreBackBuffer(&g_graphicsManager);
}
#endif  // B3_ENTITYMGR_PREPARE_BODY

// ---- 0x1A9C50: the world/entity reset of CB3Game::Init (this on the stack, ret 4; `and esp,-16` frame) ----
// Real source from the disassembly (0x1A9C50-0x1AA0F5); harness stand-ins in harness/debug/entitymgr.world.cpp.
// Offsets are raw until the manager's layout is known.
#include "game/locks.h"
#include "world/trafficnet.h"
#include "world/worldenv.h"
#include "ai/aiavoidance.h"
#include "vehicle/vehiclemodel.h"
#include "physics/corona.h"
#include "render/flare.h"
#include "hud/hudwidget.h"
#include <math.h>

struct CVehicleBank;
void __stdcall Func_110280(CVehicleBank *bank);         // 0x00110280 (src/vehicle/surfaces.cpp)
void BuildEffectDome(int pass);                         // 0x00032020 (src/render/render_004.cpp)
extern CB3EffectsManager g_effectsManager;                                  // 0x005A9A00
extern D3DVertexBuffer *g_effectVB;                     // 0x004A1CF8
extern int   g_effectDrawArg;                           // 0x004A1CFC
extern int   g_effectDrawArg2;                          // 0x004A1D00
extern char  g_45BC18[];                                // 0x0045BC18 (placeholder)
extern char  g_45C698[];                                // 0x0045C698 (placeholder)
extern int   g_45D120;                                  // 0x0045D120 (placeholder)
extern int   g_45D124;                                  // 0x0045D124 (placeholder)
struct IEntReset { virtual void Reset() = 0; };         // the object at +0x12B260, slot 0

// FUNCTION: 0x001a9c50 ?Construct@CB3World@@QAEXXZ (h13v 203 -> 0: the harness links the real d3d8ltcg.lib (203 -> 81); `late`, `track` and `snap` are named sub-object pointers, which keeps their stores in source order; ResetAIDriver takes the car's index and ignores it, which keeps the loop counters the game counts up although nothing reads them (17 -> 0). Before:frame 0x24 vs ours 0x14 and zero-register homes: the game keeps two zero registers (ESI before the ResetAll call, EDI after it, the loop counters on the stack) where ours reuses ESI/EDI and keeps the counters in registers; ours also schedules the 0x12b258/0x12b25c zero stores before the 0x12b164/0x12b250 stores; the game inlines D3DDevice_CreateVertexBuffer2 (XMemAlloc at 0x1A9F98) where the harness stands it in as a call; tried: 1 compile only, written from the disassembly)
void CB3World::Construct()
{
    CONV_STACK_THIS();
    char *m = (char *)this;
    char *track = m + 0x12B790;             // the loaded track's id and the car counts
    Field<int>(track, 0x00) = 0;
    Field<int>(track, 0x04) = 0;
    Field<char>(track, 0x08) = 0;
    Field<char>(track, 0x09) = 0;
    Field<int>(track, 0x0C) = 0;
    Field<int>(track, 0x14) = 0;
    Field<char>(m, 0x12ADB0) = 0;
    Field<int>(m, 0x12ADB4) = 0;
    Field<int>(m, 0x12ADBC) = 0;
    Field<int>(m, 0x12ADB8) = 1;            // g_flowRecords[2] state (0x7397B8)
    ((CWorldStream *)(m + 0x12ADC8))->Reset();
    ((CWorldStream *)(m + 0x12AF94))->Reset();
    memset(m + 0x12B170, 0, 0x13 * 4);
    memset(m + 0x12B1BC, 0, 0x23 * 4);
    int *late = &Field<int>(m, 0x12B258);
    Field<char>(m, 0x12B164) = 1;
    Field<int>(m, 0x12B250) = 1;
    late[0] = 0;
    late[1] = 0;
    ((CB3TrafficSystem *)(m + 0x4DE0))->ResetAll();
    Field<float>(m, 0x3C864) = 0.25f;
    Field<float>(m, 0x3C868) = 0.6f;
    Field<float>(m, 0x3C86C) = 0.6f;
    Field<float>(m, 0x3C870) = 0.6f;
    Field<float>(m, 0x3C874) = 0.6f;
    Field<float>(m, 0x3C878) = 0.0833f;                 // .rdata 0x3B17C0
    Field<float>(m, 0x3C87C) = 1.0f;
    Field<char>(m, 0x3C860) = 0;
    Field<int>(m, 0x3C880) = 0;
    Field<char>(m, 0x3C2F4) = 0;
    Field<int>(m, 0x3C2F0) = 0;
    char *snap = m + 0x3C8E8;               // the snapshot buffer
    int lock = g_snapBufferLock.TryAcquire(g_localOwnerId);
    Field<int>(m, 0x3C900) = lock;
    int pad = g_snapBufferLock.pad;
    Field<int>(m, 0x3C8EC) = lock;
    Field<int>(m, 0x3C8F0) = lock;
    Field<int>(m, 0x3C8F4) = lock;
    Field<int>(snap, 0x00) = 0;
    Field<int>(snap, 0x10) = pad;
    Field<int>(snap, 0x14) = 0;
    Field<int>(m, 0x3C904) = 0;
    Field<int>(m, 0x3C908) = 0;
    Field<char>(m, 0x3C90C) = 0;
    Func_110280((CVehicleBank *)(m + 0x3C910));
    ((CB3GameData *)(m + 0x1265C0))->Reset();
    IEntReset *ent = (IEntReset *)(m + 0x12B260);
    Field<int>(m, 0x128C74) = 0;
    Field<int>(m, 0x128C78) = 0;
    Field<int>(m, 0x128C7C) = 0;
    Field<short>(m, 0x128C84) = 0;
    Field<char>(m, 0x128C86) = 0;
    Field<int>(m, 0x128C80) = 0;
    Field<int>(m, 0x128C8C) = 0;
    Field<int>(m, 0x128C88) = 0;
    ent->Reset();
    ((CFlowRecord *)(m + 0x128D10))->Setup();
    ((CFlowRecord *)(m + 0x129D60))->Setup();
    Field<int>(m, 0x12B7A8) = 0;
    Field<int>(m, 0x12B7AC) = 0;
    Field<int>(m, 0x12B7B0) = 0;
    Field<int>(m, 0x12B7B4) = 0;
    Field<int>(m, 0x12B7B8) = 0;
    Field<int>(m, 0x12B7BC) = 0;
    for (int i = 0; i < 0x40; i++)
        Field<int>(m, 0x2C + i * 8) = i;
    Field<int>(m, 0x12B7C0) = 1;
    Field<int>(m, 0x12B7C4) = 0;
    Field<int>(m, 0x12B7C8) = 0;
    Field<char>(m, 0x144333) = 0;
    Field<char>(m, 0x144332) = 0;
    Field<char>(m, 0x144380) = 0;
    Field<char>(m, 0x144381) = 0;
    for (int i = 0; i < 2; i++) {
        char *r = m + 0x12B7D0 + i * 0x27E0;
        Field<int>(r, 0x27D0) = i;
        ResetAIDriver((CB3AICar *)r, i);
        Field<int>(r, 0x1920) = 0;
        Field<char>(r, 0x27D9) = 0;
        Field<char *>(r, 0x1348) = r + 0x2480;
    }
    for (int i = 0; i < 5; i++) {
        char *a = m + 0x130790 + i * 0x2470;
        ResetAIDriver((CB3AICar *)a, i);
    }
    for (int i = 0; i < 5; i++) {
        char *d = m + 0x13BDC0 + i * 0x1AB0;
        ResetModelState((CB3AICar *)d);
        Field<int>(d, 0x1A9C) = i;
        Field<int>(d, 0x1920) = 2;
        Field<int>(d, 0x1A98) = 0;
    }
    Field<int>(m, 0x144334) = -1;
    Field<int>(m, 0x144338) = -1;
    Field<int>(m, 0x14433C) = -1;
    Field<int>(m, 0x144340) = -1;
    Field<int>(m, 0x144344) = -1;
    g_effectsManager.Construct();
    g_45D120 = 0x540;
    g_45D124 = 0;
    g_effectVB = D3DDevice_CreateVertexBuffer2(0x41C0);
    g_effectDrawArg = (int)g_45BC18;
    g_effectDrawArg2 = (int)g_45C698;
    BuildEffectDome(1);
    BuildEffectDome(0);
    g_effectTarget = D3DDevice_CreateSurface2(0x40, 0x20, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8);
    InitFlareQuad();
    CVec4 &dir = Field<CVec4>(&g_environment, 0x80);    // the sun direction, normalised in place
    dir.x = 1.0f;
    dir.y = 1.0f;
    dir.z = 1.0f;
    g_environment.m_130 = -1;
    Field<int>(&g_environment, 0x140) = 1;
    Field<int>(&g_environment, 0x148) = 0;
    dir.Normalise();
    Field<int>(m, 0x00) = 0;
    Field<int>(m, 0x04) = 0;
    Field<int>(m, 0x08) = 0;
    Field<int>(m, 0x0C) = 0;
    Field<int>(m, 0x10) = 0;
    Field<int>(m, 0x14) = g_frameCount;
    Field<int>(m, 0x18) = 1;
    Field<int>(m, 0x24) = 1;
    Field<char>(m, 0x28) = 0;
    Field<float>(m, 0x1C) = 0.0f;
    Field<float>(m, 0x20) = 0.0f;
    g_hudManager.Construct();
    Field<int>(m, 0x144384) = 1;
}
#ifdef B3_MVP
// The TU's .CRT$XCU entry (0x2CB2E0): `mov esi, &g_world; call 0x1A9930`. The original constructor
// (and 0x1A99F0, whose vector-constructor-iterator calls use the trivial ctor 0x1A9C40) only stores the
// vtables below. MVP: SEntityLayout's compiler vtables are not the game's, so the initialiser stores the
// original ones (the extern "C" vtbl_<hex> symbols resolve into the .rdata blob).
typedef const void *const VtblArray[];
extern "C" VtblArray vtbl_3B1108, vtbl_3B1120, vtbl_3B1138, vtbl_3B1160, vtbl_3B11A0, vtbl_3B11C8, vtbl_3B11EC, vtbl_3B1204, vtbl_3B122C, vtbl_3B1240;
static void SetVtables(char *base, int count, int stride, const void *const *vt)
{
    for (int i = 0; i < count; i++)
        *(const void *const **)(base + i * stride) = vt;
}
static struct SEntityMgrInit
{
    SEntityMgrInit()
    {
        char *m = (char *)&g_world;
        char *e = m + 0x3C910;
        SetVtables(e + 0x1CB80, 2, 0x4AD0, vtbl_3B1160);
        SetVtables(e + 0x26120, 5, 0x1580, vtbl_3B1240);
        SetVtables(e + 0x2CCA0, 5, 0x1560, vtbl_3B1138);
        SetVtables(e + 0x33780, 0x40, 0x2430, vtbl_3B11EC);
        SetVtables(e + 0xC4380, 0x20, 0x780, vtbl_3B1120);
        SetVtables(e + 0xD3380, 0x40, 0x4E0, vtbl_3B1108);
        SetVtables(m + 0x12B260, 1, 0, vtbl_3B122C);
        SetVtables(m + 0x12B7D0, 2, 0x27E0, vtbl_3B11A0);
        SetVtables(m + 0x130790, 5, 0x2470, vtbl_3B1204);
        SetVtables(m + 0x13BDC0, 5, 0x1AB0, vtbl_3B11C8);
    }
} s_entityMgrInit;
#endif  // B3_MVP
// ---- 0x1AA100: the world load/prepare step (CB3World::Prepare; mgr on the stack, ret 4) ----
// MVP draft from the disassembly (0x1AA100-0x1AA6A2). CB3Game::Update steps it every frame (state at
// +0x144384, set to 1 by 0x1A9C50) and runs the front end while it returns false. With no track id
// (+0x12B790) state 6 jumps straight to the finish (the front end's path).
#include "audio/audiogame.h"
#include "vehicle/raceresults.h"
#include "world/trackbloom.h"
#include "cg1/unicode.h"
struct SCrashTableInit;
struct SStreamCopy;
struct CTrafficWorldView;
bool __stdcall Func_10C5F0(SCrashTableInit *table);             // 0x0010C5F0
bool Func_18CBC0(SStreamCopy *self);                            // 0x0018CBC0 (self=EAX)
bool ResetEntityTable(CVehicleBank *bank);                      // 0x00110420 (bank=EBX; returns true)
void __stdcall UpdateTrafficSections(CTrafficWorldView *world, int a, int b);   // 0x001A28B0
bool __stdcall FxInit17EE00(CB3EffectsManager *fx);                     // 0x0017EE00
bool EntityMgr_LoadRaceFlow();                                  // 0x00167220 (not decompiled)
bool EntityMgr_ResetPlayerFlow(void *flow);                     // 0x001674B0 (flow=ESI; race_003.cpp; returns true)
void EntityMgr_ComputeBounds(CB3World *mgr);                  // 0x001AB1A0 (mgr=EAX; not decompiled)
#define g_audioGame40E120 IN_OBJECT(g_vehicleAudioMgr, 0, CAudioGame *)  // 0x0040E120
extern bool  g_feFlag_55927C;                                   // 0x0055927C
#define g_raceMode4D5370 IN_OBJECT(g_game, 0x2e1d0, void **)  // 0x004D5370 (g_game's current mode)
#define g_mode4D4290 IN_OBJECT(g_game, 0x2d0f0, char (*)[])  // 0x004D4290
#include "core/textbank.h"                                      // g_textBank 0x004D532C
#define g_racerNames4CFAD4 IN_OBJECT(g_game, 0x28934, short (*)[])  // 0x004CFAD4 (stride 0x24 bytes)
#define g_flow4CFB20 IN_OBJECT(g_game, 0x28980, char (*)[])  // 0x004CFB20 (player flows, stride 0xC50)
#define g_name57C398 IN_OBJECT(g_netSession, 0x9a18, char (*)[])  // 0x0057C398
extern char  g_name3B1268[];                                    // 0x003B1268
struct IFlowNotify { virtual void S0(); virtual void S1(); virtual void S2(); virtual void Notify(int a, int b) = 0; };
struct IViewPrepare { virtual bool Prepare() = 0; };
struct IEntResetB { virtual void S0(); virtual void Finish() = 0; };
struct IViewOwner { virtual void S0(); virtual void S1(); virtual const char *Name() = 0; };

static __forceinline void SetViewName(char *view, const char *utf8)
{
    Utf8ToUnicode(utf8, (UTF16 *)(view + 0x1984), 0x10);
}

struct SLoadCounter                     // CB3World +0x3C8E8 (placeholder names)
{
    int      m_0;
    unsigned m_4;                       // current
    unsigned m_8;                       // last
    unsigned m_C;                       // peak
    int      m_10[3];
    int      m_1C, m_20;
    char     m_24;
};

// FUNCTION: 0x001aa100 ?EntityMgr_LoadStep@@YG_NPAVCB3World@@@Z (h18v 6 -> MATCH)
// h15v: the player count and table are g_netSession's members (0x1AA1C0, 0x1AA1D2); as globals of their own they scored 103 in the
// whole-program link, where a store through a player pointer could not change the count. Now 6 there too.
// h13v 368 -> 6: the track test (0x12B790) written out at each use, not a bool local; Start(true) / Start(false) in
// two arms; the five -1 -> 0 fields one by one; SetViewName expanded; the peak and busy fields of the 0x3C8E8 counter
// through pointers. Left: the last-value store (0x3C8F0) one row early (41 orders tried) and address-only rows.
// Callee stand-ins: harness/debug/entitymgr.prepare.cpp. esc163: entry pushes now as the game's (all four before the
// g_feFlag test) with both alignment halves: CONV_ALIGN_NEED() here AND the aligned driver caller FrameStepAligned
// (game caller 0x165F0 is ALIGNED); either alone stays 377. EntityMgr_ComputeBounds is realign16, not W, so it does
// not make this NEED. The two 0x12B790 tests as one CgsID (64-bit) compare give the game's `mov [790]; or [794]`
// order: 377 -> 368.
bool __stdcall EntityMgr_LoadStep(CB3World *mgr)
{
    CONV_ALIGN_NEED();
    char *m = (char *)mgr;
    if (g_feFlag_55927C)
        return false;
    int &state = Field<int>(m, 0x144384);
    switch (state) {
    case 1: case 0x17: case 0x18:
        ((IFlowNotify *)g_flow4CFB20)->Notify(0xE, 0);
        ((IFlowNotify *)(g_flow4CFB20 + 0xC50))->Notify(0xE, 0);
        ((CRaceClock *)m)->Init();
        Field<int>(m, 0x12B7A0) = 0;
        state = 2;
    case 2:
        state = 3;
    case 3:
        if (!((CB3GameData *)(m + 0x1265C0))->Prepare())
            return false;
        state = 4;
    case 4:
        if (!g_audioGame40E120.Func_13EA20())
            return false;
        state = 5;
    case 5:
        for (int i = 0; i < g_netSession.m_numPlayers; i++)
            if (g_netSession.m_players[i])
                ((char *)g_netSession.m_players[i])[0x5D5] = 1;
        for (int i = Field<int>(m, 0x12B7A0); i < Field<int>(m, 0x12B79C); i++) {
            IViewPrepare *v = Field<IViewPrepare *>(m, 0x12B7A8 + Field<int>(m, 0x12B7A0) * 4);
            if (!v->Prepare())
                return false;
            Field<int>(m, 0x12B7A0)++;
        }
        state = 6;
    case 6:
        if (Field<CgsID>(m, 0x12B790) == 0) {
            if (g_raceMode4D5370 != (void *)g_mode4D4290) {
                char *a = m + 0x130790, *b = m + 0x132C00;
                Field<char *>(m, 0x12B7AC) = b;
                Field<char *>(m, 0x12B7A8) = a;
                a[0x19BC] = 0;
                Field<char *>(m, 0x12B7AC)[0x19BC] = 1;
            }
            goto finish;
        }
        ((CRaceResults *)(m + 0x126B50))->Init();
        if (Field<char>(m, 0x144380)) {
            Field<char>(m, 0x12DFA9) = 1;
            Field<char>(m, 0x130789) = 1;
        }
        state = 7;
    case 7:
        if (!g_environment.LoadStep())
            return false;
        state = 8;
    case 8: {
        int sum = 0;
        for (int i = 0; i < Field<int>(m, 0x12B760); i++) {
            char *e = m + 0x22C + i * 0x4C;
            char *src = Field<char *>(e, 0);
            Field<short>(e, 4) = (short)sum;
            Field<unsigned char>(e, 0x48) = 0;
            Field<unsigned char>(e, 0x49) = 0;
            Field<unsigned char>(e, 0x46) = 0xFF;
            Field<unsigned char>(e, 0x47) = (unsigned char)i;
            sum += Field<int>(src, 0x10);
        }
        state = 9;
    }
    case 9:
        if (!UpdateTrackBloom((CTrackBloom *)(m + 0x12ADB0)))
            return false;
        state = 0xA;
    case 0xA:
        state = 0xB;
    case 0xB:
        state = 0xC;
    case 0xC:
        if (!Func_10C5F0((SCrashTableInit *)(m + 0x3C2E8)))
            return false;
        state = 0xD;
    case 0xD:
        if (!((CB3TrafficSystem *)(m + 0x4DE0))->UpdateLoad())
            return false;
        state = 0xE;
    case 0xE:
        if (!EntityMgr_LoadRaceFlow())
            return false;
        state = 0xF;
    case 0xF:
        if (!((CStreamPool *)(m + 0x12B160))->Open(Field<CgsID>(m, 0x12B790)))
            return false;
        state = 0x10;
    case 0x10:
        if (g_numLocalRacers == 2) {
            if (!((CWorldStream *)(m + 0x12ADC8))->Start(true, 0))
                return false;
        } else {
            if (!((CWorldStream *)(m + 0x12ADC8))->Start(false, 0))
                return false;
        }
        state = 0x11;
    case 0x11:
        if (g_numLocalRacers == 2 && !((CWorldStream *)(m + 0x12AF94))->Start(true, 1))
            return false;
        Field<char>(m, 0x12B164) = 0;
        state = 0x12;
    case 0x12:
        if (!Func_18CBC0((SStreamCopy *)(m + 0x128C74)))
            return false;
        state = 0x13;
    default:
        break;
    }
finish:
    {
        SLoadCounter *c = (SLoadCounter *)(m + 0x3C8E8);
        unsigned *peak = &c->m_C;
        char flag = Field<char>(m, 0x144332);
        int *busy = &c->m_1C;
        *busy = 0;
        // h18v: the last value is stored in each arm; the game's one store sits between the compare and the branch
        if (c->m_4 > *peak) {
            c->m_8 = c->m_4;
            *peak = c->m_4;
        } else
            c->m_8 = c->m_4;
        if (!flag) {
            *peak = c->m_4;
            c->m_20 = 0;
        }
        c->m_24 = flag;
    }
    ((IEntResetB *)(m + 0x12B260))->Finish();
    Field<char>(m, 0x144333) = Field<char>(m, 0x144332);
    Field<int>(m, 0x12B78C) = 0;
    for (int i = 0; i < Field<int>(m, 0x12B79C); i++) {
        char *view = Field<char *>(m, 0x12B7A8 + i * 4);
        switch (Field<int>(view, 0x1920)) {
        case 0:
            if (g_fe_5A3759)
                SetViewName(view, g_name57C398);
            else
                EntityMgr_SetName((CB3World *)view, g_racerNames4CFAD4 + Field<int>(view, 0x27D0) * 0x12);
            break;
        case 1: {
            // text ids 0x2FC.. (the bank's string table at +0x0C, 0xBF0 bytes in)
            EntityMgr_SetName((CB3World *)view,
                              (const short *)g_textBank->strings[i - Field<int>(m, 0x12B7C0) + 0x2FC]);
            break;
        }
        case 2:
            SetViewName(view, Field<IViewOwner *>(view, 0x1A98)->Name());
            break;
        case 3:
            SetViewName(view, g_name3B1268);
            break;
        }
    }
    if (Field<CgsID>(m, 0x12B790) != 0) {           // a track is loaded
        ResetEntityTable((CVehicleBank *)(m + 0x3C910));
        g_hudManager.Setup();
    }
    for (int i = 0; i < g_netSession.m_numPlayers; i++)
        if (g_netSession.m_players[i])
            ((char *)g_netSession.m_players[i])[0x5D5] = 0;
    if (Field<CgsID>(m, 0x12B790) != 0) {
        int a = 0;
        if (Field<int>(m, 0x126B20))
            a = Field<int>(Field<char *>(m, 0x126B2C), 0x3EC);
        UpdateTrafficSections((CTrafficWorldView *)(m + 0x4DE0), (int)(m + 0x126948), a);
    }
    FxInit17EE00(&g_effectsManager);
    if (Field<int>(m, 0x144334) == -1)
        Field<int>(m, 0x144334) = 0;
    if (Field<int>(m, 0x144338) == -1)
        Field<int>(m, 0x144338) = 0;
    if (Field<int>(m, 0x14433C) == -1)
        Field<int>(m, 0x14433C) = 0;
    if (Field<int>(m, 0x144340) == -1)
        Field<int>(m, 0x144340) = 0;
    if (Field<int>(m, 0x144344) == -1)
        Field<int>(m, 0x144344) = 0;
    if (Field<CgsID>(m, 0x12B790) != 0)
        for (int i = 0; i < Field<int>(m, 0x12B7C0); i++)
            EntityMgr_ResetPlayerFlow(g_flow4CFB20 + i * 0xC50);
    Field<int>(m, 0x12B7A4) = 0;
    for (int i = 0; i < Field<int>(m, 0x12B79C); i++)
        if (Field<int>(Field<char *>(m, 0x12B7A8 + i * 4), 0x16C8))
            Field<int>(m, 0x12B7A4)++;
    EntityMgr_ComputeBounds(mgr);
    state = 0x17;
    return true;
}

// ---- 0x1AA990: CB3World::Release (mgr=EAX) ----
#include "world/worldenv.h"
#include "hud/hudwidget.h"
#include "audio/audiogame.h"
#include "world/trackbloom.h"
#define g_audioGame40E120 IN_OBJECT(g_vehicleAudioMgr, 0, CAudioGame *)  // 0x0040E120
#define g_flow4CFB20 IN_OBJECT(g_game, 0x28980, char (*)[])  // 0x004CFB20 (player flows, stride 0xC50)
#include "vehicle/surfaces.h"
#include "camera/cameratuning.h"
struct CPlayerFlow;
void CPlayerFlow_Stop(CPlayerFlow *f);                          // 0x00167AA0 (f=ESI; src/race/race_003.cpp)
void __stdcall TrafficReset_1A1E10(void *traffic);              // 0x001A1E10 (traffic on the stack; not decompiled)
extern int g_replayCameraBase;  // 0x0047A134
#define g_raceCamData47A134 IN_OBJECT(g_replayCameraBase, 0, char **)  // 0x0047A134 (src/race/race_003.cpp)
extern int   g_raceCamStep;                                     // 0x0047A12C
extern struct CLock g_raceCamLock;  // 0x003F9D14
#define g_lock3F9D14 IN_OBJECT(g_raceCamLock, 0, int *)  // 0x003F9D14 the race camera data lock
extern struct CLock g_lockOwner2;  // 0x003FA4D4
#define g_lock3FA4D4 IN_OBJECT(g_lockOwner2, 0, int *)  // 0x003FA4D4 (owner 2)
extern struct CLock g_lockOther;  // 0x003FA014
#define g_lock3FA014 IN_OBJECT(g_lockOther, 0, int *)  // 0x003FA014
extern int   g_5B93A4, g_5C74F4, g_5D5644, g_5E3794, g_5E38BC;  // 0x005B93A4.. (placeholders)
extern int   g_5E39AC, g_5E3A9C, g_5E3B8C, g_5E3C7C, g_5E3D6C;  // ..0x005E3D6C
struct IEntRelease { virtual void v0(); virtual void v1(); virtual void Release(); };   // the entities at +0x12B7A8, slot 2

// FUNCTION: 0x001aa990 EntityMgr_Release (CB3World::Release; mgr=EAX)
// Releases the world: stops the clock, releases the live entities and the environment; with a track loaded
// also the player flows, the race camera data, the track bloom, the streams, the entity pools and traffic,
// the lighting, the HUD and the game audio.
void EntityMgr_Release(CB3World *mgr)
{
    char *m = (char *)mgr;
    Field<int>(m, 0x144384) = 0x18;
    CRaceClock *clock = (CRaceClock *)m;
    if (clock->m_running) {
        clock->Update();
        clock->m_running = false;
    }
    for (int i = 0; i < Field<int>(m, 0x12B79C); i++)
        Field<IEntRelease *>(m, 0x12B7A8 + i * 4)->Release();
    for (int i = 0; i < 6; i++)
        Field<int>(m, 0x12B7A8 + i * 4) = 0;
    Field<int>(m, 0x12B79C) = 0;
    Field<int>(m, 0x12B7A4) = 0;
    ((CB3GameData *)(m + 0x1265C0))->Shutdown();
    if (!(Field<int>(m, 0x12B794) | Field<int>(m, 0x12B790)))
        return;
    for (int i = 0; i < Field<int>(m, 0x12B7C0); i++)
        CPlayerFlow_Stop((CPlayerFlow *)(g_flow4CFB20 + i * 0xC50));
    if (g_raceCamData47A134) {
        UnregisterCamTuning(g_raceCamData47A134 + 0x2C30);
        g_lock3F9D14 = 2;
        g_raceCamStep = 0;
        g_raceCamData47A134 = 0;
    }
    if (g_localOwnerId == 2)
        g_lock3FA4D4 = 2;
    else
        g_lock3FA014 = 2;
    Field<int>(m, 0x128C74) = 0;
    Field<int>(m, 0x128C78) = 0;
    Field<int>(m, 0x128C7C) = 0;
    Field<short>(m, 0x128C84) = 0;
    Field<char>(m, 0x128C86) = 0;
    Field<int>(m, 0x128C80) = 0;
    Field<int>(m, 0x128C8C) = 0;
    Field<int>(m, 0x128C88) = 0;
    ResetTrackBloom((CTrackBloom *)(m + 0x12ADB0));
    ((CWorldStream *)(m + 0x12ADC8))->Stop();
    ((CWorldStream *)(m + 0x12AF94))->Stop();
    ((CStreamPool *)(m + 0x12B160))->Close();
    Field<int>(m, 0x12B258) = 0;
    Field<int>(m, 0x12B25C) = 0;
    Field<int>(m, 0x12B790) = 0;
    Field<int>(m, 0x12B794) = 0;
    Field<char>(m, 0x12B798) = 0;
    Field<char>(m, 0x12B799) = 0;
    ReleasePools((CPoolTableView *)(m + 0x3C910));
    TrafficReset_1A1E10(m + 0x4DE0);
    for (int i = 0; i < Field<int>(m, 0x12B760); i++) {
        Field<char>(m, 0x274 + i * 0x4C) = 0;
        Field<char>(m, 0x275 + i * 0x4C) = 0;
        Field<unsigned char>(m, 0x272 + i * 0x4C) = 0xFF;
        Field<unsigned char>(m, 0x273 + i * 0x4C) = 0xFF;
        Field<short>(m, 0x230 + i * 0x4C) = 0;
    }
    g_environment.ResetLighting();
    g_5B93A4 = 0; g_5C74F4 = 0; g_5D5644 = 0; g_5E3794 = 0; g_5E38BC = 0;
    g_5E39AC = 0; g_5E3A9C = 0; g_5E3B8C = 0; g_5E3C7C = 0; g_5E3D6C = 0;
    g_hudManager.Shutdown();
    g_audioGame40E120.Release();
}

// ---- 0x1AB1A0: the world bounds (mgr=EAX) ----
// FUNCTION: 0x001ab1a0
// Bounds of the track's AI points: the highest index used by the 0x12B778 segments (16 bytes each, a list of
// ushort pairs at +0 and a count-1 at +0xC) bounds the points at +0x12B774 (16 bytes each). Min at +0x144360, max
// at +0x144370, centre at +0x144350.
void EntityMgr_ComputeBounds(CB3World *mgr)
{
    CONV_ALIGN16_OBJ();
    char *m = (char *)mgr;
#define BOUNDS_MIN Field<CVec4>(m, 0x144360)       // written out at each use, as the game reads them
#define BOUNDS_MAX Field<CVec4>(m, 0x144370)
    if (Field<int>(m, 0x12B778) > 0) {
        int top = 0;
        for (int k = 0; k < Field<int>(m, 0x12B778); k++) {
            char *seg = Field<char *>(m, 0x12B768) + k * 0x10;
            for (int n = 0; n < Field<unsigned short>(seg, 0xC) + 1; n++) {
                top = Field<unsigned short *>(seg, 0)[n * 2] > top ? Field<unsigned short *>(seg, 0)[n * 2] : top;
                top = Field<unsigned short *>(seg, 0)[n * 2 + 1] > top ? Field<unsigned short *>(seg, 0)[n * 2 + 1] : top;
            }
        }
        const CVec4 &first = Field<CVec4 *>(m, 0x12B774)[0];
        CVec4 *lo = &BOUNDS_MIN;
        CVec4 *hi = &BOUNDS_MAX;
        lo->v = first.v;
        hi->v = first.v;
        for (int i = 1; i <= top; i++) {            // the compiler unrolls this by four
            const CVec4 *p = &Field<CVec4 *>(m, 0x12B774)[i];
            if (p->x > BOUNDS_MAX.x)
                BOUNDS_MAX.x = p->x;
            if (p->y > BOUNDS_MAX.y)
                BOUNDS_MAX.y = p->y;
            if (p->z > BOUNDS_MAX.z)
                BOUNDS_MAX.z = p->z;
            if (p->x < BOUNDS_MIN.x)
                BOUNDS_MIN.x = p->x;
            if (p->y < BOUNDS_MIN.y)
                BOUNDS_MIN.y = p->y;
            if (p->z < BOUNDS_MIN.z)
                BOUNDS_MIN.z = p->z;
        }
    }
    float two = 2.0f;
    __m128 div = _mm_load_ps1(&two);
    Field<CVec4>(m, 0x144350).v = _mm_div_ps(_mm_add_ps(BOUNDS_MIN.v, BOUNDS_MAX.v), div);
#undef BOUNDS_MIN
#undef BOUNDS_MAX
}

// ---- 0x1AACB0: the race's entity list (mgr=EAX, numOpponents=ECX, numB=EDX, numA on the stack, ret 4) ----
#define g_racerInfo4CFAD0 IN_OBJECT(g_game, 0x28930, char (*)[])  // 0x004CFAD0 (stride 0x24; the racer names are at +4)

struct SRaceEntityList                 // CB3World +0x12B79C
{
    int   count;                        // +0x12B79C
    int   m_7a0;
    int   m_7a4;                        // +0x12B7A4
    char *list[6];                      // +0x12B7A8 the live entities (player cars, opponents, network cars)
    int   numA;                         // +0x12B7C0 player cars used
    int   numB;                         // +0x12B7C4 opponents used
    int   numNet;                       // +0x12B7C8 network cars used
};

// FUNCTION: 0x001aacb0
// Fills the live entity list: numA player cars (+0x12B7D0, stride 0x27E0) then numB opponents (+0x130790,
// stride 0x2470); in a network race one entry per session player (local car or a network car at +0x13BDC0).
void __stdcall EntityMgr_StartRace(CB3World *mgr, int numB, int numOpponents, int numA)
{
    char *m = (char *)mgr;
    SRaceEntityList &e = Field<SRaceEntityList>(m, 0x12B79C);
    e.numA = 0;
    e.numB = 0;
    e.numNet = 0;
    e.count = 0;
    e.m_7a4 = 0;
    if (numOpponents > 0) {
        e.count = g_netSession.m_numPlayers;
        for (int i = 0; i < e.count; i++) {
            if (g_netSession.m_players[i]) {
                e.list[i] = m + 0x13BDC0 + e.numNet * 0x1AB0;
                e.numNet++;
            } else {
                char *local = m + 0x12B7D0;
                e.list[i] = local;
                Field<char *>(local, 0x2470) = g_racerInfo4CFAD0;
            }
            e.list[i][0x19BC] = (char)i;
        }
        e.numA = numA;
    } else {
        while (e.count < numB + numA) {
            if (e.numA < numA) {
                e.list[e.count] = m + 0x12B7D0 + e.numA * 0x27E0;
                Field<char *>(e.list[e.count], 0x2470) = g_racerInfo4CFAD0 + e.numA * 0x24;
                e.numA++;
            } else if (e.numB < numB) {
                e.list[e.count] = m + 0x130790 + e.numB * 0x2470;
                e.numB++;
            }
            int slot = e.count;
            e.list[slot][0x19BC] = (char)slot;
            e.count++;
        }
    }
    for (int i = e.count; i < 6; i++)
        e.list[i] = 0;
}

// ---- 0x1AA720: the world's per-frame update (this on the stack, ret 4; called by CB3Game::UpdateCurrent); harness-visible since p561 (/FORCE:UNRESOLVED) ----
#include "world/texanim.h"
#include "physics/corona.h"
void TrafficUpdate_1A20F0(void *traffic);                       // 0x001A20F0 (traffic=EBX; not decompiled)
void __stdcall EntityBankUpdate_110AF0(void *bank, float dt);   // 0x00110AF0 (ret 8; not decompiled)
void __stdcall FxUpdate_1839E0(CB3EffectsManager *fx);                  // 0x001839E0 (fx=EBX and on the stack, ret 4; not decompiled)
void FxContactsAddAll();                                        // 0x0017AAC0 (src/fx/fx_001.cpp)
struct CRetireView;                                             // defined in vehicle/surfaces.cpp
void RetireFinishedSlots(CRetireView *bank);                    // 0x00111850 (bank=ESI; vehicle/surfaces.cpp)
struct IEntUpdate { virtual void v0(); virtual void Update(); };   // the entities at +0x12B7A8, slot 1

// Paused: keeps one player's pads' timestamps current (the game expands it once per player, AL = 0 then 1).
static __forceinline void EntityMgr_TouchPads(char player)
{
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, player);
    CPad **p = pads;
    for (int i = 0; i < kNumPads; i++, p++)
        if (*p)
            Field<float>(*p, 0x184) = g_timeNow;
}

// FUNCTION: 0x001aa720 ?Update@CB3World@@ (h13v 181 -> MATCH: `bool paused = a || b; if (paused) .. else ..` lays the paused block first, where `if (a || b)` and its inverse both lay it second; TouchPads expanded twice; the callee stand-ins have the game's conventions (entitymgr.updcallees.cpp), CEnvironment::Update this=EBX. History: p561 promoted draft from the disassembly; esc163: CONV_ALIGN_NEED() here + the aligned driver caller UpdateCurrentAligned (game caller 0x17060 pads) = the game's entry pushes (235 -> 224; either half alone 235); GetPads / CEnvironment::Update / CTexAnimator::Update stand-ins (harness/debug/entitymgr.update.cpp, were undefined externals) 224 -> 203; pointer-walk pad loop 183; 64-bit `!Field<__int64>(0x12B790)` test gives the game's `mov edx,[790]; or edx,[794]` (an int `a | b` loads 794 first in either order) 181. Left: this in EBX (game EBP) because the CEnvironment::Update stand-in takes ESI (game EBX: two live volatiles did not move it); the game unrolls the 2-player pad loop (AL = 0 then 1; an inline helper called twice gives that shape but scores 191) and lays the paused block first (an inverted `if` compiles the same); best score 181)
void CB3World::Update()
{
    CONV_STACK_THIS();
    CONV_ALIGN_NEED();
    char *m = (char *)this;
    bool paused = Field<char>(m, 0x144331) || Field<char>(m, 0x144330);
    if (paused) {
        // Keep the pads' timestamps current.
        EntityMgr_TouchPads(0);
        EntityMgr_TouchPads(1);
    } else {
        g_environment.Update(Field<float>(m, 0x1C));
        ((CTexAnimator *)0)->Update((CTexAnimOwner *)(m + 0x12ADB0));
    }
    if (!Field<CgsID>(m, 0x12B790))
        return;
    if (g_game.feLocalPlayer == -1)
        EntityMgr_Clock(this);
    if (Field<char>(m, 0x144331) || Field<char>(m, 0x144330))
        return;
    for (int i = 0; i < Field<int>(m, 0x12B79C); i++)
        Field<IEntUpdate *>(m, 0x12B7A8 + i * 4)->Update();
    UpdateRaceResults((CRaceResults *)(m + 0x126B50));
    TrafficUpdate_1A20F0(m + 0x4DE0);
    ((CB3GameData *)(m + 0x1265C0))->Update();
    EntityBankUpdate_110AF0(m + 0x3C910, Field<float>(m, 0x1C));
    g_effectsManager.EndUpdate();
    for (int i = 0; i < Field<int>(m, 0x12B79C); i++)
        Field<SFxCrashCarEx *>(m, 0x3C98C + i * 0x30)->UpdateEffects(&g_effectsManager);
    for (int i = 0; i < Field<int>(m, 0x12359C); i++)
        FxCrashUpdate(&g_effectsManager, Field<SFxCrashCar *>(m, 0x123490 + i * 4));
    FxUpdate_1839E0(&g_effectsManager);
    g_effectsManager.Func_17F360();
    ((CFlowRecord *)(m + 0x128D10))->Func_164FB0(Field<float>(m, 0x1C));
    ((CFlowRecord *)(m + 0x129D60))->Func_164FB0(Field<float>(m, 0x1C));
    FxContactsAddAll();
    RetireFinishedSlots((CRetireView *)(m + 0x3C910));
    EntityMgr_RetireLate(this);
}

// ---- 0x1AE340 EntityMgr_Prepare: one view's 3D frame (MVP draft, round 17) ----
// The B3_ENTITYMGR_PREPARE_BODY version above calls address-named stand-ins; this one calls the
// decompiled callees by their real names, so the MVP link reaches them with their LTCG conventions.
// Globals that are fields of src-defined objects are reached through the object (two-copies rule).
// Callees not decompiled yet keep address names (traps in the MVP link, skipped by xemurun).
#include "render/water.h"
#include "fx/racertags.h"
#include "vehicle/vehiclemodelset.h"
#include "app/appstate.h"
struct SBlurParams;
bool BlurSetup(int player, SBlurParams *p);                         // 0x459C0 (render_022.cpp)
void FlushFlareC();                                                  // 0x33740 (render_006.cpp)
void __stdcall DrawHudCarTags(void *arg);                           // 0x18EE10 (vehicle_012.cpp)
// ---- 0x1891F0: the sky-gradient texture for this view (MVP draft from the disassembly, mvp_loop18) ----
// this=EAX (g_environment). When the sky is on (+0x14C), renders into the effect target
// (PushEffectTarget 0x32810) a 64x32 2D picture from the sky texture g_sunTexA (0x45BC10): a
// time-of-day column, 13 bands whose v follows the sun's radial value from EnvDirToAngle(sun dir
// +0xB0+view*0x40), and a second column; then restores the saved target. As a trap, the target kept
// stale FE-image memory and the sky dome showed it magnified: the grey streaks of round 17.
#include "cg1/twod.h"
#include <math.h>
void PushEffectTarget();                                           // 0x00032810 (render_004.cpp)
void __stdcall EnvDirToAngle(float *angle, const float *dir, float *radial);   // 0x00189660 (environment.cpp)
extern int g_sunTexA;                                               // 0x0045BC10 (texture pointer)
extern D3DSurface *g_effectSavedTarget;                             // 0x004A1D08
extern D3DSurface *g_effectSavedDepth;                              // 0x004A1D0C
// mvploop62: the last band's v values are two file-scope floats after g_environment (set by XCU 0x2C7868 /
// 0x2C7888; 0x18950D / 0x189557 read them by absolute address), not env+0x180/+0x184: our CEnvironment is
// 0x150 bytes, so Field<float>(env, 0x180) read past it (tools/mvpsizecheck.py OVERRUN-OURS).
extern float g_envSkyBandVLo;                                       // 0x0060E1C0
extern float g_envSkyBandVHi;                                       // 0x0060E1C4
// (0x1891F0 is the real CEnvironment::PrepareView in world/environment.cpp; the MVP draft that stood here is gone.)
#include "render/water.h"                                                           // RenderEnvCube 0x0003FA20, RenderLobbyCube 0x0003FEE0
// ---- 0x1ADA40: the stream's environment-cube pass (MVP draft, mvp_loop26) ----
// Called per cube face by 0x3FA20 (render/water.cpp). Culls the blocks against the face frustum, sets
// RS 0x43 (wrap) = 0x10101 and stage-0 address states 3/4 = 2, 5 = 1, then draws the second block row's
// light chains (0x1AD5E0, block at stream+0xC4) [0, +0x71) when gm+0x58. Not drafted: the light-volume
// pass that follows (gm+0x5A: CLightVolume::Setup 0x3A740 and 0x3A840/0x3AAD0 per block).
#ifdef B3_MVP
extern "C" void __stdcall Mvp_RenderStreamCube_1ADA40(void *stream)
{
    RenderStreamCube((CWorldStream *)stream);   // the real 0x1ADA40 (above the B3_MVP section); callers in render/water.cpp keep this name
}
#endif  // B3_MVP
#include "world/trafficnet.h"                                      // RenderTraffic 0x001A4710 (src/world/trafficmodels.cpp)
// (0x1ADD60 is RenderStreamDecals, above the B3_MVP section.)
void __stdcall CoronaFxDraw(CB3EffectsManager *fx, int view);               // 0x0017F7E0 (render/render_006.cpp)
void __stdcall DrawResultTags(CRaceResults *results, int view);     // 0x0018EA50 (view=EAX; vehicle_012.cpp)
extern "C" void *g_rwXbStageTexture[4];                            // 0x0075DB70

// (esc230) The B3_MVP forwarders SetVSConstant4/1 that were here are gone: their callers (water.cpp,
// vehicle_006.cpp, environment.cpp, this file) call D3DDevice_SetVertexShaderConstant4/1 by name.

// (0x3DA90, the view composite, is CGraphicsManager::CompositeView in render/water.cpp since p517; the round-17
// draft and its B3_MVP_NO_QUARTER_COPY fallback are gone.)
static inline void Mvp_ViewComposite(char *view) { g_graphicsManager.CompositeView((const float *)view); }
void DrawScreenBlur(const float *p);                                // 0x000461C0 (params=EAX; render_023.cpp, real source)
void DrawScreenBlur2(const float *p);                               // 0x000474D0 (params=EDI; render_023.cpp, real source)

#include "score/scoreshadow.h"
#include "core/vec2.h"

// Prepare's frame is aligned (esp,-8) in the game; the call into the lit-stream subtree goes through a wrapper so its
// EBX parameters stay direct (esc44).
static __forceinline void PrepareDrawStreamLit(CWorldStream *stream)
{
    EntityMgr_RenderStreamLit(stream);
}

// The environment strips drawn after the scene. Prepare and EntityMgrSetLobbyCursor realign; a call written in an inline
// helper carries no aligned context (esc500), so DrawEffect's DrawEffectStrip 0x32580 keeps its EBX mode in the
// whole-program link (esc570; the direct call put it on the stack).
static __forceinline void EnvDrawEffect()
{
    g_environment.DrawEffect();
}

static __forceinline float StreamFov(CWorldStream *stream)
{
    void *cam = Field<void *>(stream, 0x1C4);
    if (!cam)
        return 0.0f;
    return Field<float>(cam, 0x80);
}

static __forceinline void PrepareReflect(CWorldStream *stream)
{
    g_graphicsManager.ReflectView(StreamFov(stream));
}

static __forceinline bool IsCrashSetup2P(CSnapSession *session)
{
    return session && (void *)session == (void *)&g_game.crashSetup2P;
}

// The world's per-view records as Prepare indexes them (m4p: indexed members at each use, see the note below).
struct SPrepareView  { char pad00[0x44]; bool drawTraffic; char pad45[0x1CC - 0x45]; };
struct SPrepareRacer { CVec4 pos; char pad10[0x27E0 - 0x10]; };
struct SPrepareWorld
{
    char          pad000000[0x12ADC8];
    SPrepareView  views[2];             // +0x12ADC8 (a CWorldStream each)
    char          pad12B160[0x12B810 - 0x12ADC8 - 2 * 0x1CC];
    SPrepareRacer racers[2];            // +0x12B810
};
typedef char CheckSize_SPrepareView[sizeof(SPrepareView) == 0x1CC ? 1 : -1];
typedef char CheckSize_SPrepareRacer[sizeof(SPrepareRacer) == 0x27E0 ? 1 : -1];

// m1l 68 -> 0: this function holds NO aligned object of its own. Its `and esp,-8` comes from its callees (an R7b provider),
// and only while the first caller LTCG visits does not align its stack: BeginFrame reached from CBootTask::Render
// 0x134D0 (`and esp,-16`, first by address), and after that from the realigning 0x1A6A0 / 0x1AD00 / 0x20B30. With the deleted
// CVec2 that stood in PrepareReflect, BeginFrame became aligned-entry for every caller order and passed that on to here.
// The driver calls BeginFrame in the same order.
// m4p 89 -> 68: the stream and the traffic flag as world->views[flag].. and the cube's position as world->racers[flag].pos at
// each use, `racer` as its own sum for the last test.
// h13v 233 -> 130: the view base as its own pointer, the mode calls as CB3GameMode virtuals, the blur tail as one negated
// condition (no goto), the callee stand-ins (entitymgr.prep.cpp) with the game's registers.
// FUNCTION: 0x001ae340 EntityMgr_Prepare (MATCH, m1l)
void __stdcall EntityMgr_Prepare(CB3World *mgr, int flag)
{
    char *base = (char *)mgr;
    SPrepareWorld *world = (SPrepareWorld *)mgr;
    char *racer = (char *)world + flag * 0x27E0;
    CWorldStream *stream = (CWorldStream *)&world->views[flag];
    char *gm = (char *)&g_graphicsManager;

    stream->Link();
    g_environment.m_130 = flag;
    g_environment.PrepareView();
    // 0x3FA20 renders the six faces of the environment cube map from racer+0x12B810 when 0x73A190/94
    // are set, and always ends by restoring the back buffer (MVP draft in render/water.cpp, round 26:
    // with only the restore the cube stayed black and the player car body read near-black).
    RenderEnvCube(&g_graphicsManager, &world->racers[flag].pos, flag);
    g_graphicsManager.RenderWater(flag + 1);
    g_graphicsManager.PushRenderTarget(1);
    PrepareReflect(stream);
    g_environment.DrawEffectsAndFlare();
    SetViewTransforms((SWaterView *)&g_graphicsManager);
    D3DDevice_SetRenderTarget(g_graphicsManager.m_savedRenderTarget, g_graphicsManager.m_savedDepthStencil);
    D3DDevice_SetViewport((D3DVIEWPORT8 *)(gm + 0x600));
    D3DResource_Release((D3DResource *)g_graphicsManager.m_savedRenderTarget);
    D3DResource_Release((D3DResource *)g_graphicsManager.m_savedDepthStencil);
    g_graphicsManager.m_savedRenderTarget = 0;
    g_graphicsManager.m_savedDepthStencil = 0;
    DWORD clearFlags = 3;
    if (g_feClearedFlag) {
        clearFlags = 0xF3;
        g_feClearedFlag = false;
    }
    D3DDevice_Clear(0, 0, clearFlags, 0, 1.0f, 0);
    PrepareDrawStreamLit(stream);
    EnvDrawEffect();
    g_effectsManager.ResetAnchor();
    if (world->views[flag].drawTraffic)
        RenderTraffic((CB3TrafficSystem *)(base + 0x4DE0), flag);
    EntityMgr_RenderRaceCars(mgr, flag, flag);
    g_effectsManager.ClearLists();
    RenderStreamDecals((CWorldStream *)stream);
    DrawBlobShadows((CScoreShadowView *)((char *)&g_environment + 0x640), flag);
    CB3EffectsManager *fx = &g_effectsManager;
    fx->Render(flag);
    CoronaFxDraw(fx, flag);
    ((CVehicleModelSet *)(base + 0x1265C0))->UpdateLights(flag);
    EntityMgr_RenderStream(stream);
    if (g_fe_5A3759) {
        // 0x1AE4E5: walks g_netSession's player slots up to the first empty one; nothing reads the result (the original keeps the loop)
        int n = g_netSession.m_numPlayers;
        int i = 0;
        if (n > 0) {
            do {
                if (!g_netSession.m_players[i])
                    break;
                i++;
            } while (i < n);
        }
    }
    if (!Field<bool>(base, 0x144333) && Field<bool>(gm, 0x54)) {
        if (g_game.IsShowingReplay())
            ((CRacerTags *)(base + 0x12B260))->Render();
        else
            DrawResultTags((CRaceResults *)(base + 0x126B50), flag);
    }
    CB3GameMode *mode = Field<CB3GameMode *>(g_session, 0x1B8);
    if (mode && mode->V47())
        DrawHudCarTags(base + 0x126B50);
    if (flag < g_localCountA) {
        CLocalSlot *slot = &g_localSlotA + flag;
        if (slot)
            EntityMgr_DrawDebugBuffer((CB3World *)((char *)slot + 0x1590));
    }
    g_environment.SpawnSunFlare();
    g_app.DrawDebug();
    if (Field<int>(&g_game, 0x2E1DC) == -1)
        RenderBloom(&g_graphicsManager, (const float *)((char *)g_currentView2 + 0x50),
                    Field<unsigned char>(&g_game, 0x295C6 + flag * 0xC50));
    g_environment.SpawnFlareA();
    // FlushFlareC (0x33740, the sun-flare quads). Round 17 left it out (its first call jumped into data
    // from RwXbDrawWithState -> RwXbFlushRenderStates). Round 48: on in every MVP link (fixed ghost-loop
    // ids/UV rows in round 45 and its colour conversion in round 48; 150+ s of race without a fault).
    if (Field<bool>(&g_environment, 0x14C) && Field<bool>(&g_environment, 0x13C))
        FlushFlareC();
    g_environment.m_130 = -1;
    g_graphicsManager.CompositeView((const float *)((char *)g_currentView2 + 0x50));
    if (BlurSetup(flag, (SBlurParams *)((char *)g_currentView2 + 0x60))) {
        // 0x1AE629-0x1AE698: while a 2P crash setup is current and a replay is showing with session slot 41
        // false, the original can skip the blur passes (its g_tracker compare there is a compiler artifact).
        if (!(IsCrashSetup2P(g_session) && g_game.IsShowingReplay() && !Field<CB3GameMode *>(g_session, 0x1B8)->V41() &&
              (void *)g_session == (void *)&g_tracker)) {
            const float *blur = (const float *)((char *)g_currentView2 + 0x60);
            if (g_feViewPasses && (void *)g_session != (void *)&g_game.crashSetup2P) {
                DrawScreenBlur(blur);
                DrawScreenBlur2(blur);
            }
        }
    } else if (!Field<bool>(racer, 0x12D0CA) && (void *)g_session != (void *)&g_tracker) {
        FeViewDrawPasses((CFeViewRecord *)g_currentView2);
    }
    RwCameraEndUpdate(Field<RwCamera *>(g_currentView, 0x58));
    g_currentView = 0;
    g_currentView2 = 0;
    RestoreBackBuffer(&g_graphicsManager);
}

// ---- 0x1AE6F0 the lobby / car-select 3D pass (MVP draft from the disassembly, mvp_loop84) ----
// Called every frame by FeLoaderSlot3 (0x14D20) while the car-pick screens are up (g_feCurrentScreen is
// g_screenMgr.m_s02B8 / m_s1078 / m_s37D0 / a flagged m_s0D88). It is EntityMgr_Prepare for view 0 with no world
// stream: the environment cube map from the lobby car (0x3FEE0), the garage scene (g_meshRenderer's mesh lists,
// 0x1AD350 modes 0/1/2), and the selected car (entity `cursor`, -1 for none) drawn twice: first mirrored in y with
// the reflection light set (the reflective floor), then upright with the main set, around SetupModelBlur. Ends
// with the same bloom/composite tail as Prepare. While this was a trap (round 83), the car-pick screen showed
// uninitialised noise where the garage is and no centre car. The light constants are the original's .rdata floats
// 0x3B1900.. (hex bits below).
static __forceinline void SetLobbyLight(char *car, bool mirror)
{
    float *l = (float *)(car + 0x6C);
    if (mirror) {
        l[0] = 0.3125f;       l[1] = -0.247825757f; l[2] = -0.0931382477f;
        l[3] = 0.150000006f;  l[4] = 0.146874994f;  l[5] = 0.0851906464f;
        l[6] = -0.0785328001f; l[7] = 0.118749999f; l[8] = 0.065624997f;
    } else {
        l[0] = 0.3125f;       l[1] = 0.247825757f;  l[2] = -0.0931382477f;
        l[3] = 0.150000006f;  l[4] = 0.146874994f;  l[5] = -0.0851906464f;
        l[6] = -0.0785328001f; l[7] = -0.118749999f; l[8] = 0.065624997f;
    }
}

// CGraphicsManager::RenderWater(1) 0x3D9E0 and its BeginView(1) 0x2F330, which the game expands in 0x1AE6F0 (0x1AE73C-
// 0x1AE7B0): the first view's camera pair, the render target's size, a zero origin, then the view block.
static __forceinline void RefreshLobbyViewBlock(CGraphicsManager *gm, char *target)
{
    *(int *)((char *)gm + 0x998) = *(int *)(target + 0x78);
    *(int *)((char *)gm + 0x99C) = *(int *)(target + 0x7C);
    UpdateViewBlock(gm, (char *)gm + 0x500);
}
static __forceinline void BeginLobbyView(CGraphicsManager *gm)
{
    char *self = (char *)gm;
    g_currentView = (CViewCamera *)(self + 0x90);
    g_currentView2 = self + 0x1D0;
    RwCameraBeginUpdate(*(RwCamera **)(self + 0xE8));
    char *target = (char *)g_currentView;
    float w = *(float *)(*(char **)(target + 0x58) + 0x68);
    *(float *)(self + 0x9A0) = w;
    float h = *(float *)(*(char **)(target + 0x58) + 0x6C);
    *(float *)(self + 0x9A4) = h;
    *(int *)(self + 0x990) = 0;
    *(int *)(self + 0x994) = 0;
    RefreshLobbyViewBlock(gm, target);
}
static __forceinline void FlipLobbyCar(char *car)
{
    Field<float>(car, 0x44) = 0.0f - Field<float>(car, 0x44);
    Field<float>(car, 0x24) = 0.0f - Field<float>(car, 0x24);
}
struct SBlurTune;
extern SBlurTune g_blurTune;                                        // 0x004D6FE0 (+0x25 a flag; render/radialblur.cpp)
// This aligned caller calls RenderBloom 0x3E520 through a helper without an aligned object, so that the
// D3DDevice_SetRenderTargetFast 0x34CEF0 below it keeps its EBX parameter in the whole-program link (esc568).
static __forceinline void LobbyBloom(CGraphicsManager *gm, const float *view, unsigned char noTrail)
{
    RenderBloom(gm, view, noTrail);
}

// FUNCTION: 0x001ae6f0 (h18v 400 -> MATCH: the first view's RenderWater expanded in line (BeginLobbyView), the car read
// from the world again in each arm, the light sets and the flip as inline helpers, the world's own mesh renderer, one view
// pointer for the reflection calls; the last 4 were two undefined driver globals sharing an address)
void __stdcall EntityMgrSetLobbyCursor(CB3World *mgr, int cursor)
{
    CONV_STACK_ASM(mgr);    // esc693: the game pushes both (ret 8); the whole-program link took mgr in ECX (0x14D20)
    char *base = (char *)mgr;
    char *gm = (char *)&g_graphicsManager;

    g_environment.m_130 = 0;
    g_environment.PrepareView();
    if (cursor >= 0)
        RenderLobbyCube(&g_graphicsManager, &Field<CVec4>(Field<char *>(base, 0x12B7A8 + cursor * 4), 0x40));
    else {
        CVec4 zero;
        zero.v = _mm_setzero_ps();
        RenderLobbyCube(&g_graphicsManager, &zero);
    }
    BeginLobbyView(&g_graphicsManager);
    CGraphicsManager *view = &g_graphicsManager;
    view->PushRenderTarget(1);
    view->ReflectView(0.0f);
    g_environment.DrawEffectsAndFlare();
    SetViewTransforms((SWaterView *)view);
    D3DDevice_SetRenderTarget(g_graphicsManager.m_savedRenderTarget, g_graphicsManager.m_savedDepthStencil);
    D3DDevice_SetViewport((D3DVIEWPORT8 *)(gm + 0x600));
    D3DResource_Release((D3DResource *)g_graphicsManager.m_savedRenderTarget);
    D3DResource_Release((D3DResource *)g_graphicsManager.m_savedDepthStencil);
    g_graphicsManager.m_savedRenderTarget = 0;
    g_graphicsManager.m_savedDepthStencil = 0;
    DWORD clearFlags = 3;
    if (g_feClearedFlag) {
        clearFlags = 0xF3;
        g_feClearedFlag = false;
    }
    D3DDevice_Clear(0, 0, clearFlags, 0, 1.0f, 0);
    // the world's own mesh renderer (+0x12ADB0), i.e. g_meshRenderer 0x7397B0
    EntityMgr_DrawMeshLists((CMeshRenderer *)(base + 0x12ADB0), 0);
    EnvDrawEffect();
    g_effectsManager.ResetAnchor();
    SetupModelBlur((SModelBlurLights *)g_blurSlotTable);
    if (cursor >= 0) {
        char *car = Field<char *>(base, 0x12B7A8 + cursor * 4);
        SetLobbyLight(car, true);
        Field<char>(car, 0x6B) = 1;
        FlipLobbyCar(car);
        *((unsigned char *)&g_blurTune + 0x25) = 1;
        DrawModel((CModelDrawView *)car);
        *((unsigned char *)&g_blurTune + 0x25) = 0;
        SetLobbyLight(car, false);
        FlipLobbyCar(car);
        DrawModel((CModelDrawView *)car);
    }
    ResetBlurDeviceState();
    g_effectsManager.ClearLists();
    EntityMgr_DrawMeshLists((CMeshRenderer *)(base + 0x12ADB0), 1);
    EntityMgr_DrawMeshLists((CMeshRenderer *)(base + 0x12ADB0), 2);
    if (cursor >= 0)
        SetupScoreShadow((CScoreShadowView *)((char *)&g_environment + 0x640), cursor);
    g_environment.SpawnSunFlare();
    if (Field<int>(&g_game, 0x2E1DC) == -1)
        LobbyBloom(&g_graphicsManager, (const float *)((char *)g_currentView2 + 0x50),
                   Field<unsigned char>(&g_game, 0x295C6));
    g_environment.SpawnFlareA();
    if (Field<bool>(&g_environment, 0x14C) && Field<bool>(&g_environment, 0x13C))
        FlushFlareC();
    g_environment.m_130 = -1;
    Mvp_ViewComposite((char *)g_currentView2 + 0x50);
    RwCameraEndUpdate(Field<RwCamera *>(g_currentView, 0x58));
    g_currentView = 0;
    g_currentView2 = 0;
    RestoreBackBuffer(&g_graphicsManager);
}

#ifdef B3_WHOLE_PROGRAM
#include "audio/musicstream.h"

// Link-only (g9, docs/research/batches/g9.md): this function is NOT in the image; nothing references it and
// /OPT:REF drops it. It stands for an unreferenced function of the original that we cannot recover. LTCG walks
// every function in reverse link order, unreferenced ones included, and the member of a call cycle the walk
// enters first keeps its declared convention. CMusicStream::Stop 0x155C00 <-> Update 0x155900 is the game's only
// call cycle; the game pins Update (this=ECX) and customises Stop (this=ESI), so its walk entered through
// Update. Every function of the image from CB3World::Release 0x1AA990 (the last one in link order that reaches
// the cycle) down enters through Stop, so the first walker was a function later in link order than
// CB3World::Release that is not in the image. Whole-program link only: the harness contexts do not need it.
void LinkOnly_MusicStreamUpdate(CMusicStream *stream)
{
    stream->Update();
}
#endif

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_k3A5FF0 = 1800.0f;                  // 0x003A5FF0
extern const float g_k3A5FF4 = 2400.0f;                  // 0x003A5FF4
CLock g_raceCamLock;                                     // 0x003F9D14
CLock g_snapBufferLock;                                  // 0x003F9D24
CLock g_lockOther;                                       // 0x003FA014
char g_45BC18[2688];                                     // 0x0045BC18
char g_45C698[2688];                                     // 0x0045C698
int g_45D120;                                            // 0x0045D120
int g_45D124;                                            // 0x0045D124
int g_cullTotals[2][6];                                  // 0x00479530
D3DVertexBuffer *g_effectVB;                             // 0x004A1CF8
int g_effectDrawArg;                                     // 0x004A1CFC
int g_effectDrawArg2;                                    // 0x004A1D00
D3DSurface *g_effectTarget;                              // 0x004A1D04
CB3World g_world;                                        // 0x0060EA00
#define g_netWorldMin IN_OBJECT(g_world, 0x144360, CVec4 *)  // 0x00752D60
#define g_netWorldMax IN_OBJECT(g_world, 0x144370, CVec4 *)  // 0x00752D70
#define g_752D81 IN_OBJECT(g_world, 0x144381, bool *)  // 0x00752D81
// ==== end of data ====
