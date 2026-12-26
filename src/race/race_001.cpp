// Race flow: per-player flow record and part state (config/tu_split.csv tu 448, 0x163DF0-0x166EB0).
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

const float krFlowSpeedScale = 2.0f;

#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "core/conv.h"
#include "world/worldstream.h"          // CWorldStream::ReadyB
#include "core/rdataconst.h"            // g_k3A7F34
#include "race/flowrecord.h"
#include "race/playerflow.h"
#include "game/raceobj.h"
#include "fx/fxtypes.h"
#include "game/racers.h"
#include "core/matrix.h"
#include "render/water.h"
#include "world/worldenv.h"
#include "audio/sound3d.h"
#include "cg1/frustum.h"
#include "gamemodes/gamemode.h"
#include "camera/C_vt_003A93D0.h"
#include "camera/cameratuning.h"        // CShotTree (0x1659A0)
#include "vehicle/vehiclesim.h"         // WorldSectionAt, g_worldStreams
#include "vehicle/netsnapshot.h"        // g_session
#include "game/eventrequest.h"          // g_race.crashSetup2P
#include "app/appstate.h"               // g_app
#include "app/racetask.h"               // g_fe_5A3759
#include "core/maths.h"
#include <math.h>

// The file's own constants, in the game's order (row 448 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krFlowWindowShare  = 0.75f;
const float krShotAEyeDistance = 3.5f;
const float krShotAEyeRange    = 7.0f;
const float krShotBEyeRange    = 14.0f;
const float krFlowFull         = 1.0f;
const float krShotAHeight      = 3.5f;
const float krShotASide        = 3.5f;
const float krShotRightAngle   = 90.0f;
const float krShotAFov         = 60.0f;
const float krShotFovStep      = 30.0f;
const float krShotARoll        = 3.0f;
const float krShotAValue3      = 3.0f;
const float krShotBRoll        = 6.0f;
const float krFlowEntryTime    = 1.5f;
const float krShotValue25      = 2.5f;
const float krShotCDistance    = 4.5f;
const float krShotCValue6      = 6.0f;
const float krShotSmallestFov  = 8.0f;
const float krShotCRange       = 14.0f;
const float krFlowBetterScore  = 1.25f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants448(float r) { return r * krFlowSpeedScale + r * krFlowFull + r * krShotAHeight + r * krShotASide + r * krShotRightAngle + r * krShotFovStep + r * krShotAValue3 + r * krFlowEntryTime + r * krShotValue25 + r * krShotCValue6 + r * krShotCRange; }

int g_3F7278 = -1;      // 0x003F7278

// Link-only escape (p572): the game reloads g_hudCarCount inside loops with stores through pointers; the harness
// escapes it, the final link (extern resolved to the data blob) did not. Discardable COMDAT, removed by /OPT:REF.
__declspec(selectany) void *volatile g_linkEscapeFlow[] = { &g_hudCarCount };
struct CFlowMsgSrc;
struct CFlowMsgArg;
bool FlowStepCallback(CFlowMsgSrc *src, int msg, CFlowMsgArg *arg, float *out);      // 0x164C30
#define FLOWREC_INT(r, off)   (*(int *)((char *)(r) + (off)))
#define FLOWREC_BYTE(r, off)  (*(bool *)((char *)(r) + (off)))
// 0x1942F0 CRaceProgress::RacerAhead (game/racers.h; src/score/score.cpp): b->RacerAhead(a) (b=EDI, a=ESI).

// esc593: the game's 16-aligned frames of 0x164200 and 0x166DA0 from a call-free forceinline helper, not a dead
// CVec4 in the body (an __m128 holder in the whole program, esc591's 0x828F0 rule).
static __forceinline void FlowAlign16()
{
    CVec4 align16;                      // dead: the original frame is 16-aligned (and esp,-16)
    (void)align16;
}

CFlowEntry *FlowFastestEntry(CFlowRecord *rec);     // 0x164830 (defined below)

// Local views of the parts of the car, entry and record that these helpers read (the shared
// CFlowCar/CFlowEntry/CFlowRecord declarations only cover the fields other code needed).
struct CFlowXformV
{
    char  pad00[0x30];
    CVec4 m_pos;                        // +0x30 the car's position (matrix row 3)
};
struct CFlowCarV
{
    char  pad00[0xBC];
    float m_speed;                      // +0xBC
    char  padC0[0x204 - 0xC0];
    CFlowXformV  *m_xf;                 // +0x204
    char  pad208[0x215 - 0x208];
    char          m_kind;               // +0x215 1..4 = racer kinds that count
    char  pad216[0x2428 - 0x216];
    bool  m_2428;                       // +0x2428
};
struct CFlowEntryV
{
    char       pad00[0x40];
    CFlowCarV *m_car;                   // +0x40
    char       pad44[0x50 - 0x44];
    float      m_50;                    // +0x50
    float      m_54;                    // +0x54
    float      m_58;                    // +0x58
    float      m_5C;                    // +0x5C
    char       pad60[9];
    bool       m_69;                    // +0x69
    bool       m_6A;                    // +0x6A
    char       pad6B[5];
};
struct CFlowRecordV
{
    char         pad000[0x2E0];
    CFlowEntryV  m_entries[30];         // +0x2E0
    char         pad1000[8];
    float        m_weights[10];         // +0x1008
    int          m_numEntries;          // +0x1030
    char         pad1034[0x1040 - 0x1034];
    float        m_1040;                // +0x1040
};

// The car's key context holder (+0x204 -> +0x30).
struct CFlowKeyLive
{
    char pad00[0x30];
    char m_ctx[1];                      // +0x30 (a CKeyCtx)
};
struct CFlowKeyCar
{
    char          pad00[0x204];
    CFlowKeyLive *m_live;               // +0x204
};

// esc66 (esc44 wrapper): called straight from the aligned bodies of 0x164C80 and 0x166DA0,
// CSphereQueryTree::Query 0x1BF640 lost its ctx=EDX in the final link (tools/ebxhunt.py).
static __forceinline void FlowTreeQuery(void *tree, const CVec4 *query, SphereQueryFn fn, void *ctx)
{
    ((CSphereQueryTree *)tree)->Query(query, fn, ctx);
}

struct CFlowMsgSrc
{
    char  pad00[0x0C];
    float m_0C;                         // +0x0C
};
struct CFlowMsgArg
{
    char  pad00[0x20];
    float m_20;                         // +0x20
};

// The flow camera's path: 50 segments of 0x30 bytes (start position, length at +0x20).
struct CFlowPathNodeV
{
    CVec4 m_pos;                        // +0x00
    char  pad10[0x10];
    float m_len;                        // +0x20 segment length
    char  pad24[0x0C];
};
struct CFlowPathV
{
    CFlowPathNodeV m_nodes[50];
    float          m_totalLen;          // +0x960
    int            m_count;             // +0x964
};

// FUNCTION: 0x00165140
// Projects every live entry's car onto the path: the entry gets the distance along the path of the
// nearest point (m_58) and the distance to it (m_5C, +10 when the car is more than 10 below it);
// *lo/*hi receive the smallest and largest distance along (path=EDX, ret 0xC).
void __fastcall FlowProjectCars(int unused, CFlowPathV *path, CFlowRecordV *rec, float *lo, float *hi)
{
    CONV_STACK(rec);
    CONV_STACK(lo);
    CONV_STACK(hi);
    float minAlong = 3.402823466e+38f;
    float maxAlong = 0.0f;
    for (int i = 0; i < rec->m_numEntries; i++) {
        CFlowEntryV *e = &rec->m_entries[i];
        if (e->m_69)
            continue;
        CVec4 p;
        p.v = e->m_car->m_xf->m_pos.v;
        float run = 0.0f;
        float bestAlong = 3.402823466e+38f;
        float bestDist = 3.402823466e+38f;
        for (int n = 0; n < path->m_count - 1; n++) {
            const CFlowPathNodeV *seg = &path->m_nodes[n];
            CVec4 d = Vec4Sub(seg[1].m_pos, seg->m_pos);
            CVec4 w = Vec4Sub(p, seg->m_pos);
            d.Normalise();
            float t = ClampF(d.Dot(w), 0.0f, seg->m_len);
            CVec4 proj = d * t;
            CVec4 q = Vec4Sub(w, proj);
            float dist = q.Length();
            if (proj.y - w.y > g_k3A7F34)
                dist += g_k3A7F34;
            if (dist < bestDist) {
                bestDist = dist;
                bestAlong = t + run;
            }
            run += seg->m_len;
        }
        e->m_5C = bestDist;
        e->m_58 = bestAlong;
        if (bestAlong < minAlong)
            minAlong = bestAlong;
        if (maxAlong < bestAlong)
            maxAlong = bestAlong;
    }
    *lo = minAlong;
    *hi = maxAlong;
}

#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0

// FUNCTION: 0x001653a0
// Advances the record's timer and counts the live entries whose time lies inside [t0, t0 + dt);
// the one closest to the start (or, failing that, with the highest weight) is flagged and reported
// to the breaker state once the timer passes 0.25 (rec=EDI, t0=XMM0, dt=XMM1).
int FlowScanEntries(CFlowRecord *rec, float t0, float dt)
{
    CFlowRecordV *r = (CFlowRecordV *)rec;
    int count = 0;
    CFlowEntryV *best = 0;
    float bestWeight = 0.0f;
    float timer = g_raceFrameTime + r->m_1040;
    r->m_1040 = timer;
    for (int i = 0; i < r->m_numEntries; i++) {
        CFlowEntryV *e = &r->m_entries[i];
        if (!e->m_69 && e->m_58 > t0 && t0 + dt > e->m_58) {
            if (!e->m_6A) {
                if (dt * 0.5f + t0 > e->m_58) {
                    best = e;
                } else if (e->m_5C > bestWeight) {
                    bestWeight = e->m_5C;
                    best = e;
                }
            }
            count++;
        }
    }
    if (timer > 0.25f && best) {
        BreakerAddHit((C_vt_003B122C *)&g_breakerState, (char *)best->m_car);   // 0x17E150 (fxtypes.h)
        best->m_6A = true;
        r->m_1040 = 0.0f;
    }
    return count;
}

// FUNCTION: 0x00165460
void CFlowPartState::Init(CPlayerFlow *flow)
{
    m_magicB = 0x2B9D6F8;
    m_magicA = 0xFD462907;
    if (g_3F7278 == -1)
        g_3F7278 = 0;
    m_context = (char *)flow + 0x250;
    m_flow = flow;
    m_record = &g_flowRecords[flow->m_index];
    m_540 = (char *)flow + 0x540;
    m_24 = 0;
    m_28 = flow->m_index;
    m_33 = false;
}

// FUNCTION: 0x001654c0
bool CFlowPartState::Start(bool b)
{
    m_20 = 0;
    m_2C = 0;
    m_30 = false;
    m_18 = 0.0f;
    m_1C = 0.0f;
    m_31 = b;
    m_33 = true;
    return true;
}

// Camera control block filled by CCamCtl::Select: the shot's matrix first.
struct CFlowShotCtl
{
    CMatrix m_look;
};
// 0x159E80 (not decompiled): sets up a flow camera shot (ECX = 1, EDX = position, XMM0 = 180).
void __fastcall FlowShotSetup(int one, const CVec4 *pos, float fov, CMatrix *out, int six, CFlowEntry *e,
                              float a, float b, float c, float d, CFlowShotCtl *ctl, CMatrix *look,
                              int x74, int idx, bool one1, bool one2);

// FUNCTION: 0x001654f0
// Frames the entry's car for the flow camera: selects the shot, normalises its look matrix and
// hands both to the shot setup (entry=EDI, part and out on the stack, ret 8).
// h3g: a free __stdcall function whose LAST parameter is the entry: 0x1659A0 computes the entry address first
// (before the push of out), i.e. as the rightmost argument; as a member the pushes came in another order there.
// The control block goes through a pointer local: the game passes it as `mov eax,esi` (Select's ESI
// reused); `&ctl` in the argument list re-leas it (esc128).
void __stdcall FlowStartShot(CFlowPartState *part, CMatrix *out, CFlowEntry *entry)
{
    CONV_STACK(part);
    CONV_STACK(out);
    CVec4 pos;
    CFlowShotCtl ctl;
    CFlowShotCtl *pc = &ctl;
    ((CCamCtl *)pc)->Select((CShotSubject *)entry->m_car);
    CMatrix look;
    look = ctl.m_look;
    NormaliseLook(&look);
    // part->m_context -> +0x40 -> +0x74 (placeholder: the flow owner's current car record)
    int x74 = *(int *)(*(char **)((char *)part->m_context + 0x40) + 0x74);
    FlowShotSetup(1, &CVec4(entry->node.m_sphere.v), 180.0f, out, 6, entry, krShotAEyeDistance, krShotAEyeRange, krShotAFov, krShotARoll, pc, &look, x74, part->m_28, 1, 1);
}

// The snapshot's fields that the shot setup reads (the shared header only declares it as raw bytes).
struct __declspec(align(16)) CFlowSnapshotView
{
    char         pad00[0x84];
    CFlowEntry  *m_84;                  // +0x84
    char         pad88[0x90 - 0x88];
    CVec4        m_pos;                 // +0x90
    char         padA0[0xB0 - 0xA0];
    float        m_fov;                 // +0xB0
    char         padB4[0xC8 - 0xB4];
    int          m_c8;                  // +0xC8
};

// ClampF writing its result straight into the caller's variable (esc353: the game's maxss/minss result
// lands in fov's own slot, not in an asm temporary copied afterwards).
#if defined(_M_IX86)
#define ClampInto(r, x, lo, hi)                 \
    {                                           \
        float clamp_lo = (lo), clamp_x = (x);   \
        __asm movss xmm0, clamp_x               \
        __asm maxss xmm0, clamp_lo              \
        __asm minss xmm0, hi                    \
        __asm movss r, xmm0                     \
    }
#else
#define ClampInto(r, x, lo, hi) ((r) = ClampF((x), (lo), (hi)))
#endif

// Call-free forwarder with no aligned object (esc354, R11/esc44): called directly from Func_1655A0's own
// body (which writes the CVec4 pos), CCamRig::Start would be limited to two register params (13); through
// this wrapper it keeps the game's three (mode=EAX, owner=ECX, pos=EDX).
static __forceinline void RigStart(CCamRig *rig, int mode, CRigOwner *owner, const CVec4 *pos, int a, float f,
                                   int b, int c, bool flag)
{
    rig->Start(mode, owner, pos, a, f, b, c, flag);
}

// FUNCTION: 0x001655a0
// (history: was NONMATCHING; esc353 78 -> 23 with ClampInto (the clamp asm writes fov itself; lo temp before x);
// esc354 -> MATCH: (1) the harness Start stand-in dereferenced owner before reading pos, which took EDX as a
// scratch and pushed pos (fixed in the stand-in: 23 -> 10); (2) the key pointer through a CFlowKeyLive local
// as in 0x165750 (-> 6); (3) CCamRig::Start declared (mode, owner, pos, ...): the game sets ECX=owner after
// EAX=mode, i.e. mode is the first parameter (R9) (-> MATCH); (4) the RigStart wrapper is needed too (R11:
// a direct call scores 13))
// Restarts the camera rig in the next of the four shot modes (this=EDI; rig and owner on the stack, ret 8): the
// owner's speed-scaled range (clamped to 8..30) shapes the offset z of modes 0 and 2/3, and the mode advances.
void CFlowPartState::Func_1655A0(CCamRig *rig, CRigOwner *owner)
{
    CONV_STACK(rig);
    CONV_STACK(owner);
    CVec4 pos;
    char *ownerCtx = *(char **)((char *)owner + 0x40);
    float hi = g_k3A7964;
    float fov;
    ClampInto(fov, *(float *)(ownerCtx + 0xBC) * *(float *)((char *)owner + 0x54) * 1.5f, krShotSmallestFov, hi);   // ClampF(..) here: 0 -> 55 (w61c)
    switch (m_24) {
    case 0:
        pos.x = 11.0f;
        pos.y = 5.2f;
        pos.z = fov * 0.25f;
        fov = krShotAFov;
        break;
    case 1:
        pos.x = krShotAEyeRange;
        pos.y = 5.5f;
        pos.z = -8.0f;
        fov = 45.0f;
        break;
    case 2:
        pos.x = -11.0f;
        pos.y = 5.2f;
        pos.z = fov;
        fov = krShotAFov;
        break;
    case 3:
        pos.x = krShotAEyeRange;
        pos.y = 5.5f;
        pos.z = fov;
        fov = 45.0f;
        break;
    }
    m_24 = (m_24 + 1) % 4;
    CFlowKeyLive *live = (*(CFlowKeyCar **)((char *)owner + 0x40))->m_live;
    bool ok = Func_166C90((CKeyCtx *)&live->m_ctx);
    RigStart(rig, 4, owner, &pos, 2, fov, *(int *)(*(char **)((char *)m_context + 0x40) + 0x74), m_28, ok);
}

static __forceinline int PickShot(CFlowPartState *part, CFlowSnapshot *snap, void *ctl, CFlowEntry *e, int a, bool b)
{
    return part->Func_1666A0(snap, ctl, e, a, b);
}

// FUNCTION: 0x00165750
// (history: was NONMATCHING: esc203 tried: idx read before the Func_166C90 call (29), a named CVec4 pos before x74 (8), the call result through a bool local then ok (14), the +0x40 ctx as a char* local (8); esc128: the key ctx fixed (12 -> 8) by reading m_live into its own local and passing &live->m_ctx in the call (game mov eax,[eax+0x204]; lea esi,[eax+0x30]); idx first / idx or both in the arg list: 8; left: game loads m_28 before push 0, ours after the m_context load; tried: ok as out-flag local, separate ok2 (worse), pos as named local vs call-site temp CVec4(m_pos.v) (same), x74/idx locals (x74 then idx = best; idx only = 36), typed key view; suspect: m_28 load scheduling / ctx pointer formed in an inline helper; best score 12)
// Frames the entry's car for the replay camera (this=EDI the snapshot, part and entry on the stack, ret 8).
void CFlowSnapshot::Build(CFlowPartState *part, CFlowLeaf *leaf)
{
    CONV_STACK(part);
    CONV_STACK(leaf);
    CFlowEntry *entry = (CFlowEntry *)leaf;
    CFlowSnapshotView *snap = (CFlowSnapshotView *)this;
    CFlowShotCtl ctl;
    ((CCamCtl *)&ctl)->Select((CShotSubject *)entry->m_car);
    CMatrix look;
    look = ctl.m_look;
    NormaliseLook(&look);
    {
        int ok;
        PickShot(part, this, &ok, entry, 0, true);
    }
    CFlowKeyLive *live = ((CFlowKeyCar *)entry->m_car)->m_live;
    bool r = part->Func_166C90((CKeyCtx *)&live->m_ctx);
    int idx = part->m_28;
    int x74 = *(int *)(*(char **)((char *)part->m_context + 0x40) + 0x74);
    FlowShotSetup(2, &CVec4(snap->m_pos.v), snap->m_fov, (CMatrix *)this, 4, snap->m_84, 5.5f, krShotBEyeRange, 75.0f, krShotBRoll, &ctl, &look,
                  x74, idx, r, 0);
}

// FUNCTION: 0x00165840
// (history: was NONMATCHING: esc128: key ctx fixed as in 0x165750 (m_live local, &live->m_ctx in the call: 12 -> 8); left: game loads m_28 before push 0, ours after (idx forms all 8); earlier, key ctx formed as mov esi,..+add esi,0x30 vs the game's mov eax,..+lea esi,[eax+0x30]; tried: pos as named CVec4 local (33) vs call-site temp (same), Func_166C90 inline in the args (48), x74 then idx locals (12, kept); suspect: ctx pointer formed in an inline helper; best score 12)
// Like Build, but starts the camera (mode 0, flag clear) and marks the snapshot as state 2.
void CFlowSnapshot::Build2(CFlowPartState *part, CFlowLeaf *leaf)
{
    CONV_STACK(part);
    CONV_STACK(leaf);
    CFlowEntry *entry = (CFlowEntry *)leaf;
    CFlowSnapshotView *snap = (CFlowSnapshotView *)this;
    CFlowShotCtl ctl;
    ((CCamCtl *)&ctl)->Select((CShotSubject *)entry->m_car);
    CMatrix look;
    look = ctl.m_look;
    NormaliseLook(&look);
    {
        int ok;
        PickShot(part, this, &ok, entry, 0, false);
    }
    CFlowKeyLive *live = ((CFlowKeyCar *)entry->m_car)->m_live;
    bool r = part->Func_166C90((CKeyCtx *)&live->m_ctx);
    int idx = part->m_28;
    int x74 = *(int *)(*(char **)((char *)part->m_context + 0x40) + 0x74);
    FlowShotSetup(0, &CVec4(snap->m_pos.v), snap->m_fov, (CMatrix *)this, 4, snap->m_84, 5.5f, krShotBEyeRange, 75.0f, krShotBRoll, &ctl, &look,
                  x74, idx, r, 0);
    snap->m_c8 = 2;
}

// FUNCTION: 0x00165940
// (esc5: `and esp,-8; push ecx` = R7b provider frame: its four callees all need an 8-aligned stack, so it realigns
// once for them; the harness calls it through an address-taken helper because the game's caller 0x167F50 is unaligned)
void CFlowPartState::Update(float dt)
{
    if (g_game.IsShowingReplay()) {
        if (m_31)
            UpdateReplay(dt);
        else
            Func_1659A0(dt);
    } else {
        Func_165FA0(dt);
    }
}

// CFlowTimer::Start (0x15D090, camera/C_vt_003AA0C4.cpp) as LTCG inlines it into 0x165FA0 and 0x1662A0.
static __forceinline void FlowTimerStart(CFlowTimer *t, int mode, int i170, float f168, int i174, int i180)
{
    t->i180 = i180;
    t->i170 = i170;
    t->i174 = i174;
    t->mode = mode;
    t->f168 = f168;
    switch (mode) {
    case 0:
        t->f164 = *(float *)(t->owner + 0xC28);
        break;
    case 1:
        t->f164 = *(float *)(t->owner + 0xC2C);
        break;
    case 2:
        t->f164 = 0.0f;
        t->f16C = 0.0f;
        break;
    }
    CPlayerFlow *o = (CPlayerFlow *)t->owner;
    o->m_flags &= ~(1ui64 << i170);
    o = (CPlayerFlow *)t->owner;
    if (o->m_c44)
        o->m_states[10]->Enter(o->m_context);
    o->m_flags |= PLAYERFLOW_FLAG_400;
}

// The route the followed car's driver is on (driver+0x18C4 -> +4): 10-byte nodes, a count and a loop flag.
struct CFlowRoute
{
    char           pad00[8];
    unsigned char *nodes;               // +0x08 10 bytes each; byte 3 & 7 is the node type
    unsigned short count;               // +0x0C
    bool           loops;               // +0x0E
};

// Looks `ahead` route nodes on from `idx` for a type-5 node (stops at the end of an open route).
static __forceinline bool FlowRouteHasType5(CFlowRoute *r, unsigned short idx, unsigned short ahead)
{
    do {
        ahead--;
        if ((r->nodes[idx * 10 + 3] & 7) == 5)
            return true;
        idx++;
        if (idx >= r->count) {
            if (!r->loops)
                return false;
            idx = 0;
        }
    } while (ahead != 0);
    return false;
}

typedef int (__fastcall *PFN_FlowSessionInt)(void *);         // this=ECX
static __forceinline int FlowSessionInt(void *obj, int offset)
{
    return (*(PFN_FlowSessionInt *)(*(char **)obj + offset))(obj);
}

// FlowTimerStart for a timer whose +0x170 (the sub-state being left) the caller has already set.
static __forceinline void FlowTimerRestart(CFlowTimer *t, int mode, float f168, int i174, int i180)
{
    t->i180 = i180;
    t->i174 = i174;
    t->mode = mode;
    t->f168 = f168;
    switch (mode) {
    case 0:
        t->f164 = *(float *)(t->owner + 0xC28);
        break;
    case 1:
        t->f164 = *(float *)(t->owner + 0xC2C);
        break;
    case 2:
        t->f164 = 0.0f;
        t->f16C = 0.0f;
        break;
    }
    CPlayerFlow *o = (CPlayerFlow *)t->owner;
    o->m_flags &= ~(1ui64 << t->i170);
    o = (CPlayerFlow *)t->owner;
    if (o->m_c44)
        o->m_states[10]->Enter(o->m_context);
    o->m_flags |= PLAYERFLOW_FLAG_400;
}

struct CFlowObj60
{
    char pad00[4];
    unsigned short m_04;                // +0x04
};
struct CFlowCbObj
{
    char pad00[0x60];
    CFlowObj60 *m_60;                   // +0x60
};
bool FlowKindCallback(CFlowCbObj *obj, bool *out);

// FUNCTION: 0x001659a0 ?Func_1659A0@CFlowPartState@@QAEXM@Z
// h3g MATCH (18 -> 0): 0x1654F0 takes the entry as its last parameter (18 -> 8); the m_2C == 3 and == 2 blocks written
// out twice plus m_1C read into a local (8 -> 0; either half alone 8, also with a shared inline helper).
// h1k 157 -> 18: the pose copy is FlowSnapCopy(dst, src) (149); two of the early exits repeat `m_18 = dt + m_18; return;`
// instead of `goto done` (118: with only two uses of dt it stays a memory operand, with more it lives in XMM5 as in the
// game; exits 1+2, 2+3 or 3+4 score alike, one alone 149-181, all 489); the world block is CWorldStream::ReadyB on
// g_worldStreams[stream] with a named index (98); the first timer start stores the sub-state through the flow and
// reads it back through the timer (24); `built` is set before f (18). Left: EAX/ECX at the StartShot call (+0x108; 9
// forms of the entry expression all 18) and the tail `addss xmm5,[esi+0x18]` (ours loads m_18 first; 12 forms of the
// sum: += / dt += / inline helper / step local / exposed dt all 18). The notes below are older.
// Replay-free live flow, camera cut logic (this=ESI, dt on the stack, ret 4): notes in g_game which flow
// states the player saw, then (first frame) starts the entry's shot, or (the shot's clock ran out, a fast
// car) re-aims at it, or (a car close to the camera) builds a quick cut; the new shot is checked against
// the world with a segment cast (the check flags the object kinds that block it) and installed with a
// timer blend.
// esc471: built everywhere. It used to cost Update 0x165940 its match (this arrived in EBX, game ESI): the cause
// was the harness CShotTree::Cast stand-in taking its `this` in ESI (game EDI), so s->m_tree claimed ESI; with
// the stand-in fixed (race_001.timer.cpp) this is in ESI, Update stays MATCH, 234 -> 163. Frame (and esp,-16; sub esp,0x118), prologue, the g_game notes, the three
// shot arms and the section lookup follow the disassembly; the rest of the diff is the EBX/ESI swap
// cascading (the game keeps `best` in EBX). Tried: if/goto form of the session test, `0.0f >= m_1C`
// compare form, `best` declared at the top (no change to the register homes).
// w23a 163 -> 157: the section test is `(*slot)->m_kind == 2 && *slot` (the game keeps the null test AFTER the
// dereference: `cmp [ecx],2 / jne / test ecx,ecx / je`; a local `s` makes the compiler drop it, re-reading the
// slot keeps it). Left (all tried or read from the diff): the game holds dt in XMM5 from entry (loaded before the
// m_18 test, reloaded after Build2 and at the tail: `movss xmm5,[ebp+8] ... addss xmm5,[esi+0x18]`), ours folds
// [ebp+8] into subss/addss (a `float step = dt` local changes nothing); the m_20 == 0 arm in the game is NOT
// tail-merged with the other arm (its own `mov eax,[c20]; mov ecx,[c24]; or eax,0x400` tail, i170 re-read from
// [edi+0xa90] for the shift count; reading it through `o->m_timer.i170` un-merges the arms but costs 41);
// the stream pointer is `lea edi,[eax+0x7397c8]` (eax = index * 0x1CC) in the game, ours imul/add in EDI.
void CFlowPartState::Func_1659A0(float dt)
{
    CONV_STACK(dt);
    CFlowEntry *best;
    bool flag = true;
    void *mode = *(void **)((char *)g_session + 0x1B8);
    if (g_fe_5A3759) {
        if (FlowSessionInt(mode, 0x94) != 3) {
            flag = false;
            goto noted;
        }
    } else if ((void *)g_session == (void *)&g_game.crashSetup2P) {
        flag = false;
        goto noted;
    }
    // The two sub-states repeat the same block (h3g: written once with ||, the tail's addss loads m_18 first).
    if (m_2C == 3) {
        if (m_flow->m_flags & PLAYERFLOW_FLAG_400) {
            float p = m_flow->m_timer.Progress();
            if (p > g_k3A69B4 && g_k3A5600 > p)
                g_game.b2E21D = true;
            else
                g_game.b2E21E = true;
        }
    } else if (m_2C == 2) {
        if (m_flow->m_flags & PLAYERFLOW_FLAG_400) {
            float p = m_flow->m_timer.Progress();
            if (p > g_k3A69B4 && g_k3A5600 > p)
                g_game.b2E21D = true;
            else
                g_game.b2E21E = true;
        }
    }
noted:
    if (!(g_game.flag && *(bool *)&g_app) && !(m_flow->m_flags & PLAYERFLOW_FLAG_400))
        g_game.b2E21E = true;
    CFlowRecord *rec = m_record;
    char *car = (char *)rec->m_entries[rec->m_cur].m_car;
    float f = 0.0f;
    bool built = false;
    float left = m_1C;
    m_1C = left - dt;
    CFlowSnapshot snap;
    if (m_18 == 0.0f) {
        FlowStartShot(this, (CMatrix *)&snap, &rec->m_entries[rec->m_cur]);
        m_1C = g_k3A2D50;
        m_2C = 1;
        f = 0.5f;
    } else if (!(*(bool *)(car + 0x4AC6) || *(float *)(car + 0x3A74) > 0.0f)) {
        if (!(0.0f >= m_1C)) {
            m_18 = dt + m_18;
            return;
        }
        best = FlowFastestEntry(rec);
        if (best) {
            Func_1655A0((CCamRig *)&snap, (CRigOwner *)best);
            float c = ClampF(*(float *)((char *)best + 0x54) * 1.5f, g_k3A55F8, 1.5f);
            m_1C = c;
            m_2C = 3;
            float k = flag ? 1.0f : 0.3f;
            f = k;
            m_1C = m_1C + k;
        } else {
            if (!(m_18 > g_k3A7F34) || m_2C == 4) {
                m_18 = dt + m_18;
                return;
            }
            CFlowNode *n = rec->Func_164920();
            if (!n)
                goto done;
            snap.Build(this, rec->BestLeaf(n));
            m_1C = 5.0f;
            f = 1.0f;
            m_2C = 4;
        }
    } else {
        if (m_2C != 2) {
            if (m_2C != 1) {
                snap.Build2(this, (CFlowLeaf *)&rec->m_entries[rec->m_cur]);
                built = true;
                f = 0.5f;
            }
            m_1C = 0.5f;
            m_2C = 2;
        }
        m_1C = 0.5f;
        if (!built)
            goto done;
    }
    {
        int stream = m_28;
        CVec4 seg[2];
        seg[0] = *(CVec4 *)((char *)m_flow + 0x280);
        seg[1] = *(CVec4 *)(snap.data + 0x70);
        int slot = WorldSectionAt(&g_worldStreams[stream], &seg[0]);
        bool hit = false;
        SStreamBlock *block = g_worldStreams[stream].ReadyB(slot);
        if (block) {
            ((CShotTree *)block->m_A0)->Cast(seg, (bool (*)(CShotPick *, float *))FlowKindCallback, (float *)&hit);
            if (hit) {
                m_flow->m_c46 = true;
                FlowSnapCopy((char *)m_540 + 0x10, &snap);
                goto shot;
            }
        }
        if (m_20 == 0) {
            FlowSnapCopy((char *)m_540 + 0x10, &snap);
            CPlayerFlow *flow = m_flow;
            flow->m_timer.i170 = flow->m_c40;
            FlowTimerRestart(&flow->m_timer, 1, f, 6, 0);
        } else {
            FlowSnapCopy((char *)m_flow + 0x740, (CFlowSnapshot *)((char *)m_540 + 0x10));
            m_flow->m_flags = 0x80;
            FlowSnapCopy((char *)m_540 + 0x10, &snap);
            FlowTimerStart(&m_flow->m_timer, 1, 7, f, 6, 1);
        }
    }
shot:
    m_20 = m_20 + 1;
done:
    m_18 = dt + m_18;
}

// FUNCTION: 0x00165ef0
// Callback: flags *out unless the object is one of the excluded kinds.
bool FlowKindCallback(CFlowCbObj *obj, bool *out)
{
    CFlowObj60 *c0 = obj->m_60;
    unsigned kind = c0->m_04 & 0xFF;
    if (kind != 0x22) {
        if (kind == 0x23 || kind == 0x24 || (kind == 0x20)) {
            return true;
        }
    } else {
        return true;
    }
    if (!(c0->m_04 & 0xC00)) {
        *out = true;
    }
    return true;
}

// FUNCTION: 0x00165f30
// Replay flow: when the clock is at zero, picks the heaviest leaf and switches the flow to
// sub-state 6 (this=EBX).
void CFlowPartState::UpdateReplay(float dt)
{
    CONV_ALIGN_NEED();                  // R7b: Update (0x165940) realigns as a provider of 4 NEED callees
    if (m_18 == 0.0f) {
        CFlowNode *n = m_record->Func_164920();
        if (n) {
            CFlowLeaf *leaf = m_record->BestLeaf(n);
            CFlowSnapshot snap;
            CFlowSnapshot *shot = &snap;        // the game reuses Build's EDI (esc128)
            shot->Build(this, leaf);
            FlowSnapCopy((char *)m_540 + 0x10, shot);
            m_flow->Func_167CE0(6);
        }
    }
    m_18 = dt + m_18;
}

// FUNCTION: 0x00165fa0
// h1k 30 -> MATCH: the pose copy is FlowSnapCopy(dst, src), source last (30 -> 16), and 0x162440's slot argument goes
// through an `int slot` local (16 -> 0; a driver or car local 3, a signed char local 16).
// History (f38z (30 holds): in both off blocks the game loads a pointer and its field into ONE register (`mov eax,[edi+0xc]; mov eax,[eax+0xc20]`; `mov eax,[edx+eax+0x320]`), ours puts the pointer in a second one, which shifts every later EAX/ECX/EDX pick; same code from a `CPlayerFlow *flow` local, a 64-bit flags local, a `cam` local, nested ifs, `== 0`, a state local; worse: the key context named before the if 46, `&pos` reused for it 70, an unsigned cast of the flags 57. Older: convention, frame and calls agree; esc148 165 -> 63: the route helper's counter is `unsigned short` (a `short` counter gives `dec edx`, the game's ClearAhead copy `add edx,0xffff`), which also fixed the ESI-held 6; esc345 63 -> 32: FlowTimerStart stores in the game's order (i180, i170, i174, mode), the route and car-slot expressions written inline in the calls (right-to-left argument evaluation reads idx / the slot first) and the key position as a `const CVec4 &pos` local; left: EAX/ECX/EDX choice in the m_2C != 5 block (+0xDC..+0x127) and the m_flow+0x740 load hoisted above the float at +0x1C5; tried: idx read into a local before the route (no change), a cur snapshot pointer local (no change); the route helper must be __forceinline (a plain inline stays out of line and costs Update 0x165940 its match); not yet tried: m_2C stores through a local state, reordering the 6 branches; f5b (30, no change): a `char *cam = m_540` local for the +0xB4 read and the +0x10 Apply (the game holds m_540 in EAX and makes `this` with `lea ecx,[eax+0x10]`, ours loads it into ECX and adds). The m_2C != 5 block is one step off in the EAX/ECX/EDX order from its first load (game eax,eax / ecx,al / edx / eax,ecx; ours edx,eax / eax,cl / ecx / edx,eax): a value named before its use shifts that order (0x195490, f5b), not found here)
// Live (non-replay) flow (this=EDI, dt on the stack, ret 4). On the first frame it frames the record's
// current entry (sub-state 6); later, once the clock has run out, a check of the camera may switch to 6
// again. When the followed car is off the camera's key track (or the camera says so) it switches to the
// hold state 5 for 1.5 s; in state 5, when the car's route reaches a type-5 node, it starts the flow's
// timer blend (mode 1, 1 s) from the current pose into a pose 5 units wider and enters sub-state 10.
void CFlowPartState::Func_165FA0(float dt)
{
    if (m_18 == 0.0f) {
        CFlowSnapshot snap;
        int ctl;
        PickShot(this, &snap, &ctl, &m_record->m_entries[m_record->m_cur], 0, false);
        snap.Func_1664E0(this);
        m_2C = 6;
        m_1C = 0.0f;
        FlowSnapCopy((char *)m_540 + 0x10, &snap);
        m_flow->Func_167CE0(6);
    } else if (m_1C <= 0.0f && Func_1662A0(m_540)) {
        m_2C = 6;
    }
    const CVec4 &pos = *(const CVec4 *)((char *)m_context + 0x30);
    int slot = m_record->m_entries[m_record->m_cur].m_car->m_driver->m_19BC;
    if (Func_162440(pos, slot))
        m_30 = true;
    if (m_2C != 5) {
        if (!(m_flow->m_flags & PLAYERFLOW_FLAG_400) &&
            (*((bool *)m_540 + 0x1E0) || !Func_166C30((CKeyCtx *)((char *)m_context + 0x30)))) {
            *(int *)((char *)m_540 + 0xDC) = 3;
            *(int *)((char *)m_540 + 0xD8) = 1;
            m_2C = 5;
            m_1C = 1.5f;
            *((bool *)this + 0x32) = false;
        }
        if (m_2C != 5)
            goto done;
    }
    if (!*((bool *)this + 0x32)) {
        char *driver = (char *)m_record->m_entries[m_record->m_cur].m_car->m_driver;
        if (FlowRouteHasType5(*(CFlowRoute **)(*(char **)(driver + 0x18C4) + 4), *(unsigned short *)(driver + 0x18C8), 1)) {
            CFlowSnapshot snap;
            FlowSnapCopy(&snap, (CFlowSnapshot *)((char *)m_540 + 0x10));
            *(float *)(snap.data + 0x74) = 5.0f - *(float *)((char *)m_540 + 0xB4) + *(float *)(snap.data + 0x74);
            FlowSnapCopy((char *)m_flow + 0x740, (CFlowSnapshot *)((char *)m_540 + 0x10));
            FlowSnapCopy((char *)m_540 + 0x10, &snap);
            m_flow->m_flags = 0x80;
            FlowTimerStart(&m_flow->m_timer, 1, 7, 1.0f, 6, 0);
            m_1C = 1.5f;
            *((bool *)this + 0x32) = true;
        }
    }
done:
    m_1C = m_1C - dt;
    m_18 = dt + m_18;
}

#define FLOWSNAP_F(s, off) (*(float *)((s)->data + (off)))

// The flow owner's shot (the owner is CFlowPartState::m_context) as the frustum set-up reads it.
struct CFlowTangent
{
    float m_tan;                        // tangent of a half view angle
};
struct CFlowKeyWindow
{
    char  pad00[0x68];
    CVec2 m_half;                       // +0x68 tangents of the half view angles
};
struct CFlowShotView
{
    char            pad00[0x58];
    CFlowKeyWindow *m_window;           // +0x58
    char            pad5C[0x74 - 0x5C];
    float           m_aspect;           // +0x74
    char            pad78[0x84 - 0x78];
    float           m_near;             // +0x84
    float           m_far;              // +0x88
};
struct CFlowOwner
{
    char           pad00[0x40];
    CFlowShotView *m_shot;              // +0x40
};

// Func_166DA0's sphere-tree path (b false) as the game inlines it into 0x1664E0 (a true) and 0x1662A0
// (a false); the out-of-line 0x166DA0 is only called from 0x166790.
// h1k: the owner is read again into a local after the branch (the game's `mov eax,ecx` copy of the shot pointer in
// 0x1664E0; reading the shot itself into a local 17, no local 21), and the key's horizontal tangent is copied as a
// struct (integer copy, and the shot is read twice, in 0x1662A0; a float copy goes through XMM0: 35-72).
static __forceinline float FlowSnapWeight(CFlowPartState *part, CFlowSnapshot *snap, bool a)
{
    CVec2 offset(0.0f, 0.0f);
    CFrustumPlanes planes;
    CVec2 window;
    float x, y;
    if (a) {
        float half = FLOWSNAP_F(snap, 0xB8) * 0.5f;
        float rad = half * g_k3A1248;
        x = Tan(rad);
        window.x = x;
        y = x / ((const CFlowOwner *)part->m_context)->m_shot->m_aspect;
    } else {
        const CVec2 &half = ((const CFlowOwner *)part->m_context)->m_shot->m_window->m_half;
        *(CFlowTangent *)&window.x = *(const CFlowTangent *)&half.x;
        y = half.y;
    }
    window.y = y * krFlowWindowShare;
    const CFlowOwner *owner = (const CFlowOwner *)part->m_context;
    BuildFrustumPlanes(&planes, *(CMatrix *)(snap->data + 0x40), window, offset, owner->m_shot->m_near, owner->m_shot->m_far);
    return part->m_record->Func_164C80((const CVec4 *)&planes, snap->data + 0x70);
}

// PickShot for the other candidate: reads the current entry (+0x94 of the camera block) in the argument list. Handing
// the entry over by value rotates the next registers (score 9).
static __forceinline int PickOtherShot(CFlowPartState *part, CFlowSnapshot *snap, float *ctl, void *p)
{
    return part->Func_1666A0(snap, ctl, *(CFlowEntry **)((char *)p + 0x94), 1, false);
}

// MVP-only (match cost, not a runtime reason): harness-visible, this body costs Update 0x165940 its match.
// With it, 0x165FA0 takes `this` in EAX and copies it to EDI instead of arriving in EDI directly (Update's
// `mov edi,esi` goes). Bisected in mvploop79 (build/agent_mvploop79/h3-h13): a stub of 0x1662A0 that calls
// both 0x166C30 and 0x166D60 is enough to flip it, one of them alone is not; real 0x1664E0 and the int
// return of 0x1666A0 don't matter; tried: no driver calls of 0x166C30/0x166D60, no `cur` local, the timer
// start as an inline helper. The harness keeps the stand-in in harness/race/race_001.standins.cpp.
// esc60: the cause is this body's own entry. The game keeps p (EBX) and cur = p+0x10 (EDI) apart and reuses
// ESI for the flow owner in the inlined FlowTimerStart, so `this` arrives in EAX and is copied to ESI. Ours
// folds p into cur (`add ebx,0x10`), so EDI stays free and `this` arrives directly in EDI. 0x165FA0 then
// forwards its `this` to an EDI parameter and copies it (R3f). A struct view of p (snapshot members at
// +0x10/+0xF0) did not stop the folding. build/agent_esc60/r1.
// p574: also tried reading p+0x94 (the entry) into a local first thing, as the game loads p (`mov ebx,[ebp+8]`)
// first: same fold (`add ebx,0x10`), 18/41. build/agent_p574/r1.
// FUNCTION: 0x001662a0 ?Func_1662A0@CFlowPartState@@QAE_NPAX@Z
// h1k 91 -> MATCH: the owner local in FlowSnapWeight (91 -> 52), the tangent as a struct copy (-> 29), the weight in its
// own local with the +0x1E0 byte read before it is stored to `score` (-> 21), FlowSnapCopy(dst, src) (-> 9),
// PickOtherShot reading the entry itself (-> 0).
// History (esc471 built everywhere, 91, Update 0x165940 stays MATCH (with 0x1659A0's Cast stand-in fixed); conv SAME (this=EAX); older note: this=EDI direct (game EAX copied to ESI), p in ESI/cur in EBX (game EBX/EDI))
// Re-frame test once the part's clock has run out (this=EAX, p = the part's camera block on the stack,
// ret 4): scores the current shot, builds the best other candidate and switches to it when it scores
// more than 1.25x better or the current one is no longer usable (the camera asks for it, or in sub-state
// 6 the car left its key track). A first-choice candidate with no blend pending is taken outright;
// otherwise the flow blends to it over 0.75 s (timer mode 1, sub-state 10).
bool CFlowPartState::Func_1662A0(void *p)
{
    CONV_STACK(p);
    CFlowSnapshot *cur = (CFlowSnapshot *)((char *)p + 0x10);
    float now = FlowSnapWeight(this, cur, false);
    CFlowSnapshot snap;
    FlowSnapCopy(&snap, cur);
    float score;
    int r = PickOtherShot(this, &snap, &score, p);
    if (!r)
        return false;
    float weight = snap.Func_1664E0(this);
    bool asked = *((bool *)p + 0x1E0);
    score = weight;
    bool force = asked ||
                 (m_2C == 6 && (!Func_166C30((CKeyCtx *)((char *)m_context + 0x30)) || Func_166D60((char *)p + 0x80)));
    if (!(score > now * krFlowBetterScore) && !force)
        return false;
    if (r == 1 && *(int *)((char *)p + 0xDC) == 0) {
        FlowSnapCopy((char *)p + 0xF0, &snap);
        *((bool *)p + 0x1E1) = true;
        m_1C = 0.0f;
        return true;
    }
    m_1C = 1.5f;
    FlowSnapCopy((char *)m_flow + 0x740, cur);
    FlowSnapCopy(cur, &snap);
    FlowTimerStart(&m_flow->m_timer, 1, 7, 0.75f, 6, 1);
    return true;
}
#define FLOWPART_CTX(p) (*(char **)((char *)(p)->m_context + 0x40))

// Whether `pos` has left the key track of the record's current car. The slot goes through an int local (the game
// converts it in the register that held the driver).
static __forceinline bool FlowOffTrack(CFlowPartState *part, const CVec4 &pos)
{
    int slot = part->m_record->m_entries[part->m_record->m_cur].m_car->m_driver->m_19BC;
    return Func_162440(pos, slot);
}

// FUNCTION: 0x001664e0
// h1k 42 -> MATCH: FlowOffTrack's int slot (42 -> 17), then FlowSnapWeight's owner local (17 -> 0).
// History (convention (this=EAX copied to EDI, part=EBX), the 1.5/4.5 branch and the calls match; the frame is 0x10 larger (pos and the frustum window don't share a slot), the key ctx (fixed in esc128 with the m_live local as in 0x165750: 87 -> 84) and the pos copy/ok pushes are scheduled earlier; tried: Func_166DA0 call (not inlined: the game inlines it), CVec4 pos init vs .v copy; esc345 70 -> 42: FlowSnapWeight builds the frustum offset as a CVec2 temporary in the BuildFrustumPlanes call (y = x / ctx74 * 0.75 computed after the 0x88/0x84 pushes, and the frame/slot offsets now agree) with ctx read once into a local; left: an EAX/ECX/EDX rotation in the FlowShotSetup argument pushes (the game reads part->m_28 before m_context, ours after) and the game's `mov eax,ecx` copy of ctx; tried: idx/x74 locals in either order, idx local only, (int)ok, a `const CVec4 &` key-position local (all no change), 0x74 via the macro and the rest via ctx (59); the same CVec2-temporary form in the out-of-line Func_166DA0 costs it 31 -> 54, so that copy stays as it is; esc671 (42 holds; 3 min per build): in FlowSnapWeight the game reads +0x88/+0x84 through the `mov eax,ecx` copy and +0x74 through ECX: +0x84/+0x88 via the FLOWPART_CTX macro and +0x74 via the ctx local 62, a second `char *view = ctx` local for +0x84/+0x88 42 (identical code), a local for part->m_context with the +0x40 load written at each use 53; esc672 (42 holds): esc672's pair rule (two adjacent re-reads become a register copy of the local, 0x19A3E0) does not produce this copy. Here the game loads +0x88 and +0x84 through the copy BEFORE the CVec2 temporary is built (`mov eax,ecx; mov edx,[eax+0x88]; mov eax,[eax+0x84]`, the second load in place), ours loads +0x84 after the divide, in place in the ctx register. Tried in FlowSnapWeight: a `view` local from a second FLOWPART_CTX read before or after ctx 42, two `const float &` to the macro's +0x84/+0x88 in either order 42, float locals c88/c84 from the macro or from ctx in either order 42 (all the same code), c88 float local + view 42, two view locals 42, +0x74 through a `const float *` from the macro 42, an int local for +0x88 passed as `*(float *)&n88` + view 45 (both loads early but in ECX/EDX, no copy; 0x1662A0 91 -> 81), both as int locals 66, __assume on the view 50, +0x74 through the macro 59, the macro for both arguments 62 (the temporary is then built before the arguments and +0x40 is re-read))
// Final setup of the chosen shot (this=EAX the snapshot, part on the stack, ret 4): re-runs the shot setup
// in mode 3 from the snapshot's own pose and distances (the near distance widens from 1.5 to 4.5 once the
// part has seen the car leave its key track) and returns the flow weight inside the resulting frustum.
// f9a (42 holds, no build spent): read the diff against the esc345/esc671/esc672 notes; nothing new. The first
// row is also a name rotation: the game converts m_19BC in the register that held the driver pointer
// (`movsx eax,[eax+0x19BC]`), ours takes a fresh one, and the FlowShotSetup pushes inherit the shift.
// f42g (42 holds, no build spent): the ptrcopy MISSING row at +0x157 is the esc671 / esc672 copy. +0x88 / +0x84
// are BuildFrustumPlanes' two by-value floats pushed through GPRs (far first), both loaded through the copy
// before the CVec2 window temporary, +0x74 through the original register after it; no form beyond the notes.
float CFlowSnapshot::Func_1664E0(CFlowPartState *part)
{
    CONV_STACK(part);
    CFlowSnapshotView *snap = (CFlowSnapshotView *)this;
    CMatrix look;
    look = *(const CMatrix *)this;
    NormaliseLook(&look);
    float dist;
    if (part->m_30 || FlowOffTrack(part, *(const CVec4 *)(data + 0x70))) {
        dist = krShotCDistance;
        part->m_30 = true;
    } else {
        dist = 1.5f;
    }
    CFlowKeyLive *live = ((CFlowKeyCar *)snap->m_84->m_car)->m_live;
    bool ok = part->Func_166C90((CKeyCtx *)&live->m_ctx);
    CVec4 pos;
    pos.v = snap->m_pos.v;
    FlowShotSetup(0, &pos, snap->m_fov, (CMatrix *)this, 3, snap->m_84, dist, FLOWSNAP_F(this, 0x9C),
                  FLOWSNAP_F(this, 0xB8), FLOWSNAP_F(this, 0xBC), (CFlowShotCtl *)this, &look,
                  *(int *)(FLOWPART_CTX(part) + 0x74), part->m_28, ok, 0);
    return FlowSnapWeight(part, this, true);
}

// FUNCTION: 0x001666a0
// esc134: the callers reach it through PickShot (a __forceinline wrapper with no aligned object: esc44/esc105),
// which gives Func_166790 e=EAX as in the game; the A-after-chain layout is a `wide` flag set false by the test.
// Picks the distance triple for the part's state (close-ups while the flow is in an early state or
// the replay is showing, wide otherwise) and forwards to Func_166790 (this=EAX, five stack args).
int CFlowPartState::Func_1666A0(CFlowSnapshot *snap, void *ctl, CFlowEntry *e, int a, bool b)
{
    CONV_STACK(snap);
    CONV_STACK(ctl);
    CONV_STACK(e);
    CONV_STACK(a);
    CONV_STACK(b);
    float f1, f2, f3;
    int state = FLOWREC_INT(m_record, 0x1038);
    if (m_30 || state > 5) {
        f1 = krShotCDistance;
        f2 = 14.0f;
        f3 = 45.0f;
    } else {
        bool wide = true;
        if (state < 3 && (g_game.IsShowingReplay() || !FLOWREC_BYTE(m_record, 0x1048)))
            wide = false;
        if (wide) {
            f1 = g_k3A2D50;             // .rdata object 0x3A2D50 (datacheck LIT)
            f2 = 8.0f;
            f3 = 60.0f;
        } else {
            f1 = 1.5f;
            f2 = 6.0f;
            f3 = 60.0f;
        }
    }
    return Func_166790(e, snap, ctl, f1, f2, f3, a, b);
}

struct CFlowKeyRow
{
    char          pad00[3];
    unsigned char m_03;                 // +0x03
    char          pad04[6];
};
struct CFlowKeyTable
{
    char         pad00[8];
    CFlowKeyRow *m_rows;                // +0x08
};
struct CFlowKeyInfo
{
    char           pad00[4];
    CFlowKeyTable *m_table;             // +0x04
};

// FUNCTION: 0x00166790 (f35a 10 -> MATCH: ONE function-scope `int i` counts both loops. The game's scalar slots pair the first
// loop's dead locals with the second loop's: step 0x1c / Abs()'s temporary, idx 0x20 / bestIdx, i 0x24 / the visit counter; with a
// second `int n` VC handed the freed slots out as bestIdx 0x1c, n 0x20, temporary 0x24. The same variable keeps its slot, and the
// other two then fall into the game's places. Not levers (all 10): a named local for the Abs argument (new, `step` or `angle`
// reused), declaration order of best/second/bestIdx/j/sawBad (17 / 22: only the init stores move), n declared outside the for.
// f34a 106 -> 10 (n = today's i): the j step is `if (n >= 8) j--; else j++;` (the game's `jl` goes to the
// j++ block, j-- is the fall-through; `if (n < 8) j++; else j--;` moved the sawBad = true and j++ blocks behind the first return:
// 106 -> 39) and the random pick is the generator's three statements (`a = (a << 16) + (a >> 16); a += b; b += a;`, the game's
// `mov [edi],eax; add eax,ecx; mov ecx,[edi]` re-read of a; the one-expression `int r` form: 39 -> 10). Left: three scalar slots, the
// game has Abs()'s temporary at 0x1c below bestIdx 0x20 and n 0x24 (ours bestIdx 0x1c, n 0x20, the temporary 0x24), and with it the
// reload order `mov ebx,[bestIdx]; mov eax,[n]` at the join. Tried (all 10): the Abs result in a named local inside a nested if,
// `int n` declared before best.
// w48e 193 -> 106: `Abs(180.0f - angle)` for the spin test, the game's x87 fld/fabs/fstp through [esp+0x1c], not
// fabsf; earlier: 299 diff lines; body, calls and frame size agree, esc134: e=EAX now (callers through PickShot), 412 -> 375, the rest is body allocation; earlier: ours took e on the stack (ret 0x20 shape, this=EDI) where the game has e in EAX, which shifts every frame offset; not yet tried: CONV shaping of e, a 1666A0 driver call site with e in a register, R11 vector objects in the callers; esc437 327 -> 195: `pos.v = e->node.m_sphere.v` (one movaps, 269), `CFlowSnapshot *cs = &cand[i]` for both uses and ok[] declared before cand (the game's IV is &cand[i], ours walked +0x70: 195); tried esc437: CFlowShotCtl padded to 0x50 (228), set-up locals closed in a { } block (211); left: stack slots only: our scalar area is 0x10 bigger and ok[] sits at 0x80 before look where the game has it at 0xc0 after look)
// Builds 16 candidate shots of the entry's car, 22.5 degrees apart from 0 (or, with `keep`, 360/17
// degrees apart starting one step past the current shot's angle +0xB0), marks the ones whose key point is
// not a type-5 key, scores those (Func_166DA0; doubled near 180 degrees while the record's +0x1048 is
// set) visiting them 0..8 then 15 down, and applies one to `snap`: the best; with `keep` the best of
// those before the first unusable one if that scores at least as well; when every candidate is usable
// (and the mode is not a 6/3/4/5 one and +0x1048 is clear) a random one. *out = the score;
// returns 0 (none usable), 1 or 2.
int CFlowPartState::Func_166790(CFlowEntry *e, CFlowSnapshot *snap, void *out, float f1, float f2, float f3,
                                int keep, bool b)
{
    CONV_STACK(snap);
    CONV_STACK(out);
    CONV_STACK(f1);
    CONV_STACK(f2);
    CONV_STACK(f3);
    CONV_STACK(keep);
    CONV_STACK(b);
    float angle, step;
    CFlowShotCtl ctl;
    if ((char)keep) {
        ctl.m_look = *(const CMatrix *)snap;
        step = 360.0f / 17.0f;
        angle = *(float *)(snap->data + 0xB0) + step;
    } else {
        ((CCamCtl *)&ctl)->Select((CShotSubject *)e->m_car);
        angle = 0.0f;
        step = 22.5f;
    }
    CMatrix look;
    look = ctl.m_look;
    NormaliseLook(&look);
    bool noneOk = true;
    bool allOk = true;
    bool ok[16];
    CFlowSnapshot cand[16];
    int i;                              // one counter for both loops (f35a: the game's slot 0x24 holds both)
    for (i = 0; i < 16; i++) {
        CFlowSnapshot *cs = &cand[i];
        CVec4 pos;
        pos.v = e->node.m_sphere.v;     // esc437: one movaps copy, as the game
        FlowShotSetup(0, &pos, angle, (CMatrix *)cs, 4, e, f1, f2, f3, 0.0f, &ctl, &look,
                      *(int *)(*(char **)((char *)m_context + 0x40) + 0x74), m_28, 1, 1);
        CFlowDriver *d = m_record->m_entries[m_record->m_cur].m_car->m_driver;
        unsigned short idx = d->m_18C8;
        bool good = (7 & ((CFlowKeyInfo *)KeyLookup(idx, d->m_18C4, &idx, (CKeyCtx *)(cs->data + 0x70)))
                             ->m_table->m_rows[idx].m_03) != 5;
        ok[i] = good;
        if (good)
            noneOk = false;
        else
            allOk = false;
        angle += step;
    }
    float best = 0.0f;
    float second = 0.0f;
    int bestIdx = 0;
    int secondIdx = 0;
    int j = 0;
    bool sawBad = false;
    for (i = 0; i < 16; i++) {
        if (ok[j]) {
            float s = Func_166DA0(true, &cand[j], b);
            if (FLOWREC_BYTE(m_record, 0x1048) && Abs(180.0f - *(float *)(cand[j].data + 0xB0)) <= g_k3A795C)
                s *= 2.0f;
            if (s > best) {
                bestIdx = j;
                best = s;
            }
            if (!sawBad && s > second) {
                secondIdx = j;
                second = s;
            }
        } else {
            sawBad = true;
        }
        if (i == 8) {
            j = 16;
            sawBad = false;
        }
        if (i >= 8)
            j--;
        else
            j++;
    }
    if (noneOk) {
        FlowSnapCopy(snap, &cand[bestIdx]);
        *(float *)out = best;
        return 0;
    }
    if ((char)keep) {
        if (best > second) {
            FlowSnapCopy(snap, &cand[bestIdx]);
            *(float *)out = best;
            return 2;
        }
        FlowSnapCopy(snap, &cand[secondIdx]);
        *(float *)out = second;
        return 1;
    }
    if (allOk) {
        CLink *cur = g_game.current;
        CB3GameMode *mode;
        if ((cur == 0 || (mode = cur->mode) == 0 ||
             (mode->V36() != 6 && mode->V37() != 3 && mode->V37() != 4 && mode->V37() != 5)) &&
            !FLOWREC_BYTE(m_record, 0x1048)) {
            m_magicA = (m_magicA << 16) + ((int)m_magicA >> 16);
            m_magicA += m_magicB;
            m_magicB += m_magicA;
            FlowSnapCopy(snap, &cand[m_magicA & 15]);
            *(float *)out = best;
            return 1;
        }
        FlowSnapCopy(snap, &cand[bestIdx]);
        *(float *)out = best;
        return 1;
    }
    FlowSnapCopy(snap, &cand[bestIdx]);
    *(float *)out = best;
    return 2;
}

// FUNCTION: 0x00166c30
bool CFlowPartState::Func_166C30(CKeyCtx *ctx)
{
    unsigned short idx = m_record->m_entries[m_record->m_cur].m_car->m_driver->m_18C8;
    return (7 & ((CFlowKeyInfo *)KeyLookup(idx, m_record->m_entries[m_record->m_cur].m_car->m_driver->m_18C4, &idx, ctx))->m_table->m_rows[idx].m_03) != 5 ? true : false;
}

// Views for 0x166C90: the key table behind a KeyLookup handle also carries the point indices (+0x00)
// and one 10-byte row per key (+0x08) whose bytes +4/+5 are 0xFF while the key is unused.
struct CFlowKeyRow2
{
    char          pad00[4];
    unsigned char m_04;                 // +0x04
    unsigned char m_05;                 // +0x05
    char          pad06[4];
};
struct CFlowKeyTable2
{
    unsigned short *m_idx;              // +0x00
    int             pad04;
    CFlowKeyRow2   *m_rows;             // +0x08
};
struct CFlowKeyInfo2
{
    char            pad00[4];
    CFlowKeyTable2 *m_table;            // +0x04
};
struct CKeyCtxY
{
    char  pad00[4];
    float m_y;                          // +0x04
};

// True while the car is not more than 3 units above key `idx` (BlendKeys 0x163440 written out for the row's second
// point, t = 0).
// esc688: `static __forceinline`. As a plain `static inline` the whole-program link kept the blend out of line, which
// moved Func_166C90's ctx from ESI to EDI and cost its callers 0x1655A0 / 0x165750 / 0x165840 / 0x165F30 their
// full-link match.
// h3g: the two points go through a CVec4 v[2], as in the matched BlendKeys (28 -> 18).
// i4v: the point table is read again for each point, the first point is stored through a reference.
static __forceinline CVec4 FlowBlendKeys(float t, unsigned short idx, CFlowKeyTable2 *table, int base)
{
    unsigned ia = ((const CKeyPair *)table->m_idx)[idx].k[base], ib = ((const CKeyPair *)table->m_idx)[idx + 1].k[base];
    CVec4 v[2];
    __m128 &first = v[0].v;
    first = ((const CVec4 *)g_pickupState[4])[ia].v;
    v[1] = ((const CVec4 *)g_pickupState[4])[ib];
    return Vec4Add(v[0], Vec4Sub(v[1], v[0]) * t);
}

static __forceinline bool FlowAboveKey(unsigned short idx, CKeyCtx *ctx, CFlowKeyTable2 *table)
{
    bool ok = true;
    const CVec4 &p = FlowBlendKeys(0.0f, idx, table, 1);
    if (g_k3879E4 > ((CKeyCtxY *)ctx)->m_y - p.y)
        ok = false;
    return ok;
}

// FUNCTION: 0x00166c90
// Matches since m8s: the id passed plainly (without the FlowCopy helper) and the key index read back once, volatile, after
// KeyLookup. The notes below are from before. (i4v 18 -> 10: the blended point is bound to a const reference, the point table read per point and v[0] stored through a reference: everything after the KeyLookup call agrees. Left: the driver's +0x18C4 is loaded into EAX and copied to EDX (game: into EDX), about 560 climbed forms of the call and the locals. Before: h18c: info / table / index in array elements, 9 forms, 18;h5a unchanged: KeyLookup without its unused first parameter, idx / table read again (24 forms, 18 or worse); h3g 28 -> 18: FlowBlendKeys' v[2] array puts the two points in the game's XMM
// registers. Left: only the EAX/ECX/EDX step after KeyLookup (game table EDX, idx ECX, row EAX; ours ECX, EAX, EDX).
// About 80 forms of it all 18: info / table / row / rows locals or none, idx copied first or last, the unused test as an
// inline helper, the driver chain written twice, the KeyLookup call in a helper; an int copy of idx 43.
// h1k 63 -> 28: the layout (`mov al,1; jbe; xor al,al` with both early exits on the
// xor) is a bool result inside an inline helper after an early `return false`, and the point table is read before the
// index pair. Left: EAX/ECX/EDX one step off from KeyLookup's result on, and the two points in each other's XMM
// register; about 65 forms of the lerp, the index type, the locals and the compare.
// Older notes: the inlined BlendKeys keeps a in XMM1 and b-a in XMM0 where the game has them swapped, keeps a's address live (extra add), regs after KeyLookup differ, and the false block sits after ret instead of before the join; index pair base now = game ([p+2]/[p+6]); tried: pointer-indexed copy, return !(..), nested if, SPair index (kept), __m128 value copies of a/b-a (worse 69); suspect: Vec4Add/Vec4Sub shape vs the game's operator form, plus the -3 compare written as a bool result; esc343: raw _mm intrinsics with a as an __m128 value (inline or in the helper) put a in XMM0 and drop the extra add but t takes XMM1 / b XMM2 (69); CVec4 value copies + -=/*=/+= (151, integer copies); a `bool ok` result variable with one nested block costs 4 race_001 MATCHes (EBX/ESI pushed); best score 63; tried esc530 (36 differing lines base): the lerp written out in the body (36), `dv = b - a; dv *= t` (39), `(b - a) * t` local (36), Vec4Add operands swapped (38), index/point-base locals (35), `dv += a` (38); the compare as `<` (36), `return !(..)` (40), `>=` (39), a local for the constant (36); goto fail / nested blocks to share the false block (36 each: the false block stays after ret))
// f42j (not landed, small): the game loads BOTH key indices before the first point (`movzx ecx,[edx+2]; movzx
// edx,[edx+6]; shl; movaps; shl; movaps`), ours index / point / index / point with a dead `add eax,edx`. A copy of
// the inline with the indices as locals first (`unsigned ia = idx[0].k[base], ib = idx[1].k[base]; pts[ia] ..`)
// scores 59 (SPair form), 63 with unsigned short locals or references to the points, 64 with cameratuning.cpp's
// `k = base + i * 2` body or a named `d` product. The shared-epilogue / false-block layout was not retried.
// True while the current car is not more than 3 units above the key point it is on (this=EAX,
// ctx=ESI; false for keys that are unused).
bool CFlowPartState::Func_166C90(CKeyCtx *ctx)
{
    CFlowDriver *d;
    d = m_record->m_entries[m_record->m_cur].m_car->m_driver;
    unsigned short idx = d->m_18C8;
    CFlowKeyInfo2 *info = (CFlowKeyInfo2 *)KeyLookup(idx, d->m_18C4, &idx, ctx);
    CFlowKeyTable2 *table = info->m_table;
    // m8s: read once and volatile: then ctx keeps ESI and the rows EDI. About 90 plain forms leave them exchanged (ctx in EDI
    // also costs the callers their match) or copy the driver's +0x18C4 through EAX (10).
    unsigned short key = *(MATCH_VOLATILE unsigned short *)&idx;
    if (table->m_rows[key].m_04 == 0xFF || table->m_rows[key].m_05 == 0xFF)
        return false;
    return FlowAboveKey(key, ctx, table);
}

// FUNCTION: 0x00166d60
// (mvploop79: matched once it returns 0x162440's bool, which 0x1662A0 tests; as a void the byte arg landed in ECX)
bool CFlowPartState::Func_166D60(void *p)
{
    int c = m_record->m_entries[m_record->m_cur].m_car->m_driver->m_19BC;
    return Func_162440(*(const CVec4 *)p, c);
}

struct __declspec(align(16)) AlignedPlanes
{
    CFrustumPlanes m_p;
};

// FUNCTION: 0x00166da0 (esc677 MATCH 31 -> 0: harness with the REAL BuildFrustumPlanes (race_001.geometry.cpp) 31 -> 2 = the ltcgfull score, then the two CVec2 arguments in geometry.cpp's corrected roles (window = the tan vector on the stack, offset = the zero vector in EDX; same values in the same registers, the two slots swap) 2 -> 0. History: esc314 37 -> 31: the BuildFrustumPlanes stand-in homes cam=ECX/window=EDX with a pinned __fastcall sink (esc293), so the call set-up now agrees; left: the Tan input/output temps sit 4 lower than the game's (game: tan out = offset.x slot) and y*0.75 is scheduled before the near/far loads (game after); no help from g_k3A55F8 (36), the y store inside the argument list via a forceinline helper (31), near/far locals (36); esc203 110 -> 37: BuildFrustumPlanes stand-in out on the stack (45) and offset.x stored in each arm (37); left: the stand-in still takes window=EAX/cam=ECX (game cam=ECX/window=EDX) so the call set-up differs, the Tan temp/offset.x slots; y * g_k3A55F8 (the game's object) costs 5 in the harness (opaque load not folded into mulss); earlier: frame/branch shape matches but part arrives in EDX (copied to EDI) and the planes address is kept in ESI, the original has part=ESI direct and re-lea of the planes address at each use; 0.5/0.0174533 products also stay separate there; tried: CFlowSnapshot member vs CFlowPartState member, aligned wrapper vs dead CVec4, separate fov multiplies, CVec2 pointer read)
// Builds the view frustum for a snapshot (field of view from +0xB8, or the key's own window when `a`
// is false) and returns the flow weight of the entries inside it: through the step callback when
// `b`, else through the sphere-tree query (this=ECX the snapshot, part=ESI, a=AL, b on the stack, ret 4).
float CFlowPartState::Func_166DA0(bool a, CFlowSnapshot *snap, bool b)
{
    CONV_STACK(b);
    CFlowPartState *part = this;
    CVec2 offset(0.0f, 0.0f);           // no shift off the view axis (the EDX argument)
    CVec2 window;                       // half extents: tan(fov / 2), and that over the aspect ratio
    FlowAlign16();
    CFrustumPlanes planes;
    float y;
    if (a) {
        float half = *(float *)(snap->data + 0xB8) * 0.5f;
        float rad = half * g_k3A1248;
        window.x = Tan(rad);
        y = window.x / *(float *)(FLOWPART_CTX(part) + 0x74);
    } else {
        char *m = *(char **)(FLOWPART_CTX(part) + 0x58);
        CVec2 *p = (CVec2 *)(m + 0x68);
        window.x = p->x;
        y = p->y;
    }
    window.y = y * krFlowWindowShare;               // the game reads g_k3A55F8; the opaque harness object costs 5 (esc203)
    BuildFrustumPlanes(&planes, *(CMatrix *)(snap->data + 0x40), window, offset, *(float *)(FLOWPART_CTX(part) + 0x84),
                       *(float *)(FLOWPART_CTX(part) + 0x88));
    if (b) {
        float acc = 0.0f;
        FlowTreeQuery(part->m_record, (const CVec4 *)&planes, (SphereQueryFn)FlowStepCallback, &acc);
        return acc;
    }
    return part->m_record->Func_164C80((const CVec4 *)&planes, snap->data + 0x70);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
