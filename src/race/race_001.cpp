// Race flow: per-player flow record and part state (config/tu_split.csv tu 448, 0x163DF0-0x166EB0).
#include "core/conv.h"
#include "race/flowrecord.h"
#include "race/playerflow.h"
#include "game/raceobj.h"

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
