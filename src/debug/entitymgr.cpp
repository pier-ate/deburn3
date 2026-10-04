// The entity manager at 0x0060EA00 (config/tu_split.csv tu 517, 0x1A98C0-0x1AEAA0): debug / tweak
// overlays. Xbox build only. The manager is a huge object whose layout is unknown; members are
// reached through Field<T>(this, offset) until it is understood. Names are placeholders.
#include <string.h>
#include <xtl.h>
#include "debug/entitymgr.h"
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
void __stdcall EntityMgr_Prepare(CEntityMgr *mgr, int flag);   // 0x1AE340 (mgr on the stack, ret 4, flag=EBX)
void Render_Begin();                                            // 0x38D10
void Render_End();                                              // 0x39140 (tail-called)
extern CMeshRenderer g_meshRenderer;                            // 0x007397B0 (g_flowRecords[2])
extern int g_numLocalRacers;                                    // 0x0073A1C0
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
// the classes are C_vt_003B122C, C_vt_003B11A0, C_vt_003B1204 and C_vt_003B11C8).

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
void EntityMgr_SetName(CEntityMgr *mgr, const short *src)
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

// FUNCTION: 0x001ae2f0 ?BeginReplayFrame@CEntityMgr@@QAEXXZ
void CEntityMgr::BeginReplayFrame()
{
    EntityMgr_Prepare(this, false);
    EntityMgr_Prepare(this, true);
    for (int i = 0; i < Field<int>(this, kMgrNumViews); i++)
        (&Field<char *>(this, kMgrViews))[i][0x18F8] = true;
}

// FUNCTION: 0x001ae2a0 ?BeginFrame@CEntityMgr@@QAEXXZ (NONMATCHING flag built with setne/movzx and the loop store hoisted to a register, original branches (xor/mov ebx) and stores imm 1; tried: bool/int/uchar flag, ternary, if/else, bool local, !=0)
void CEntityMgr::BeginFrame()
{
    int flag;
    if (Field<int>(&g_graphicsManager, 0x50))
        flag = 1;
    else
        flag = 0;
    EntityMgr_Prepare(this, flag);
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

// FUNCTION: 0x001aa920
void EntityMgr_Clock(CEntityMgr *mgr)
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
void EntityMgr_RetireLate(CEntityMgr *mgr)
{
    float limit = 1800.0f;
    if (g_fe_5A3759)
        limit = 2400.0f;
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
        && !g_752D33
        && (!g_race.IsShowingReplay()
            || !Field<ISessionObj *>(g_session, 0x1B8)->Slot41())) {
        Render_Begin();
        CMeshGroupList *list = (CMeshGroupList *)(Field<char *>(index, 0x28) + Field<signed char>(Field<void *>(task, 0x1C8), 0x7D) * 8);
        g_meshRenderer.RenderList(list);
        Render_End();
    }
}

// FUNCTION: 0x001aae30
void __stdcall EntityMgr_SetTrack(CEntityMgr *mgr, CgsID track)
{
    Field<CgsID>(mgr, 0x12B790) = track;
    if (track != 0) {
        char name[16];
        CgsIDToString(track, name);
        Field<bool>(mgr, 0x12B799) = name[3] == 'M';
        Field<bool>(mgr, 0x12B798) = g_trackList.IsEnabled(track);
        bool v;
        if (g_trackList.Find(track) < 0)
            v = true;
        else
            v = g_trackList.enabled[g_trackList.Find(track) + 0x80] != 0;
        Field<bool>(mgr, 0x12B79A) = v;
    }
}

// FUNCTION: 0x001a9930 ??0SEntityLayout@@QAE@XZ (NONMATCHING vptr stores: original stores imm per element, ours CSEs the B vtable into eax and unrolls the C/D array chains differently; tried: placement new (null checks), member layout struct with arrays, b0/b1 members)
SEntityLayout::SEntityLayout()
{
}

// ---- light-volume / debug-draw helpers (0x1AABD0-0x1AD797; placeholder names) ----
extern D3DSurface *g_effectTarget;              // 0x004A1D04 (render/render_004.cpp)
extern D3DSurface *g_effectSavedTarget;         // 0x004A1D08
extern unsigned char g_unk4A1D2B;               // 0x004A1D2B
extern int g_unk3F9D24;                         // 0x003F9D24
extern int g_cullTotals[2][6];                  // 0x00479530 / 0x00479548 (interleaved zeroing)
extern CLightVolume g_lightVolume;              // 0x00549E50

// RenderWare/XDK helpers outside LTCG (cdecl).
int  FrustumTest(void *frustum, const void *corners);       // 0x1B23F0 the frustum at g_graphicsManager+0x680 vs 8 corners
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x1D7D50
extern "C" void LightDraw(int a, int b, int c);             // 0x1D7D10
void SetVSConstant4(int reg, const void *data);             // 0x34F8F0 (reg=ECX, data=EDX)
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

// FUNCTION: 0x001acd20
// Draws the buffered debug triangles (count at +0x24C4, vertices at +0x1500) when enabled (+0x24D8).
void EntityMgr_DrawDebugBuffer(CEntityMgr *mgr)
{
    if (Field<bool>(mgr, 0x24D8) && Field<int>(mgr, 0x24C4) > 0) {
        BeginDebugDraw();
        BindShadowTexture(0);
        SetBlendMode(0);
        g_unk4A1D2B = 0;
        RwXbSetRenderState(0x93, 0);
        RwXbSetRenderState(0x40, 0);
        int n = Field<int>(mgr, 0x24C4);
        SetVSConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
        RwXbDrawWithState(5, n, (int)((char *)mgr + 0x1500), 0x20);
        ResetAlphaBlend();
    }
}

// FUNCTION: 0x001aabd0
// Resets the debug counters and the effect render targets (this=ESI).
void EntityMgr_ResetEffects(CEntityMgr *mgr)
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
    if (g_effectTarget)
        D3DResource_Release((D3DResource *)g_effectTarget);
    if (g_effectSavedTarget)
        D3DResource_Release((D3DResource *)g_effectSavedTarget);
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

// Disabled until the callee conventions below are stood in: compiled for real, the harness's own
// EntityMgr_Prepare stand-in (EBX flag) is replaced and BeginFrame/BeginReplayFrame (0x1AE2A0/0x1AE2F0)
// then get the flag in EDI instead of EBX, because the callee stubs do not take `this` in ESI/EDI the
// way the originals do. Define B3_ENTITYMGR_PREPARE_BODY (and give the Prep_* stubs ESI/EDI inputs) to build it.
#ifdef B3_ENTITYMGR_PREPARE_BODY
// ---- EntityMgr_Prepare (0x1AE340): one view's frame ----
// Callees are named by address until they are decompiled (stand-ins in the harness).
extern char g_corona[];                                        // 0x005A9A00 (CCoronaFx)
extern int   g_numNetPlayers;                               // 0x005729A8 (g_netSession+0x28)
extern void *g_netPlayers[];                                // 0x00572988 (g_netSession+0x8)
extern bool  g_viewHasWorld;                                // 0x004D61C4 (g_graphicsManager+0x54)
extern bool  g_playersDrawn;                                // 0x005A3759
extern int   g_fe4D537C;                                    // 0x004D537C (g_race+0x2E1DC)
extern unsigned char g_flowFlagC46[];                       // 0x004D0766 (g_playerFlows[n]+0xC46, stride 0xC50)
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
void __stdcall Prep_3E520(void *gm, void *view, int flag);                  // ret 0xC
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
bool Prep_IsShowingReplay();                                                // 0x17310, this=EAX (g_race)
void Prep_DrawDebugBuffer(void *buf);                                       // 0x1ACD20, this=EAX

static __forceinline bool CallSessionSlot(void *obj, int slot)
{
    typedef bool (__fastcall *PFN)(void *, int);     // __thiscall: this=ECX
    return ((PFN)(*(void ***)obj)[slot])(obj, 0);
}

// FUNCTION: 0x001ae340 (NONMATCHING not harness-compared: full body from the disassembly; callees are address-named stand-ins)
void __stdcall EntityMgr_Prepare(CEntityMgr *mgr, int flag)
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
        for (int i = 0; i < g_numNetPlayers; i++)
            if (!g_netPlayers[i])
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
    if (g_fe4D537C == -1)
        Prep_3E520(&g_graphicsManager, (char *)g_currentView2 + 0x50, g_flowFlagC46[flag * 0xC50]);
    Prep_188EE0();
    if (g_envFlag14C && g_envFlag13C)
        Prep_33740();
    g_envView = -1;
    Prep_3DA90((char *)g_currentView2 + 0x50);
    void *blurView = (char *)g_currentView2 + 0x60;
    if (Prep_459C0(flag, blurView)) {
        CSnapSession *sess = g_session;
        if (sess && (void *)sess == (void *)&g_crashSetup2P) {
            if (Prep_IsShowingReplay()) {
                if (!CallSessionSlot(*(void **)((char *)g_session + 0x1B8), 41)) {
                    if ((void *)g_session == (void *)&g_tracker)
                        goto done;
                }
            }
            sess = g_session;
        }
        blurView = (char *)g_currentView2 + 0x60;
        if (g_feViewPasses && (void *)sess != (void *)&g_crashSetup2P) {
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
