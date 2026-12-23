// Harness driver for src/camera/cameratuning.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include "audio/sound3d.h"
#include "camera/cameratuning.h"
#include "score/scoregate.h"
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A69B8 = 0.95f;   // 0x003A69B8
extern const float g_k39B2B0 = 0.35f;   // 0x0039B2B0
extern const float g_k384208 = 1.5258789e-05f;   // 0x00384208
extern const float g_k3A7F34 = 10.0f;            // 0x003A7F34
extern const float g_k3A795C = 25.0f;            // 0x003A795C
extern const float g_k3A69C0 = 0.9f;             // 0x003A69C0
extern const float g_k39A25C = 1.5707964f;       // 0x0039A25C
// g_k395D78 (0x00395D78) is in cameratuning.rdata.nogl.cpp (esc250)
extern const float g_k387C04 = 0.06f;   // 0x00387C04
extern const float g_k3B03EC = 1.8f;    // 0x003B03EC
#include "common/pin.h"
#include "core/conv.h"
#include "core/valuedb.h"
#include "camera/C_vt_003A93BC.h"
#include "common/align.h"
#include "vehicle/vehiclesim.h"
#include "game/raceobj.h"
#include "ai/aiavoidance.h"
#include "ai/airoad.h"
#include "camera/C_vt_003A94FC.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"
#include "game/racers.h"
#include "camera/C_vt_003A9C28.h"
#include "camera/C_vt_003A9AB8.h"
#include "race/flowrecord.h"
#include "world/trafficnet.h"
#include "traffic/trafficcar.h"
#include "render/water.h"

static void (*volatile g_fp)();
volatile int g_sink, g_sink2, g_sink3;
volatile float g_fsink;

// g_fovMin: defined in src/camera/cameratuning.cpp (tools/datadefs.py)
float g_fovMax = 60.0f;                 // 0x003F7224
const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));         // 0x003F8110
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));         // 0x003F8120
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));         // 0x003F8130
CVec4 g_vecOrigin;                      // 0x004A1F70
CVec4 g_camUp;                          // 0x00414AE0
int g_replayCameraBase;                 // 0x0047A134
int g_pickupState[10];                  // 0x0073A164
CRacerSlotRec g_slotCars[8];            // 0x0064B380
CRoadSeg g_roadSegs[8];                 // 0x0060EA2C

void C_vt_003A975C::V00() { g_sink = m_racer; }
void C_vt_003A975C::V03() { g_sink = m_carId; }
CVec4 g_camEyePts[3][3];                // 0x00413D00
CVec4 g_camAimPts[3][3];                // 0x00413F40
// 0xBFBE0: from in EAX, to in ECX, the return slot and up on the stack (caller-pop); keeps EDX.
// esc691: CT_LOOKBASIS_REAL = CamLookAt 0xBFBE0 and LookBasis 0xBFB50 are the real bodies from
// src/frontend/widgets/carstats.cpp (cameratuning.lookbasis.cpp); both stand-ins kept pointers to the callers'
// locals (ptrescape g=T o=K).
#define CT_LOOKBASIS_REAL
#ifndef CT_LOOKBASIS_REAL
static void *volatile g_lookEscape;
CMatrix CamLookAt(const CMatrix *from, const CVec4 *to, const CVec4 *up)
{
    CMatrix m;
    ALIGN_NEED();
    m.row[3].x = from->row[3].x;
    m.row[0].x = to->x;
    g_lookEscape = (void *)up;
    g_fp();
    return m;
}
#endif
C_vt_003A975C g_shot;
CVec4 g_camRight;                       // 0x00414AD0
float g_camMountFov = 90.0f;            // 0x003F7214
// CRT x87 pow intrinsic (st1 ^ st0); the harness links no CRT. It clobbers EAX/ECX/EDX and the XMM
// registers like the real one (V04 0x15E550 calls it through 0x244E9C).
extern "C" __declspec(naked) void _CIpow()
{
    __asm xor eax, eax
    __asm xor ecx, ecx
    __asm xor edx, edx
    __asm xorps xmm0, xmm0
    __asm xorps xmm1, xmm1
    __asm xorps xmm2, xmm2
    __asm xorps xmm3, xmm3
    __asm xorps xmm4, xmm4              // esc496: all eight, as the CRT's (esc494)
    __asm xorps xmm5, xmm5
    __asm xorps xmm6, xmm6
    __asm xorps xmm7, xmm7
    __asm ret
}
bool g_pal50Hz;                         // 0x0045B9C0
float g_camFramesPerSec = 60.0f, g_camMountFovHigh = 110.0f, g_camMountPull = 2.3f, g_camMountSpeedMax = 50.0f;   // 0x3F720C/10/18/1C
CFlowCar *g_flowCars[8];                // 0x00731E90
int g_hudCarCount;                      // 0x00731F9C
CB3TrafficSystem g_trafficSystem;           // 0x006137E0
CB3TrafficVehicle g_trafficDrivers[4];     // 0x00625FB0
// 0x40AE0 (ret 4).
// esc416: render/normaliselook_real.h here took 0x15F5E0 1021 -> 1012 but 0x162440 83 -> 143: kept opaque.
static void *volatile g_normEscape;
void __stdcall NormaliseLook(CMatrix *m) { CONV_STACK(m); ALIGN_NEED(); g_normEscape = m; g_fp(); }
void *volatile harness_escape_mount[] = { &g_camRight, &g_camMountFov, g_flowCars, &g_hudCarCount, &g_trafficSystem, g_trafficDrivers };
void C_vt_003A9C28::V00() { g_sink = m_slot; }
void C_vt_003A9C28::V03(int a) { g_sink = a + 2; }
C_vt_003A9C28 g_mountCam;
void C_vt_003A94FC::V00() { g_sink = m_slot; }
void C_vt_003A94FC::V01() { g_sink = m_stream; }
void C_vt_003A94FC::V03(int a) { g_sink = a + 1; }
C_vt_003A94FC g_chase;


// 0x1AEDB0 Register: this=EDI, cfg=EBX, name/group/flags on the stack (ret 0xC).
CValueEntry *CValueRegistry::Register(const char *name, const char *group, const char *cfg, int flags)
{
    CONV_STACK(name);
    CONV_STACK(group);
    CONV_STACK(flags);
    g_fp();
    int slot = m_cursor + g_sink2;
    g_fp();
    CValueEntry *e = &m_entries[slot];
    e->name = name;
    e->group = group;
    e->cfg = cfg;
    e->hash = (unsigned)cfg + m_capacity;
    e->flags = (unsigned char)flags;
    m_count++;
    return e;
}
// 0x1AEE20 RegisterFloat: flags=EAX, group=ECX, name=EDX, the rest on the stack (ret 0x18).
void CValueRegistry::RegisterFloat(const char *name, const char *group, float *var, const char *cfg,
                                   float min, float max, unsigned char count, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(var);
    CONV_STACK(cfg);
    CONV_STACK(min);
    CONV_STACK(max);
    CONV_STACK(count);
    g_sink = flags;
    g_sink2 = (int)group;
    g_sink3 = (int)name;
    g_fp();
    g_sink = (int)var + (int)cfg + count;
    g_fsink = min + max;
}
// g_valueDB 0x004A1E94: cameratuning.vdbptr.nogl.cpp (native: the compiled code only loads it)
// 0x1AEF80 CValueRegistry::Find: this in EDI (arrives directly), var on the stack, ret 4.
CValueEntry *CValueRegistry::Find(void *var)
{
    CONV_STACK(var);
    int seen = 0;
    for (int i = 0; seen < m_count && i < m_capacity; i++) {
        CValueEntry *e = &m_entries[i];
        if (e->type) {
            if (e->var == var)
                return &m_entries[i];
            seen++;
        }
    }
    return 0;
}

// 0x161DE0 callees: the file device, the tour event, the race state's ids, FindVehicleIndex (cdecl),
// CFileDevice::OpenFile (this=ESI, path/flags on the stack, ret 8).
CgsID g_tourEvent;                      // 0x00463C30
CRaceState g_raceState;                 // 0x0073A184
CFileDevice *g_fileDevice;              // 0x004AED9C
int FindVehicleIndex(CgsID id) { g_sink = (int)id; g_sink = (int)(id >> 32); g_fp(); return g_sink; }
CFile *g_openResult;
// esc362: the src/cg1/fs/filedevice.cpp body (score 10 there); the g_fp() + store form had this on the stack.
CFile *CFileDevice::OpenFile(const char *path, unsigned int flags)
{
    CFile *result = NULL;
    for (unsigned int i = 0; i < m_numFiles; i++) {
        CFile *file = GetFile(i);
        if (file->Poll() == FILESTATE_CLOSED) {
            m_status = file->Open((int)this, path, flags);
            if (m_status != 0)
                return NULL;
            file->m_2C = 2;
            result = file;
            break;
        }
    }
    if (result == NULL)
        m_status = 3;
    return result;
}

// 0x1744F0 AILaneRight2 (i=AX, view=ESI, out=EDI: the game's body is a frameless leaf reading all three).
CVec4 g_vecUp;                          // 0x0040A8C0
bool AILaneRight2(CAILaneView *v, unsigned short i, CVec4 *out)
{
    // the matched body of src/ai/ai_016.cpp (mvploop86: the callee-saved v/out homes need this shape)
    unsigned a = v->m_links->m_links[i].m_a, b = v->m_links->m_links[i].m_b;
    if (a == b) {
        __m128 d = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[v->m_links->m_links[i + 1].m_a].v,
                              ((const CVec4 *)g_pickupState[4])[v->m_links->m_links[i + 1].m_b].v);
        __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
        __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
        __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
        __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
        out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
        return false;
    }
    __m128 d = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[a].v, ((const CVec4 *)g_pickupState[4])[b].v);
    __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
    __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return true;
}

// 0xBFB50 LookBasis (dir=EAX, up=ECX, hidden return slot in EBX; an 8-aligned frame).
// esc691: the real body under CT_LOOKBASIS_REAL (see CamLookAt above).
#ifndef CT_LOOKBASIS_REAL
CMatrix LookBasis(const CVec4 &dir, const CVec4 &up)
{
    CMatrix m;
    ALIGN_NEED();
    g_sink = (int)&dir;
    g_sink2 = (int)&up;
    g_fp();
    m.row[0] = up;
    m.row[2] = dir;
    m.row[1] = dir;
    return m;
}
#endif

// 0x162A90 PlaceAt: the real body in src/camera/cameratuning.cpp since esc481 (stand-in removed).
// 0x17310 CB3Game::IsShowingReplay: this=EAX, ret AL.
CB3Game g_game;                        // 0x004A71A0
int (*volatile g_replayModeSlot)(void *mode);
bool CB3Game::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CB3GameMode *m = cur->mode;
    if (!m)
        return false;
    if (g_replayModeSlot(m) == 6)
        return true;
    if (g_replayModeSlot(m) == 3)
        return true;
    return false;
}

// 0x1754B0 AILaneOffset: lane=EDI, seg=ESI, pos on the stack (ret 4), result in XMM0 (real one: src/ai/ai_016.cpp).
float __stdcall AILaneOffset(CAISegHolder *lane, unsigned short seg, const CVec4 *pos)
{
    CONV_STACK(pos);
    g_fsink = pos->x;
    g_fp();
    g_sink = *(volatile int *)lane;
    g_sink2 = seg;
    g_fp();
    g_sink3 = *(volatile int *)lane;
    g_sink = seg;
    return g_fsink;
}

// 0x19D7F0 and 0x1AD4A0 (stream, pos on the stack, ret 8) with the bodies of src/world/worldstream.cpp and
// src/debug/entitymgr.cpp (h16a: the short stand-in pinned `pos`, which made SnapToGroundShort's result share a slot
// in 0x15F270: 12 -> 0; the three snap functions keep their matches only with the real loop).
struct SBlockBoundsH { CVec4 x, z, offset; };
bool BlockContainsH(const SBlockBoundsH *bounds, const CVec4 *pos)
{
    float x = pos->x;
    float z = pos->z;
    CVec4 v;
    v.v = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(bounds->x.v, _mm_load1_ps(&x)),
                                _mm_mul_ps(bounds->z.v, _mm_load1_ps(&z))), bounds->offset.v);
    if (v.x < 0.0f || v.y < 0.0f || v.z < 0.0f || v.w < 0.0f)
        return false;
    return true;
}
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    char *s = (char *)stream;
    if (!*(char *)(s + 0x44))
        return -1;
    int first = *(int *)(s + 0x4C) - 4;
    if (first < 0)
        first += *(int *)(s + 0x0C);
    int last = first + 9;
    int slot;
    if (first < last) {
        int n = *(int *)(s + 0x0C);
        int i = first;
        do {
            slot = i % n;
            if (BlockContainsH((const SBlockBoundsH *)(*(char **)(s + 0x17C + slot * 4) + 0x70), pos))
                return slot;
            i++;
        } while (i < last);
    }
    return -1;
}
CWorldStream g_worldStreams[2];         // 0x007397C8
// 0x1AFC90: this in EDI, three stack args, ret 0xC, an 8-aligned frame.
void CShotTree::Cast(const CVec4 *seg, bool (*cb)(CShotPick *, float *), float *range)
{
    CONV_STACK(seg); CONV_STACK(cb); CONV_STACK(range);
    ALIGN_NEED();
    g_sink = (int)seg;
    int k = g_sink3;
    g_fp();
    range[1] = 1.0f;
    g_sink2 = (int)this + (int)cb + k;
    g_fp();
    g_sink3 = (int)this + k;
    g_fp();
    g_sink = k;
}

// 0x175570: ECX unused, id in EDX, idx and ctx on the stack, ret 8 (a plain __fastcall: pinned).
CKeyHandle * __fastcall KeyLookup(unsigned short idxHint, unsigned id, unsigned short *idx, CKeyCtx *ctx)
{
    *idx = (unsigned short)id;
    g_sink = (int)ctx;
    g_fp();
    return (CKeyHandle *)ctx;
}
PIN_FUNC(KeyLookup);
// 0x174610 / 0x174680 (ai/C_vt_003B1204.road.cpp), called from the V02 shot (0x15F5E0): v=ECX, i=EAX, out on the stack.
bool CAILaneView::Right0(unsigned short i, CVec4 *out)
{
    CONV_STACK(out);
    g_sink = i + (int)this;
    g_fp();
    return true;
}
bool CAILaneView::Right1(unsigned short i, CVec4 *out)
{
    CONV_STACK(out);
    g_sink = i + (int)this + 1;
    g_fp();
    return true;
}
// 0x174580 (ai_016): i=EAX, v=ESI, out=EDI, caller-pop.
// esc362: the matched body of src/ai/ai_016.cpp (the sum + g_fp() form had i=EAX v=EDX out on the stack).
bool AILaneRight3(unsigned short i, CAILaneView *v, CVec4 *out)
{
    unsigned a = v->m_links->m_links[i].m_a, b = v->m_links->m_links[i].m_b;
    if (a == b) {
        __m128 d = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[v->m_links->m_links[i + 1].m_b].v,
                              ((const CVec4 *)g_pickupState[4])[v->m_links->m_links[i + 1].m_a].v);
        __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
        __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
        __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
        __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
        out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
        return false;
    }
    __m128 d = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[b].v, ((const CVec4 *)g_pickupState[4])[a].v);
    __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
    __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return true;
}
// 0x1752A0 (ai_016): seg=EAX, node=DX, four stack args, ret 0x10. f22a: the matched body of src/ai/ai_016.cpp
// (the MVP copy in src/camera/cameratuning.cpp is gone).
void __stdcall RoadFind(CRoadSeg *seg, unsigned short node, int link, unsigned char *outSeg, unsigned short *outNode,
                        bool fwd)
{
    unsigned short next = node;
    unsigned short *cursor = &next;     // h10a: as in src/ai/ai_016.cpp: the callers do not keep memory loads across it
    if (seg->m_track->m_nodes[next].m_seg[link] == 0xFF) {
        *outSeg = seg->m_id;
        *outNode = node;
        return;
    }
    unsigned char id;
    for (;;) {
        id = seg->m_track->m_nodes[next].m_seg[link];
        *cursor = seg->m_track->m_nodes[next].m_next[link];
        seg = &g_roadSegs[id];
        if (fwd) {
            unsigned char kind = seg->m_track->m_nodes[next].m_flags & 7;
            if (kind == 5 || kind == 4)
                break;
        } else {
            CRoadNode *p = &seg->m_track->m_nodes[next];
            if ((p->m_flags & 7) == 5 && p->m_seg[link] == 0xFF)
                break;
        }
    }
    *outNode = next;
    *outSeg = id;
}
// 0x175360 (ai_016): this=EAX, node=ECX, link on the stack; ret 4. esc362: the matched body of
// src/ai/ai_016.cpp.
CRoadSeg *CRoadSeg::Step(unsigned short *node, int link)
{
    unsigned char id = m_id;
    RoadFind(this, *node, link, &id, node, true);
    return &g_roadSegs[id];
}
float CKeyHandle::Score(unsigned short idx, CKeyCtx *ctx)
{
    CONV_STACK(ctx);
    ALIGN_NEED();                       // 0x173790 has an 8-aligned EBP frame: KeyUpdate pads for it
    // esc189: kept opaque. The game's Score is a leaf that writes nothing, but every leaf form lost 0x1633F0's MATCH:
    // a plain leaf (0 -> 50), and any __asm clobber (LEAF_CLOBBER, XMM1-7 + EDX) turns this stand-in into a plain
    // __thiscall (idx on the stack, ret 8, x87 return) in this harness (0 -> 15/24).
    g_sink = idx + (int)this;
    g_fp();
    return 1.0f;
}
// 0x163630 (CKey::Hermite) is now the real body in src/camera/cameratuning.cpp (p427_mix).

float g_hermiteK = 2.0f;                // 0x00414B00
PIN_FUNC(ShotAllowed);
PIN_FUNC(ShotAllowed2);

// The CVec4-returning targets need an aligned frame; keep it out of HarnessEntry so the other
// targets' call chains are not put in stack-alignment mode (see esc1 report).
static __declspec(noinline) void CallVecs(CKey *keys, CKeyIndex *ki, float t, int n)
{
    CVec4 c = BlendKeys((unsigned short)n, ki, 1, t);
    g_fsink = c.x;
    CVec4 d = keys->Tangent(0);
    g_fsink = d.x;
    CMatrix mm;
    CVec4 e = TransformVec4(&mm, &d.x);
    g_fsink = e.x;
    CVec4 rc = ((const CMoveSegment *)&keys->pos)->RecipExtent();
    g_fsink = rc.x;
    mm = HermiteBasis(&mm, &g_hermiteK);      // 0x1636E7 (CKey::Hermite, disabled)
    g_fsink = mm.row[0].x;
}

// esc10 (R7d): the game's three callers of KeyUpdate (0x159D60/0x159E80/0x15A790) all have `and esp,-16` frames
// with a live CVec4 local, and KeyUpdate re-homes `arg` on the stack (push ebx; mov ebx,[esp+0xc]). Reproduce
// that caller: a noinline helper holding an escaping CVec4 local.
static CVec4 *volatile g_keyUpdateSink;
static __declspec(noinline) void CallKeyUpdate(CKeyObj *ko, int n, CKeyCtx *kc)
{
    CVec4 keep;
    keep.x = keep.y = keep.z = keep.w = 0.0f;
    g_keyUpdateSink = &keep;
    ALIGN_PROVIDER();
    g_sink = KeyUpdate(ko, n, kc);
}
// The ground-snap callers (0x159D60/0x159E80/0x15A790, 0x15F270) hold aligned CVec4 locals.
static __declspec(noinline) void CallSnap(CKey *keys, int n)
{
    CVec4 keep;
    keep.x = keep.y = keep.z = keep.w = 0.0f;
    g_keyUpdateSink = &keep;
    ALIGN_PROVIDER();
    CVec4 g1 = SnapToGround(&keys->pos, n);
    g_fsink = g1.y;
    CVec4 g2 = SnapToGroundShort(&keys->pos, n);
    g_fsink = g2.y;
}
static __declspec(noinline) void CallWalk(float d, float *frac, CRoadSeg **road, unsigned short *idx)
{
    RoadWalk(d, frac, road, idx, g_sink);
}
static __declspec(noinline) void CallPosAt(CCamPathObj *po, float t)
{
    CVec4 pa = po->PosAt(t);
    g_fsink = pa.x;
}
// 0x159835 (slot 2 of C_vt_003A93BC) has an aligned frame with a live CVec4 local.
static __declspec(noinline) void CallBuild(CCamPathObj *po)
{
    CVec4 keep;
    keep.x = keep.y = keep.z = keep.w = 0.0f;
    g_keyUpdateSink = &keep;
    ALIGN_PROVIDER();
    po->BuildTangents();
}
// 0x15EF20's callers hold no vector locals (R7d): keep the call out of HarnessEntry, which does.
static __declspec(noinline) void CallChase(CChaseState *cs, int slot, int mode) { cs->Setup(slot, mode); }
static __declspec(noinline) void CallBox(void *p, int slot) { g_sink = Func_162440(*(const CVec4 *)p, slot); }
extern "C" __declspec(dllexport) void HarnessEntry(C_vt_003A975C *v, CShotParams *sp, unsigned __int64 id,
                                                   CCamPath *path, CCamCtl *ctl, CShotSubject *sub,
                                                   CKeyObj *ko, CKeyCtx *kc, CKey *keys,
                                                   CKeyIndex *ki, float t, int n, CChaseState *cs)
{
    v->Prepare(sp);
    C_vt_003A9C28 *mc = (C_vt_003A9C28 *)ko;
    g_sink = mc->Fill((CCamOut *)ctl);       // slot 2 of 0x3A9C28 (virtual)
    CallBox(keys, n);
    v->V04((CCamOut *)ctl, t);              // slot 4 (virtual)
    v->V01();                               // slot 1 (virtual, CPlayerFlow_Stop)
    mc->V01();
    g_sink = (int)AcquireSlot(id);
    ReleaseSlot(id);
    Place(path, n, t, n + 1);
    ctl->Select(sub);
    CallKeyUpdate(ko, n, kc);
    CallChase(cs, n, (int)t);
    CallVecs(keys, ki, t, n);
    CallSnap(keys, n);
    g_fsink = FovFromDist(t);
    CCamPathObj *po = (CCamPathObj *)path;
    AddPoint(po, &keys->pos);                 // 0x1597f3
    CallWalk(t, (float *)&g_sink2, (CRoadSeg **)&g_sink3, (unsigned short *)&g_sink);
    CallPosAt(po, t);                      // 0x159933
    CallBuild(po);                         // 0x159835
    g_chase.Update((CCamOut *)sp, t);              // 0x15F270 (virtual)
    g_sink = KfsLoadStep((CKfsLoad *)ko, kc, n);     // 0x167220
    UnregisterCamTuning((char *)ko);         // 0x1AAA69 (CB3World::Release)
    InitCamTuning((char *)ko);               // 0x167291 (KfsLoadStep path)
    BuildSlotPath(&((CReplayCam *)g_replayCameraBase)->m_slots[n & 1]);   // 0x160849 (in InitSlot)
}

// ---- 0x160080 (C_vt_003A9AB8 slot 4) ----
float g_camAimLimit = 0.2f, g_camAimStep = 0.3f;                     // 0x3F7228 / 0x3F722C
// 0xFF270 CMatrix::Orthonormalise (this=ESI; both uses after opaque calls). esc416: net/orthonormalise_real.h here
// (real body, same 0x2D5 bytes and ESI as the game) changed no score in the TU: kept opaque. esc564: one member
// stand-in for both callers (esc562 had a free one plus a CMatrixOrthoView member one).
void CMatrix::Orthonormalise()
{
    g_fp();
    row[0].x = 1.0f;
    g_fp();
    row[1].y = 1.0f;
}
void C_vt_003A9AB8::V00() { g_sink = 20; }
void C_vt_003A9AB8::V01() { g_sink = 21; }
void C_vt_003A9AB8::V03(int a) { g_sink = a + 23; }
C_vt_003A9AB8 g_aimCam;                 // keeps the vtable (and slot 4) alive
