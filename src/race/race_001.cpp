// Race flow: per-player flow record and part state (config/tu_split.csv tu 448, 0x163DF0-0x166EB0).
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

int g_3F7278 = -1;      // 0x003F7278

// Link-only escape (p572): the game reloads g_hudCarCount inside loops with stores through pointers; the harness
// escapes it, the final link (extern resolved to the data blob) did not. Discardable COMDAT, removed by /OPT:REF.
__declspec(selectany) void *volatile g_linkEscapeFlow[] = { &g_hudCarCount };

// FUNCTION: 0x00164040
void CFlowRecord::ForCars()
{
    for (int i = 0; i < g_hudCarCount; i++) {
        CFlowCar *car = g_flowCars[i];
        if (car->m_slot == m_slot)
            Func_164080(car);
    }
}

// FUNCTION: 0x001648c0
// Returns the leaf with the largest weight below `n` (a leaf node returns its own).
CFlowLeaf *CFlowRecord::BestLeaf(CFlowNode *n)
{
    if (n->m_numChildren == 0)
        return n->m_leaf;
    float best = 0.0f;
    CFlowLeaf *result = 0;
    SListLink *p = n->m_children.m_next;
    while (p != &n->m_children) {
        CFlowNode *child = (CFlowNode *)((char *)p - 0x14);
        p = p->m_next;
        CFlowLeaf *l = BestLeaf(child);
        if (l->m_60 > best) {
            result = l;
            best = l->m_60;
        }
    }
    return result;
}

// FUNCTION: 0x00164a60
// Sums the weights below `n` into n's leaf accumulator.
float CFlowRecord::SumWeights(CFlowNode *n)
{
    if (n->m_numChildren == 0)
        return n->m_leaf->m_60;
    float sum = 0.0f;
    SListLink *p = n->m_children.m_next;
    while (p != &n->m_children) {
        CFlowNode *child = (CFlowNode *)((char *)p - 0x14);
        p = p->m_next;
        sum = SumWeights(child) + sum;
    }
    n->m_leaf->m_00 = sum;
    return sum;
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

// FUNCTION: 0x00164c30
// Callback: adds one flow step to *out.
bool FlowStepCallback(CFlowMsgSrc *src, int msg, CFlowMsgArg *arg, float *out)
{
    if (msg == 2) {
        *out = *out + 1.0f;
        return true;
    }
    *out = arg->m_20 / (src->m_0C * 2.0f) + *out;
    return true;
}

// FUNCTION: 0x001650d0
// Detaches every sphere-tree entry that isn't kept and empties the record (this=EDI).
void CFlowRecord::Clear()
{
    for (int i = 0; i < m_numEntries; i++) {
        CFlowEntry *e = &m_entries[i];
        if (!e->m_keep) {
            if (e->node.m_parent)
                RemoveChild(&e->node);
            else
                e->node.m_link.Unlink();
            e->node.m_link.m_prev = 0;
            e->node.m_link.m_next = 0;
            e->node.m_dirtyLink.m_prev = 0;
            e->node.m_dirtyLink.m_next = 0;
        }
    }
    m_1049 = false;
    m_1034 = 0;
    m_numEntries = 0;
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

// FUNCTION: 0x00166c30
bool CFlowPartState::Func_166C30(CKeyCtx *ctx)
{
    unsigned short idx = m_record->m_entries[m_record->m_cur].m_car->m_driver->m_18C8;
    return (7 & ((CFlowKeyInfo *)KeyLookup(idx, m_record->m_entries[m_record->m_cur].m_car->m_driver->m_18C4, &idx, ctx))->m_table->m_rows[idx].m_03) != 5 ? true : false;
}

// FUNCTION: 0x00166d60
// (mvploop79: matched once it returns 0x162440's bool, which 0x1662A0 tests; as a void the byte arg landed in ECX)
bool CFlowPartState::Func_166D60(void *p)
{
    int c = m_record->m_entries[m_record->m_cur].m_car->m_driver->m_19BC;
    return Func_162440(*(const CVec4 *)p, c);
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

CFlowEntry *FlowFastestEntry(CFlowRecord *rec);     // 0x164830 (defined below)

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

static __forceinline int PickShot(CFlowPartState *part, CFlowSnapshot *snap, void *ctl, CFlowEntry *e, int a, bool b)
{
    return part->Func_1666A0(snap, ctl, e, a, b);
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

// FUNCTION: 0x00164920
// The tree node (of the ten at +0x60, stride 0x40) with the most children; null when all are empty.
CFlowNode *CFlowRecord::Func_164920()
{
    int best = 0;                       // kept as an integer: a pointer here makes the compiler use cmov
    int bestCount = 0;
    for (int i = 0; i < 10; i++) {
        int c = ((CFlowNode *)((char *)this + 0x60 + i * 0x40))->m_numChildren;
        if (c > bestCount) {
            best = (int)this + 0x60 + i * 0x40;
            bestCount = c;
        }
    }
    return (CFlowNode *)best;
}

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

// FUNCTION: 0x001649e0
// Re-sums the weight of every root node of the record (this=EDX).
void FlowResetWeights(CFlowRecord *rec)
{
    float *w = ((CFlowRecordV *)rec)->m_weights;
    for (int i = 0; i < 10; i++)
        w[i] = 0.0f;
    for (SListLink *p = rec->m_roots.m_next; p != &rec->m_roots; p = p->m_next)
        rec->SumWeights((CFlowNode *)((char *)p - 0x14));
}

// An entry seen from its car member (+0x40): the game's loop walks this pointer.
struct CFlowEntryTailV
{
    CFlowCarV *m_car;                   // entry +0x40
    char       pad04[0x10 - 0x04];
    float      m_50;                    // entry +0x50
    float      m_54;                    // entry +0x54
};

// FUNCTION: 0x00164830
// esc314: the loop walks a view based at the entry's car member (best = t - 0x40), counts with a
// copy of n (rec then arrives in EDX), and the ==4 test reads t->m_car->m_kind, not car->m_kind:
// the different expression tree is what makes the game reload the kind byte.
// The entry of the record whose car is fastest (above 20 in display units), among cars of kinds
// 1..4 that are inside the [0, 1.5) window; null if none (this=EDX).
CFlowEntry *FlowFastestEntry(CFlowRecord *rec)
{
    CFlowRecordV *r = (CFlowRecordV *)rec;
    CFlowEntryV *best = 0;
    float bestSpeed = g_k3A7950;        // 20 mph
    int n = r->m_numEntries;
    if (n > 0) {
        CFlowEntryTailV *t = (CFlowEntryTailV *)&r->m_entries[0].m_car;
        int left = n;
        do {
            CFlowCarV *car = t->m_car;
            if (car->m_kind == 1 || car->m_kind == 2 || car->m_kind == 3 || car->m_kind == 4) {
                if (!(t->m_car->m_kind == 4 && car->m_2428)) {
                    if (t->m_50 > 0.0f && t->m_54 < 1.5f) {
                        float speed = car->m_speed * g_k38994C;
                        if (speed > bestSpeed) {
                            best = (CFlowEntryV *)((char *)t - 0x40);
                            bestSpeed = speed;
                        }
                    }
                }
            }
            t = (CFlowEntryTailV *)((char *)t + sizeof(CFlowEntryV));
        } while (--left);
    }
    return (CFlowEntry *)best;
}

// FUNCTION: 0x00163df0
// Moves a sphere-tree leaf to `pos`; once it has drifted out of its parent's slack it is detached
// and queued for re-insertion (tree=EDI, node=ESI, pos=EAX).
void FlowMoveLeaf(const CVec4 *pos, CSphereTree *tree, SSphereNode *node)
{
    node->m_sphere.x = pos->x;
    node->m_sphere.y = pos->y;
    node->m_sphere.z = pos->z;
    SSphereNode *parent = node->m_parent;
    if (parent) {
        CVec4 d = Vec4Sub(*pos, parent->m_sphere);
        if (LengthSq(d) >= node->m_slackSq) {
            tree->RemoveChild(node);
            node->m_link.m_next = tree->m_pending.m_next;
            node->m_link.m_prev = &tree->m_pending;
            tree->m_pending.m_next->m_prev = &node->m_link;
            tree->m_pending.m_next = &node->m_link;
        }
    }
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

// The car as the 0x164200 scoring reads it.
struct CFlowCarS
{
    char     pad00[0xBC];
    float    m_speed;                   // +0xBC
    char     padC0[0x210 - 0xC0];
    bool     m_210;                     // +0x210
    char     pad211[4];
    char          m_kind;               // +0x215
    char     pad216[0x13F4 - 0x216];
    CRacer  *m_racer;                   // +0x13F4
};
struct CFlowEntryS
{
    char        pad00[0x40];
    CFlowCarS  *m_car;                  // +0x40
    char        pad44[0x50 - 0x44];
    float       m_50;                   // +0x50
    float       m_54;                   // +0x54
};
struct CFlowRecordS
{
    char        pad000[0x1000];
    CFlowCarS  *m_curCar;               // +0x1000
    char        pad1004[0x1048 - 0x1004];
    bool        m_1048;                 // +0x1048
};
// 0x1942F0 CRaceProgress::RacerAhead (game/racers.h; src/score/score.cpp): b->RacerAhead(a) (b=EDI, a=ESI).

// esc593: the game's 16-aligned frames of 0x164200 and 0x166DA0 from a call-free forceinline helper, not a dead
// CVec4 in the body (an __m128 holder in the whole program, esc591's 0x828F0 rule).
static __forceinline void FlowAlign16()
{
    CVec4 align16;                      // dead: the original frame is 16-aligned (and esp,-16)
    (void)align16;
}

// FUNCTION: 0x00164200
// esc287: MATCH with plain `100.0f` literals for both 0x3A2928 uses (the opaque g_k3A2928 object made
// `score += k` load k into a register; a literal is added as the memory operand).
// History (esc203 213 -> 14: RacerAhead stand-in with the game's body (104), no car local: e->m_car reloaded per use as in the game (68), the LapDistance stand-in clobbers XMM0-3 like the game (55), the .rdata const objects g_k38994C/3A2928/3A2808/3A340C opaque in the harness (19; mph loaded once into XMM0), pa before pb (17), one return of `score` (14); left: `score += g_k3A2928` loads the object into XMM0 and adds XMM4 where the game adds the memory operand into XMM4 (`score = g + score` same); earlier esc40: the plain GetLapProgress 0x194400 (R6e))
// Scores how interesting an entry's car is for the flow camera (e=EAX, rec on the stack, ret 4).
float __stdcall FlowEntryScore(CFlowEntryS *e, CFlowRecordS *rec)
{
    FlowAlign16();
    float score = e->m_car->m_speed * g_k38994C;     // m/s to mph (.rdata object: loaded once)
    char k = e->m_car->m_kind;
    if ((k == 1 || k == 2 || k == 3 || k == 4) && e->m_50 > 0.0f && 1.0f > e->m_54)
        score = e->m_car->m_speed * g_k38994C * 2.0f + score;
    if (e->m_car == rec->m_curCar) {
        score += 100.0f;
    } else {
        switch (e->m_car->m_kind) {
        case 1:
        case 2:
        case 3:
            if (g_game.IsShowingReplay()) {
                score = 100.0f;
            } else {
                CFlowCarS *other = rec->m_curCar;
                CFlowCarS *car = e->m_car;
                CRaceProgress *pa = &car->m_racer->progress;
                CRaceProgress *pb = &other->m_racer->progress;
                score = 0.0f;
                if (pb->RacerAhead(pa) && !car->m_210) {
                    float d = pb->GetLapProgress() - pa->GetLapProgress();
                    if (g_k3A2808 > d) {
                        d = d * 0.002f;
                        rec->m_1048 = true;
                        score = (d * 2.0f - d * d) * g_k3A340C;
                    }
                }
            }
            break;
        case 4:
            score = 50.0f;
            break;
        case 7:
            score = 12.5f;
            break;
        }
    }
    return score;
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
    FlowShotSetup(1, &CVec4(entry->node.m_sphere.v), 180.0f, out, 6, entry, 3.5f, 7.0f, 60.0f, 3.0f, pc, &look, x74, part->m_28, 1, 1);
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

// Views of record/driver fields that the shared header only declares as padding.
struct CFlowRecordView : CFlowRecord
{
    CFlowCar *Owner() { return *(CFlowCar **)pad1000; }
};
#define FLOWREC_INT(r, off)   (*(int *)((char *)(r) + (off)))
#define FLOWREC_FLOAT(r, off) (*(float *)((char *)(r) + (off)))
#define FLOWREC_BYTE(r, off)  (*(bool *)((char *)(r) + (off)))

// FUNCTION: 0x00163f70
// Starts the record for `owner`: clears the tree and state, then registers the owner's car, or (when
// the owner's driver is not on this record's slot / is busy) every car on the slot.
bool CFlowRecord::Begin(CFlowCar *owner)
{
    CSphereTree::Init();
    *(CFlowCar **)pad1000 = owner;
    m_slot = owner->m_slot;
    FLOWREC_INT(this, 0x1044) = -1;
    m_cur = -1;
    m_numEntries = 0;
    m_1034 = 0;
    FLOWREC_INT(this, 0x1038) = 0;
    m_1049 = true;
    FLOWREC_FLOAT(this, 0x1040) = 0.0f;
    if (!g_game.IsShowingReplay()) {
        CFlowDriver *d = ((CFlowRecordView *)this)->Owner()->m_driver;
        if (d->m_19BC != m_slot || *(int *)((char *)d + 0x1920) != 0)
            ForCars();
        if (g_raceState.numRacers > 0) {
            int i = 0;
            do {
                Func_164080((CFlowCar *)g_slotCars[i].car);
                i++;
            } while (i < g_raceState.numRacers);
        }
        return true;
    }
    Func_164080(owner);
    return true;
}

#define FLOWENT_I(e, off)  (*(int *)((char *)(e) + (off)))
#define FLOWENT_FL(e, off) (*(float *)((char *)(e) + (off)))
#define FLOWENT_BY(e, off) (*(bool *)((char *)(e) + (off)))

// FUNCTION: 0x00164080
// Adds `car` to the record: reuses the first entry flagged +0x69 (never the current one), else the ring
// slot m_1034 (a full ring first detaches the entry there from the tree, skipping the current entry).
// The entry takes the car's position and radius (car+0x1CC), goes on the pending list and has its
// scores cleared; the owner's entry becomes the current one. +0x64 is the entry's ring number.
void CFlowRecord::Func_164080(CFlowCar *car)
{
    int n = m_numEntries;
    int i;
    for (i = 0; i < m_numEntries; i++) {
        if (m_entries[i].m_keep && i != m_cur)
            break;
    }
    CFlowEntry *e;
    if (i < n) {
        e = &m_entries[i];
    } else {
        e = &m_entries[m_1034];
        if (n == 30) {
            if (m_1034 == m_cur) {
                m_1034 = (m_1034 + 1) % 30;
                e = &m_entries[m_1034];
            }
            if (e->node.m_parent)
                RemoveChild(&e->node);
            else
                e->node.m_link.Unlink();
            e->node.m_link.m_prev = 0;
            e->node.m_link.m_next = 0;
            e->node.m_dirtyLink.m_prev = 0;
            e->node.m_dirtyLink.m_next = 0;
        }
        FLOWENT_I(e, 0x64) = m_1034;
    }
    e->m_car = car;
    float radius = *(float *)((char *)car + 0x1CC);
    const CVec4 *pos = (const CVec4 *)(*(char **)((char *)car + 0x204) + 0x30);
    e->node.m_sphere.x = pos->x;
    e->node.m_sphere.y = pos->y;
    e->node.m_sphere.z = pos->z;
    e->node.m_sphere.w = radius;
    *(CFlowEntry **)e->node.m_pad34 = e;
    e->node.m_parent = 0;
    e->node.m_numChildren = 0;
    e->node.m_link.m_next = m_pending.m_next;
    e->node.m_link.m_prev = &m_pending;
    m_pending.m_next->m_prev = &e->node.m_link;
    m_pending.m_next = &e->node.m_link;
    FLOWENT_FL(e, 0x4C) = 0.0f;
    FLOWENT_FL(e, 0x48) = 0.0f;
    FLOWENT_FL(e, 0x60) = 0.0f;
    FLOWENT_FL(e, 0x50) = 0.0f;
    FLOWENT_FL(e, 0x54) = 0.0f;
    FLOWENT_I(e, 0x44) = 0;
    FLOWENT_BY(e, 0x68) = false;
    FLOWENT_BY(e, 0x69) = false;
    FLOWENT_BY(e, 0x6A) = false;
    if (car == ((CFlowRecordView *)this)->Owner()) {
        m_cur = FLOWENT_I(e, 0x64);
        FLOWREC_INT(this, 0x1044) = *(int *)((char *)e->m_car->m_driver + 0x18D0);
    }
    if (i == m_numEntries) {
        if (m_numEntries < 30)
            m_numEntries++;
        m_1034 = (m_1034 + 1) % 30;
    }
}

// A flow entry as the contact scan sees it.
struct CFlowEntryFx
{
    char      pad00[0x40];
    CFlowCar *m_car;                    // +0x40
    int       m_44;                     // +0x44
    float     m_48;                     // +0x48
    int       m_4C;                     // +0x4C
    float     m_50;                     // +0x50
    float     m_54;                     // +0x54
    char      pad58[0x68 - 0x58];
    bool      m_68;                     // +0x68
    char      pad69[0x70 - 0x69];
};

// The contact table g_fxContactTable 0x731FC0 (SFxContactRec, fx/fxtypes.h; esc564 made it the one definition,
// fxtypes.h's g_fxContacts is its +4 view).

static inline bool IsFlowFxKind(unsigned char t)
{
    return t == 0 || t == 1 || t == 2 || t == 4;
}

// FUNCTION: 0x001643b0
// esc562: 4 -> MATCH: the record table seen from its real start 0x731FC0 (stamp first, a g_fxContactTable symbol
// the driver defines) with the two entity pointers as NAMED members e0/e1, read in source order (a = e0 first,
// inner test e0 first). The same order through the e[2] array keeps the loop pointer anchored on e[1] (14-19);
// named members anchor it on e0 like the game. A cast `(SFxContactV *)((int *)g_fxContacts - 1)` is 54 (SFxContactV = today's SFxContactRec).
// History (esc257: ddc's split if/else inner test with two store orders, kinds computed e[1] first and tested active && b && a: 30 -> 4, registers and instruction count match; left: ours still anchors the contact IV on e[1] (ecx = c+4: [ecx-4] e[0], [ecx+4] active, [ecx-8] stamp), the game on e[0]; the game-order form (a first, e[0] tested first) is the same with the anchor unchanged, 14-19; single `||` inner test 21; earlier: index loop, count-down pointer, stamp views, SFxEnt** walk; best score 4)
// For every active contact between two flow-kind objects, resets the entries whose car is one of the
// pair and stamps them with the contact's leading dword (this=EDI).
void CFlowRecord::ApplyContacts()
{
    if (g_fxContactCount <= 0)
        return;
    SFxContactRec *c = g_fxContactTable;
    for (int n = g_fxContactCount; n; n--, c++) {
        bool a = IsFlowFxKind(c->e0->type);
        bool b = IsFlowFxKind(c->e1->type);
        if (c->active && a && b) {
            CFlowEntryFx *e = (CFlowEntryFx *)m_entries;
            for (int j = 0; j < m_numEntries; j++, e++) {
                char *car = (char *)e->m_car;
                if (car != c->e0->owner) {
                    if (car == c->e1->owner) {
                        e->m_4C = c->m_stamp;
                        e->m_54 = 0.0f;
                        e->m_48 = e->m_50 = 0.0f;
                        e->m_44 = 0;
                        e->m_68 = true;
                    }
                } else {
                    e->m_4C = c->m_stamp;
                    e->m_50 = e->m_48 = 0.0f;
                    e->m_54 = 0.0f;
                    e->m_44 = 0;
                    e->m_68 = true;
                }
            }
        }
    }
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
    ClampInto(fov, *(float *)(ownerCtx + 0xBC) * *(float *)((char *)owner + 0x54) * 1.5f, 8.0f, hi);   // ClampF(..) here: 0 -> 55 (w61c)
    switch (m_24) {
    case 0:
        pos.x = 11.0f;
        pos.y = 5.2f;
        pos.z = fov * 0.25f;
        fov = 60.0f;
        break;
    case 1:
        pos.x = 7.0f;
        pos.y = 5.5f;
        pos.z = -8.0f;
        fov = 45.0f;
        break;
    case 2:
        pos.x = -11.0f;
        pos.y = 5.2f;
        pos.z = fov;
        fov = 60.0f;
        break;
    case 3:
        pos.x = 7.0f;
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
    FlowShotSetup(2, &CVec4(snap->m_pos.v), snap->m_fov, (CMatrix *)this, 4, snap->m_84, 5.5f, 14.0f, 75.0f, 6.0f, &ctl, &look,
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
    FlowShotSetup(0, &CVec4(snap->m_pos.v), snap->m_fov, (CMatrix *)this, 4, snap->m_84, 5.5f, 14.0f, 75.0f, 6.0f, &ctl, &look,
                  x74, idx, r, 0);
    snap->m_c8 = 2;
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
        f1 = 4.5f;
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

// FUNCTION: 0x00163e70
// Sets up the record's sphere tree (level radii, ten nodes at +0x60, one leaf slot per node).
void CFlowRecord::Setup()
{
    int i;          // matching: declared first, and the [1] store goes through `radius` (both permuter forms kept)
    m_numLevels = 1;
    m_numNodes = 10;
    m_levelRadius[0] = 0.5f;
    m_levelRadius[1] = 300.0f;
    m_levelRadius[2] = 150.0f;
    m_nodes = (SSphereNode *)((char *)this + 0x60);
    m_levelRadius[3] = 75.0f;
    m_levelRadius[4] = g_k3A7F34;
    CSphereTree::Init();
    for (i = 0; i < 10; i++)
        *(CFlowLeaf **)((char *)this + 0x94 + i * 0x40) = (CFlowLeaf *)(pad1008 + i * 4);
    float *radius = m_levelRadius;
    radius[1] = g_k3A795C;
    m_1049 = false;
    m_1034 = m_numEntries = 0;  // matching: one chained zero
}

// 0x164DB0: `this` is the ray's origin (on the stack, [ebp+8]), dir arrives in ESI, pos at [ebp+0xc]; ret 8,
// result in XMM0. The game's call: push pos; push origin; lea esi,[dir]; call.
struct __declspec(align(16)) CFlowRay
{
    CVec4 m_origin;
    float Reach(const void *dir, const void *pos);
};

// esc66 (esc44 wrapper): called straight from the aligned bodies of 0x164C80 and 0x166DA0,
// CSphereQueryTree::Query 0x1BF640 lost its ctx=EDX in the final link (tools/ebxhunt.py).
static __forceinline void FlowTreeQuery(void *tree, const CVec4 *query, SphereQueryFn fn, void *ctx)
{
    ((CSphereQueryTree *)tree)->Query(query, fn, ctx);
}

// A racing car (kinds 1-3), as the query callback tests it.
static __forceinline bool FlowIsRacer(const char *car)
{
    char kind = car[0x215];
    return kind == 2 || kind == 3 || kind == 1;
}

// The state the query callback (0x164AD0) accumulates into (16-aligned on the frame).
struct __declspec(align(16)) CFlowQueryCtx
{
    CVec4         m_pos;                // +0x00 the owner's key position
    CFlowKeyCar  *m_owner;              // +0x10
    float         m_best;               // +0x14
    bool          m_live;               // +0x18
};

// FUNCTION: 0x00164ad0
// h1k 105 -> MATCH: the entry's score is named (`float *score`) BETWEEN the two guards. Two adjacent ifs on `live`
// are merged by the compiler (the kind byte hoisted, `live` threaded); any statement between them keeps them apart
// (`w = score` there 34, `f = 1.0f` there 53), and a pointer local leaves no code of its own.
// History (all the forms below had the guards adjacent; mvploop79: the game calls the out-of-line CVec4::Length 0x13C10 (this=EAX) where this uses the header inline; esc382 (score 105): a LengthOf noinline COMDAT wrapper (audio_015's) gave the same 105; the game reads the kind byte lazily in each guard (`test cl,cl; je` then `mov al,[edx+0x215]` in both arms, plus a re-test of live before the second kind read) and keeps node in EBX, e in EDI (three saved registers, frame 0x14); tried: the kind test written inline in both guards (an inline helper; unsigned char for the second read; `if (live) {..}` then `live || !racer`): our compiler hoists and CSEs the one load, 129 each; best score 105. f12a: the game's first guard jumps to the FINAL `return true` (pop edi; pop esi; mov al,1), the `test cl,cl; jne` after the first kind test is the second condition's own `!live` test, and A's `je` skips it: the game's optimiser did not know `live` there, only late branch chaining did. Tried: `if (!live || IsRacer(car)) { .. } return true;` with the helper in both conditions 129 (same code as the two-guard form), the helper reading `e->m_car` itself 129, `q->m_live` re-read in every test 129, a second helper with another access width (no hoist, but the live+racer path is threaded past the second test and laid out first) 123, a switch helper (93, but a range test `jle`/`cmp 3`, not the game's 2/3/1 chain: not kept))
// Sphere-query callback of Func_164C80 (cdecl): adds a node's flow weight to ctx->m_best. The owner's own
// car counts 10. Other entries weigh their +0x60 score, or 1000 for racing cars (kinds 1-3) outside live
// play (in live play only racing cars count, with their score); outside live play the weight also falls
// off with the distance from the owner (x2 within 10, x1.5 within 20, x1 within 40, x0.25 within 100,
// none beyond). A node fully inside the query (result 2) adds weight x1.2; a partly inside one adds it
// in proportion to the overlap (box +0x20) over the node's diameter.
bool FlowQueryCb(SSphereNode *node, int result, SSphereHit *box, void *ctx)
{
    CFlowQueryCtx *q = (CFlowQueryCtx *)ctx;
    CFlowEntry *e = *(CFlowEntry **)((char *)node + 0x34);
    char *car = (char *)e->m_car;
    if ((CFlowKeyCar *)car == q->m_owner) {
        q->m_best = q->m_best + g_k3A7F34;
        return true;
    }
    bool live = q->m_live;
    if (live && !FlowIsRacer(car))
        return true;
    float *score = (float *)((char *)e + 0x60);
    float w;
    if (!live && FlowIsRacer(car))
        w = 1000.0f;
    else
        w = *score;
    float f = 1.0f;
    if (!live) {
        CVec4 d = Vec4Sub(*(const CVec4 *)node, q->m_pos);
        float dist = d.Length();
        if (dist < g_k3A7F34)
            f = 2.0f;
        else if (dist < g_k3A7950)
            f = 1.5f;
        else if (dist < 40.0f)
            f = 1.0f;
        else if (dist < g_k3A2928)
            f = 0.25f;
        else
            f = 0.0f;
    }
    if (result == 2) {
        q->m_best = f * w * 1.2f + q->m_best;
        return true;
    }
    q->m_best = box->c.x / (((const CVec4 *)node)->w * 2.0f) * f * w + q->m_best;
    return true;
}

// FUNCTION: 0x00164c80
// Matched with: Reach's `this` = b (the ray origin), the reversed direction a temporary copy negated into its own
// local (`-CVec4(query[1])`: one slot, the game's copy-back order), no CONV_STACK(query), and 0x166DA0 calling Query
// through FlowTreeQuery too (Query keeps ctx=EDX only when no aligned body calls it directly).
// Best flow weight of the entries near the query: the replay path first tries the reversed direction
// against the owner's key context and returns its non-zero result outright (this=EAX, two stack
// args, ret 8).
float CFlowRecord::Func_164C80(const CVec4 *query, const void *b)
{
    CONV_STACK(b);
    float x = 0.0f;
    if (g_game.IsShowingReplay()) {
        CVec4 dir = -CVec4(query[1]);
        CFlowKeyCar *o1 = *(CFlowKeyCar **)pad1000;
        x = ((CFlowRay *)b)->Reach(&dir, (char *)o1->m_live + 0x30);
        if (x != 0.0f)
            return x;
    }
    {
        CFlowQueryCtx ctx;
        CFlowKeyCar *owner = *(CFlowKeyCar **)pad1000;
        ctx.m_best = 0.0f;
        ctx.m_pos = *(CVec4 *)((char *)owner->m_live + 0x30);
        ctx.m_owner = owner;
        ctx.m_live = !g_game.IsShowingReplay() && FLOWREC_BYTE(this, 0x1048);
        FlowTreeQuery(this, query, (SphereQueryFn)FlowQueryCb, &ctx);
        return ctx.m_best + x;
    }
}

// Table of 20 attractor slots at 0x734FC0 (the slot array that CVehicleModelSet::m_fx1 declares at the same address),
// 0x10 bytes each; the live count is the byte at 0x73554C.
struct SFlowAttractor
{
    CVec4         m_pos;            // +0x00 (a CVec4 copy source, not necessarily aligned)
    unsigned char m_kind;           // +0x10 weight class 1..7
};
struct SFlowSlot
{
    SFlowAttractor *m_entity;       // +0x00
    int             m_04;
    char            m_disabled;     // +0x08
    char            pad09[7];
};
#define g_flowSlots IN_OBJECT(g_world, 0x1265c0, SFlowSlot (*)[20])  // 0x00734FC0
#define g_flowSlotCount IN_OBJECT(g_world, 0x126b4c, unsigned char *)  // 0x0073554C
extern float         g_flowReachSqA;        // 0x005A9278
extern float         g_flowReachSqB;        // 0x005A9288

// FUNCTION: 0x00164db0
// h3g MATCH (51 -> 0): the difference vectors are elements of a CVec4 v[2] (51 -> 6; as named locals VC drops the game's
// `movaps xmm1,xmm2` copy and swaps two XMM pairs), and a plain indexed loop over g_flowSlots (6 -> 0).
// Sums the weights of the attractors that lie ahead of the ray (this = origin) and close to it: for every enabled
// slot with positive projection t on `dir` from the origin, the squared distance from `pos` and the squared
// distance of the entity from the ray each give a falloff factor; the kind picks the weight (dir=ESI, ret 8).
float CFlowRay::Reach(const void *dir, const void *pos)
{
    float total = 0.0f;
    for (int i = 0; i < g_flowSlotCount; i++) {
        const SFlowSlot *s = &g_flowSlots[i];
        if (!s->m_disabled) {
            const SFlowAttractor *e = s->m_entity;
            CVec4 v[2];                         // from the origin; from the nearest point on the ray
            CVec4 p1 = e->m_pos;
            v[0] = Vec4Sub(p1, m_origin);
            float t = v[0].Dot(*(const CVec4 *)dir);
            if (t > 0.0f) {
                CVec4 p2 = e->m_pos;
                CVec4 d2 = Vec4Sub(p2, *(const CVec4 *)pos);
                float f = 1.0f - d2.Dot(d2) * g_flowReachSqA;
                if (f > 0.0f) {
                    v[1] = Vec4Sub(v[0], *(const CVec4 *)dir * t);
                    float g = 1.0f - v[1].Dot(v[1]) * g_flowReachSqB;
                    if (g > 0.0f) {
                        float w = 0.0f;
                        switch (e->m_kind) {
                        case 6: w = 50000.0f; break;
                        case 5: w = 25000.0f; break;
                        case 7: w = g_k3A340C; break;
                        case 3: w = g_k3A3408; break;
                        case 2: w = 2000.0f; break;
                        case 1: w = 1000.0f; break;
                        }
                        total = w * g * f + total;
                    }
                }
            }
        }
    }
    return total;
}

struct __declspec(align(16)) AlignedPlanes
{
    CFrustumPlanes m_p;
};
#define FLOWPART_CTX(p) (*(char **)((char *)(p)->m_context + 0x40))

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
    window.y = y * 0.75f;               // the game reads g_k3A55F8; the opaque harness object costs 5 (esc203)
    BuildFrustumPlanes(&planes, *(CMatrix *)(snap->data + 0x40), window, offset, *(float *)(FLOWPART_CTX(part) + 0x84),
                       *(float *)(FLOWPART_CTX(part) + 0x88));
    if (b) {
        float acc = 0.0f;
        FlowTreeQuery(part->m_record, (const CVec4 *)&planes, (SphereQueryFn)FlowStepCallback, &acc);
        return acc;
    }
    return part->m_record->Func_164C80((const CVec4 *)&planes, snap->data + 0x70);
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

// Whether `pos` has left the key track of the record's current car. The slot goes through an int local (the game
// converts it in the register that held the driver).
static __forceinline bool FlowOffTrack(CFlowPartState *part, const CVec4 &pos)
{
    int slot = part->m_record->m_entries[part->m_record->m_cur].m_car->m_driver->m_19BC;
    return Func_162440(pos, slot);
}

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
    window.y = y * 0.75f;
    const CFlowOwner *owner = (const CFlowOwner *)part->m_context;
    BuildFrustumPlanes(&planes, *(CMatrix *)(snap->data + 0x40), window, offset, owner->m_shot->m_near, owner->m_shot->m_far);
    return part->m_record->Func_164C80((const CVec4 *)&planes, snap->data + 0x70);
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
        dist = 4.5f;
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
    if (!(score > now * 1.25f) && !force)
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

// A car as the flow record walks it: slot 5 of its vtable answers whether the car has left the flow.
struct CFlowCarVt
{
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;
    virtual void Slot2() = 0;
    virtual void Slot3() = 0;
    virtual void Slot4() = 0;
    virtual bool Slot5() = 0;
    char          pad04[0x204 - 4];
    CFlowKeyLive *m_live;               // +0x204
    char          pad208[0x20E - 0x208];
    bool          m_20E;                // +0x20E
};
#define FLOWENT_F(e, off) (*(float *)((char *)(e) + (off)))
#define FLOWENT_B(e, off) (*(bool *)((char *)(e) + (off)))

// FUNCTION: 0x00164fb0
// esc203: the RacerAhead stand-in with the game's register params (95 -> 53), the car read before the m_keep
// test (the game loads it above the branch: 53 -> 8) and the +0x54 store after m_keep (8 -> MATCH).
// Per-frame update of an active record: drops the entries whose cars left the flow, scores and
// re-seats the leaves of the others, advances their timers by dt and refreshes the tree weights
// (this=EAX, dt on the stack, ret 4).
void CFlowRecord::Func_164FB0(float dt)
{
    if (!m_1049)
        return;
    *(bool *)((char *)this + 0x1048) = false;
    ApplyContacts();
    Func_1645A0();
    int i = 0;
    if (m_numEntries > 0) do {
        CFlowEntry *e = &m_entries[i];
        CFlowCarVt *car = (CFlowCarVt *)e->m_car;
        if (e->m_keep)
            continue;
        if (car->Slot5()) {
            if (e->node.m_parent)
                RemoveChild(&e->node);
            else
                e->node.m_link.Unlink();
            FLOWENT_F(e, 0x60) = 0.0f;
            e->node.m_link.m_prev = 0;
            e->node.m_link.m_next = 0;
            e->node.m_dirtyLink.m_prev = 0;
            e->node.m_dirtyLink.m_next = 0;
            e->m_keep = true;
            FLOWENT_F(e, 0x54) = -1.0f;
            FLOWENT_B(e, 0x68) = false;
        } else {
            FLOWENT_F(e, 0x60) = FlowEntryScore((CFlowEntryS *)e, (CFlowRecordS *)this);
            if (!car->m_20E)
                FlowMoveLeaf((const CVec4 *)((char *)car->m_live + 0x30), this, &e->node);
            FLOWENT_F(e, 0x48) = FLOWENT_F(e, 0x48) + dt;
        }
    } while (++i < m_numEntries);
    Update();
    FlowResetWeights(this);
}

// FUNCTION: 0x00164480
// Distance of the point c - d from the segment direction b - a: *outDist is the squared distance to
// the line, *outT the position along it in segment lengths (-1 when the segment is degenerate)
// (a=EAX, b=ECX, c and d on the stack, outT=EDI, outDist=ESI, ret 8).
void __stdcall FlowSegDist(float *outT, float *outDist, const CVec4 *a, const CVec4 *c, const CVec4 *b, const CVec4 *d)
{
    CVec4 dir = Vec4Sub(*b, *a);
    CVec4 e;
    e = Vec4Sub(*c, *d);
    if (LengthSq(dir) < kVec4ZeroLenSq) {
        *outDist = LengthSq(e);
        *outT = -1.0f;
        return;
    }
    float len = dir.NormaliseLength();
    float t = dir.Dot(e);
    float ee = LengthSq(e);
    *outDist = ee - t * t;
    *outT = t / len;
}

// One car of Func_1645A0's near-miss table (0x40-byte stack records).
struct __declspec(align(16)) SFlowProximity
{
    CVec4       vel;                // +0x00 the car's velocity (car+0xB0)
    CVec4       pos;                // +0x10 its position (matrix row 3)
    float       reachSq;            // +0x20 the entry's sphere radius, squared
    float       closeness;          // +0x24 best 1 - dist / reach so far (0 = none)
    float       time;               // +0x28 when that closest approach happens
    CFlowEntry *other;              // +0x2C the entry it comes closest to
    CFlowEntry *entry;              // +0x30
};

// Kinds 1..4 of a car take part in the near-miss test.
static __forceinline bool FlowIsRacingKind(const char *car)
{
    char kind = car[0x215];
    return kind == 1 || kind == 2 || kind == 3 || kind == 4;
}

// FUNCTION: 0x001645a0
// h3g / h3s MATCH (79 -> 14 -> 0): the last 14 went with the CONV_STACK pins on c and d in FlowSegDist 0x164480 (a pinned
// pointer parameter makes this caller's locals escape). History: (h3g 79 -> 14: the kind test is an inline bool helper (the fill then falls through,
// -38; every open-coded form is clear-first), FlowSegDist's parameter order (outT, outDist, vel a, pos a, vel b, pos b)
// (-13), the car read through the entry at each use (-14). Left: the vel store one row late in the fill, and the entry
// loaded before the closeness in the last unrolled write-back pass; about 40 forms and AssignRef on each store: 14.
// esc505 104 -> 90: the pair loop's bound is `j < m_numEntries` itself (FlowSegDist is a real body that writes only its out params, so LICM hoists the load after the n>0 test like the game; a `total` local read it before); esc505 also tried: if/else swapped, a switch on the kind (97), n++ in the fill (161), write-back without the `e` local (181, the entry is reloaded per store); old note: the game falls through into the table fill after the kind tests (ours places the clear branch first, so the entry walk is based at +0x50 not at m_car), loads the entry count after the n>0 test, and orders two loads in the write-back; tried (mvploop77): negated test, inline helper, continue, walked table pointer, pointer- vs index-based pair loop (pointers: 154 -> 44), count hoisted inside an n>0 guard, write-back through a pointer / no local; esc367: score now 104, the same at b2727769 (mvploop77) under the current harness: the 154/44 figures above are diff-line counts, not scores)
// Near misses between the record's cars (this=EAX): for every pair of racing cars (kind 1..4) the
// closest approach along their relative velocity; when it comes within the sum of the two squared
// sphere radii, each car keeps the closest partner. Results go to the entries (+0x50 closeness,
// +0x54 time, +0x44 partner); the other cars' entries are cleared. The pair loop's inner bound is the
// record's whole entry count, not the number of table rows (the game reads stale rows past them).
// f10a 90 -> 79: the fill writes `prox[n].field` (no row pointer local): the table walker is based at the pos
// row as in the game. Left: the game lays the fill out on the fall-through (`cmp dl,4; jne clear`), which bases
// the entry walker at m_car; 17 forms of the kind test (positive / negated / switch / continue / n++ after the
// if / int kind / re-read byte) all give our clear-first layout; the FlowSegDist push order; two load pairs
// in the write-back (stores in another order: 117).
void CFlowRecord::Func_1645A0()
{
    SFlowProximity prox[30];
    int n = 0;
    for (int i = 0; i < m_numEntries; i++) {
        CFlowEntry *e = &m_entries[i];
        if (FlowIsRacingKind((char *)e->m_car)) {
            prox[n].vel = *(const CVec4 *)((char *)e->m_car + 0xB0);
            prox[n].pos = *(const CVec4 *)(*(char **)((char *)e->m_car + 0x204) + 0x30);
            prox[n].reachSq = e->node.m_sphere.w * e->node.m_sphere.w;
            prox[n].closeness = 0.0f;
            prox[n].time = 0.0f;
            prox[n].other = 0;
            prox[n].entry = e;
            n++;
        } else {
            FLOWENT_F(e, 0x50) = 0.0f;
            FLOWENT_F(e, 0x54) = 0.0f;
            *(CFlowEntry **)((char *)e + 0x44) = 0;
        }
    }
    for (int i = 0; i < n; i++) {
        SFlowProximity *a = &prox[i];
        for (int j = i + 1; j < m_numEntries; j++) {
            SFlowProximity *b = &prox[j];
            float t;
            float dist;
            FlowSegDist(&t, &dist, &a->vel, &a->pos, &b->vel, &b->pos);
            if (t > 0.0f) {
                float reach = a->reachSq + b->reachSq;
                if (reach > dist) {
                    float f = 1.0f - dist / reach;
                    if (f > a->closeness) {
                        a->closeness = f;
                        a->time = t;
                        a->other = b->entry;
                    }
                    if (f > b->closeness) {
                        b->closeness = f;
                        b->time = t;
                        b->other = a->entry;
                    }
                }
            }
        }
    }
    for (int i = 0; i < n; i++) {
        CFlowEntry *e = prox[i].entry;
        FLOWENT_F(e, 0x50) = prox[i].closeness;
        FLOWENT_F(e, 0x54) = prox[i].time;
        *(CFlowEntry **)((char *)e + 0x44) = prox[i].other;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
float g_flowReachSqA = StartValue(0.000025f);            // 0x005A9278
float g_flowReachSqB = StartValue(0.01f);                // 0x005A9288
// ==== end of data ====
