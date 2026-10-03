// Race flow: per-player flow record and part state (config/tu_split.csv tu 448, 0x163DF0-0x166EB0).
#include "core/conv.h"
#include "race/flowrecord.h"
#include "race/playerflow.h"
#include "game/raceobj.h"
#include "fx/fxtypes.h"
#include "game/racers.h"
#include "core/matrix.h"
#include "render/water.h"
#include "world/worldenv.h"

int g_3F7278 = -1;      // 0x003F7278

// FUNCTION: 0x00164040
void CFlowRecord::ForCars()
{
    for (int i = 0; i < g_numFlowCars; i++) {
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

// FUNCTION: 0x00165ef0 (NONMATCHING: the halfword is loaded with movzx into ECX (original: xor ecx,ecx / mov cx,[..] with the pointer in EAX) and the store goes through EDX; tried: unsigned/ushort v, char/uchar out, volatile out, early-return layout, uchar kind)
// Callback: flags *out unless the object is one of the excluded kinds.
bool FlowKindCallback(CFlowCbObj *obj, bool *out)
{
    unsigned short v = obj->m_60->m_04;
    unsigned kind = v & 0xFF;
    if (kind == 0x22 || kind == 0x23 || kind == 0x24 || kind == 0x20)
        return true;
    if ((v & 0xC00) == 0)
        *out = true;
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

// FUNCTION: 0x00166c30 (NONMATCHING: the row table pointer is loaded after the index, original loads idx between the two derefs; tried: bool expr, if/return true/false, rows local)
bool CFlowPartState::Func_166C30(CKeyCtx *ctx)
{
    CFlowDriver *d = m_record->m_entries[m_record->m_cur].m_car->m_driver;
    unsigned short idx = d->m_18C8;
    CFlowKeyInfo *info = (CFlowKeyInfo *)KeyLookupP(&idx, d->m_18C4, &idx, ctx);
    CFlowKeyRow *rows = info->m_table->m_rows;
    if ((rows[idx].m_03 & 7) != 5)
        return true;
    return false;
}

// FUNCTION: 0x00166d60 (NONMATCHING: byte arg lands in ECX and p in EDX, original EAX/ECX; tried: direct arg, local int)
void CFlowPartState::Func_166D60(void *p)
{
    int c = m_record->m_entries[m_record->m_cur].m_car->m_driver->m_19BC;
    Func_162440(p, c);
}

// FUNCTION: 0x00165940
// (esc5: `and esp,-8; push ecx` = R7b provider frame: its four callees all need an 8-aligned stack, so it realigns
// once for them; the harness calls it through an address-taken helper because the game's caller 0x167F50 is unaligned)
void CFlowPartState::Update(float dt)
{
    if (g_race.IsShowingReplay()) {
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
            snap.Build(this, leaf);
            snap.Apply((char *)m_540 + 0x10);
            m_flow->Func_167CE0(6);
        }
    }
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
struct CFlowCarV
{
    char  pad00[0xBC];
    float m_speed;                      // +0xBC
    char  padC0[0x215 - 0xC0];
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

// FUNCTION: 0x00164830 (NONMATCHING: the original walks a pointer based at the entry's car member (best = esi-0x40) and reloads car->kind for the second test, ours bases the pointer on the entry and keeps kind in CL; rec arrives in ECX not EDX; tried: pointer do-while, index do-while/for, no car local, local kind, slot-struct walk)
// The entry of the record whose car is fastest (above 20 in display units), among cars of kinds
// 1..4 that are inside the [0, 1.5) window; null if none (this=EDX).
CFlowEntry *FlowFastestEntry(CFlowRecord *rec)
{
    CFlowRecordV *r = (CFlowRecordV *)rec;
    CFlowEntryV *best = 0;
    float bestSpeed = 20.0f;
    int n = r->m_numEntries;
    if (n > 0) {
        CFlowEntryV *e = r->m_entries;
        do {
            CFlowCarV *car = e->m_car;
            if (car->m_kind == 1 || car->m_kind == 2 || car->m_kind == 3 || car->m_kind == 4) {
                if (!(car->m_kind == 4 && car->m_2428)) {
                    if (e->m_50 > 0.0f && e->m_54 < 1.5f) {
                        float speed = car->m_speed * 2.2369363f;
                        if (speed > bestSpeed) {
                            best = e;
                            bestSpeed = speed;
                        }
                    }
                }
            }
            e++;
        } while (--n);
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

extern float g_raceFrameTime;           // 0x004D53B0
void BreakerAddHit(CBreakerState *state, int car);      // 0x0017E150 (state=EAX, car=ECX)

// FUNCTION: 0x001653a0 (NONMATCHING: same code, but the original loads the frame time before the entry count (ours hoists the count load first); tried: declaration orders, local n, pointer walk, do-while)
// Advances the record's timer and counts the live entries whose time lies inside [t0, t0 + dt);
// the one closest to the start (or, failing that, with the highest weight) is flagged and reported
// to the breaker state once the timer passes 0.25 (rec=EDI, t0=XMM0, dt=XMM1).
int FlowScanEntries(CFlowRecord *rec, float t0, float dt)
{
    CFlowRecordV *r = (CFlowRecordV *)rec;
    float timer = g_raceFrameTime + r->m_1040;
    int count = 0;
    CFlowEntryV *best = 0;
    float bestWeight = 0.0f;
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
        BreakerAddHit(&g_breakerState, (int)best->m_car);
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
// 0x1942F0 (no src yet): true when `a` is ahead of `b` (b=EDI, a=ESI).
bool RacerAhead(CRaceProgress *b, CRaceProgress *a);

#pragma inline_depth(0)                 // 0x194400 (LapProgress) is called out of line here
// FUNCTION: 0x00164200 (NONMATCHING: same logic, but the original keeps the score in XMM4 across the out-of-line calls, holds the entry in ESI (mov esi,eax) and reloads e->m_car at each use, ours takes the entry in ECX and spills the score; the callee stand-ins (0x1942F0 b=EDI/a=ESI) are not reproduced faithfully either; tried: dead CVec4 for the 16-aligned frame, signed/unsigned kind, __stdcall free function, integer-only stand-in clobbers)
// Scores how interesting an entry's car is for the flow camera (e=EAX, rec on the stack, ret 4).
float __stdcall FlowEntryScore(CFlowEntryS *e, CFlowRecordS *rec)
{
    const float kToMph = 2.2369363f;
    CVec4 align16;                      // dead: the original frame is 16-aligned (and esp,-16)
    (void)align16;
    CFlowCarS *car = e->m_car;
    float score = car->m_speed * kToMph;
    char k = car->m_kind;
    if ((k == 1 || k == 2 || k == 3 || k == 4) && e->m_50 > 0.0f && 1.0f > e->m_54)
        score = car->m_speed * kToMph * 2.0f + score;
    if (car == rec->m_curCar)
        return score + 100.0f;
    switch (car->m_kind) {
    case 1:
    case 2:
    case 3: {
        if (g_race.IsShowingReplay())
            return 100.0f;
        CFlowCarS *other = rec->m_curCar;
        CRaceProgress *pb = &other->m_racer->progress;
        CRaceProgress *pa = &car->m_racer->progress;
        score = 0.0f;
        if (RacerAhead(pb, pa) && !car->m_210) {
            float d = pb->LapProgress() - pa->LapProgress();
            if (500.0f > d) {
                d = d * 0.002f;
                rec->m_1048 = true;
                score = (d * 2.0f - d * d) * 10000.0f;
            }
        }
        break;
    }
    case 4:
        score = 50.0f;
        break;
    case 7:
        score = 12.5f;
        break;
    }
    return score;
}
#pragma inline_depth()

// Camera control block filled by CCamCtl::Select: the shot's matrix first.
struct CFlowShotCtl
{
    CMatrix m_look;
};
// 0x159E80 (not decompiled): sets up a flow camera shot (ECX = 1, EDX = position, XMM0 = 180).
void __fastcall FlowShotSetup(int one, const CVec4 *pos, float fov, CMatrix *out, int six, CFlowEntry *e,
                              float a, float b, float c, float d, CFlowShotCtl *ctl, CMatrix *look,
                              int x74, int idx, int one1, int one2);

// FUNCTION: 0x001654f0 (NONMATCHING: prologue, Select, NormaliseLook and the 13-dword setup call match; the copy of the entry sphere is scheduled before the pushes (original stores it last) and the stand-in for 0x159E80 (ECX=1, EDX=pos, XMM0=180, no decl) takes pos on the stack and ctl by lea instead of ESI; tried: pos as late/early local, assignment vs copy, stand-in register shapes)
// Frames the entry's car for the flow camera: selects the shot, normalises its look matrix and
// hands both to the shot setup (this=EDI, part and out on the stack, ret 8).
void CFlowEntryShot::StartShot(CFlowPartState *part, CMatrix *out)
{
    CONV_STACK(part);
    CONV_STACK(out);
    CVec4 pos;
    CFlowShotCtl ctl;
    ((CCamCtl *)&ctl)->Select((CShotSubject *)m_car);
    CMatrix look;
    look = ctl.m_look;
    NormaliseLook(&look);
    // part->m_context -> +0x40 -> +0x74 (placeholder: the flow owner's current car record)
    int x74 = *(int *)(*(char **)((char *)part->m_context + 0x40) + 0x74);
    pos = node.m_sphere;
    FlowShotSetup(1, &pos, 180.0f, out, 6, this, 3.5f, 7.0f, 60.0f, 3.0f, &ctl, &look, x74, part->m_28, 1, 1);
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

// BlendKeys (0x163440) as the inline the game builds here.
static inline CVec4 BlendKeysInline(unsigned short i, CKeyIndex *tbl, int base, float t)
{
    int k = base + i * 2;
    unsigned short *idx = tbl->m_idx;
    const CVec4 &a = ((CVec4 *)g_pickupState[4])[idx[k]];
    const CVec4 &b = ((CVec4 *)g_pickupState[4])[idx[k + 2]];
    return Vec4Add(a, Vec4Sub(b, a) * t);
}

// FUNCTION: 0x00166c90 (NONMATCHING: the inlined BlendKeys keeps a in XMM1 and b-a in XMM0 where the game has them swapped (same as the out-of-line 0x163440) and computes the index pair from a different base; the final true/false block layout also differs; tried: pointer-indexed copy, return !(..), nested if)
// True while the current car is not more than 3 units above the key point it is on (this=EAX,
// ctx=ESI; false for keys that are unused).
bool CFlowPartState::Func_166C90(CKeyCtx *ctx)
{
    CFlowDriver *d = m_record->m_entries[m_record->m_cur].m_car->m_driver;
    unsigned short idx = d->m_18C8;
    CFlowKeyInfo2 *info = (CFlowKeyInfo2 *)KeyLookup(idx, d->m_18C4, &idx, ctx);
    CFlowKeyRow2 *rows = info->m_table->m_rows;
    if (rows[idx].m_04 == 0xFF || rows[idx].m_05 == 0xFF)
        return false;
    CVec4 p = BlendKeysInline(idx, (CKeyIndex *)info->m_table, 1, 0.0f);
    if (-3.0f > ((CKeyCtxY *)ctx)->m_y - p.y)
        return false;
    return true;
}
