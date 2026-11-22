// The save-flow owner's Init and the game's status table (config/tu_split.csv tu 33,
// 0x22EF0-0x23BD0). 0x22EF0 is slot 0 of g_saveFlow's class (vtable 0x3AAE28); the rest are
// slots of the derived status table at 0x3F9CC0 (vtable 0x3AAE48), which adds six locks
// (types 4 and 0x1D-0x20) and three physical buffers to CStatusTable (game/statustable.h).
// Placeholder names.
#include "cg1/statemachine.h"
#include "gamemodes/savestate.h"
#include "game/statustable.h"
#include "game/locks.h"
#include "core/defs.h"
#include "core/maths.h"

// XAPI (not LTCG).
extern "C" void __stdcall XPhysicalFree(void *address);


// class C_vt_003AAE28: gamemodes/saveflow.h
#include "gamemodes/saveflow.h"

static const CgsID kSaveFlowIdle = 0x93CB4D00AA95607Fui64;

// The derived status table (0x3F9CC0): gamemodes/statustable_aae48.h.
#include "gamemodes/statustable_aae48.h"

static inline CLock &RecLock(CStatusRec &r)
{
    return *reinterpret_cast<CLock *>(&r.state);
}

// CLock::TryAcquire (0x18BB0) written out: the game inlines it here for the types this class adds.
// TODO(merge): game/locks.h could make TryAcquire an inline.
static inline int TryAcquireInline(CLock &lock, int id)
{
    if (lock.owner >= 0 && lock.owner != id)
        return 0;
    if (lock.busy != 0)
        return 0;
    lock.busy = -1;
    return lock.value;
}

// FUNCTION: 0x00022ef0
// Caller 0x18660: g_saveFlow.Init(...). Enters the idle state (SetState written out).
void C_vt_003AAE28::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    CStateMachine::Init(context, table, clock);
    CState *next = FindState(kSaveFlowIdle);
    if (m_current != next) {
        OnLeave(next, 0);
        CState *prev = m_current;
        m_current = next;
        if (m_clock) {
            m_enterTime = m_clock->m_time;
            if (next)
                next->m_enterTime = m_clock->m_time;
        }
        OnEnter(prev, 0);
    }
}

static inline void InitLockEntry(CLock &l, int owner, int size, unsigned char *p)
{
    l.busy = 0;
    l.owner = owner;
    l.pad = size;
    l.value = (int)p;
}

// owner then busy only (the run 7..14: the game stores every entry's pair before any value or size).
static inline void InitLockHead(CLock &l, int owner)
{
    l.owner = owner;
    l.busy = 0;
}

// FUNCTION: 0x00022f60 (NONMATCHING w60f: no change (335, analysis only: the first diff is at the 146..150 run, where the game keeps each entry's {busy, owner, value, pad} stores together and shares a size register (`mov edx,0x80000` for L146.pad) while ours hoists the three `lea` value stores (0x930 / 0x940 / 0x950) above every edi store; the raw per-entry order is already what the source has, so this is the scheduler's tie-break on the shared zero register edi, not statement order); w49h: no change (335; conv agrees; frame 8 vs 0x14: ours spills three table constants (ebx -1, ebx, ebp) to [esp+0x18..0x20] at the end where the game keeps them in registers, a register-pressure difference of the late runs); w18d 382 -> 335: the run 7..14 as InitLockHead (owner, busy) calls: an inlined helper keeps its stores together and in order, where raw `L[i].owner/.busy` lines are sorted by source register (values, sizes, ebx, edi) by the scheduler: 382 -> 335 for the 7..14 run alone; the game's 7..14 values use EBP as lea temp (ours EAX: the 0x4800 constant's web is live there in the game), pads-before-values 362. Per-entry helpers in the game's field orders for 146/147/148/150 (BOVP/BVOP/VBOP) were worse (356; InitLockEntry with the wrong order 369); the next real difference is the 142/143 group, where ours hoists the 0x9d800 size register and L143's value above L142's owner store (game: value, busy, owner, busy, owner, then `mov ebx,0x9d800`), which shifts everything after it (16..21, 24..33, 66..71 are the same hoisting of lea+value stores). Before: esc446 440 -> 382: the entries the game stores in per-entry order (1-5, 1E-20, 15, 144, 151, 149, 23) go through the inline InitLockEntry helper, which keeps each entry's stores together (raw stores get bunched by constant); left: the 7..14, 16..21, 24..33, 66..71 runs where the game shares a constant register and interleaves entries, and frame 8 vs 0x14; tried: raw per-field order from the asm, int vs pointer base locals, loops for the 5 runs, helper for EVERY entry (445: strict per-entry order everywhere), helper value-first (412), helper via a CLock temporary copy (1745))
// Slot 0: allocates the three physical buffers and lays the lock table out over them. Entries
// are {busy, owner, size, ptr} (the CLock view, starting at +4): owner -1 = anyone, 1 and 2 = the
// two modes.
void C_vt_003AAE48::V00()
{
    CLock *L = reinterpret_cast<CLock *>(reinterpret_cast<char *>(this) + 4);
    mode = -1;
    m_988 = 0;
    m_buffers[0] = XPhysicalAlloc(0x3c3e00, MAXULONG_PTR, 0, 4);
    m_buffers[1] = XPhysicalAlloc(0x1a37000, MAXULONG_PTR, 0, 4);
    void *b2 = XPhysicalAlloc(0x20c00, MAXULONG_PTR, 0, 0x404);
    unsigned char *b0 = static_cast<unsigned char *>(m_buffers[0]);
    unsigned char *b1 = static_cast<unsigned char *>(m_buffers[1]);
    m_buffers[2] = b2;
    L[0].busy = 0;
    L[0].value = (int)b0;
    L[0].owner = -1;
    L[0].pad = 0x180000;
    InitLockEntry(L[1], -1, 0x41800, b0 + 0x180000);
    InitLockEntry(L[2], -1, 0x1000, b0 + 0x1c1800);
    InitLockEntry(L[3], -1, 0x5000, b0 + 0x1c2800);
    InitLockEntry(L[4], -1, 0x9800, b0 + 0x1c7800);
    InitLockEntry(m_lock1E, -1, 0x801c0, b0 + 0x1d1000);
    InitLockEntry(m_lock1F, -1, 0x20000, b0 + 0x251200);
    InitLockEntry(m_lock20, -1, 0x102000, b0 + 0x271200);
    InitLockEntry(L[5], -1, 0x8000, b0 + 0x373200);
    L[6].busy = 0;
    L[6].value = (int)(b0 + 0x37b600);
    L[6].owner = -1;
    L[6].pad = 0x4000;
    m_lock1D.busy = 0;
    m_lock1D.value = (int)b2;
    m_lock1D.owner = -1;
    m_lock1D.pad = 0x20c00;
    InitLockEntry(L[15], -1, 0x20800, b0 + 0x3a3600);
    InitLockHead(L[7], -1);
    InitLockHead(L[8], -1);
    InitLockHead(L[9], -1);
    InitLockHead(L[10], -1);
    InitLockHead(L[11], -1);
    InitLockHead(L[12], -1);
    InitLockHead(L[13], -1);
    InitLockHead(L[14], -1);
    L[7].value = (int)(b0 + 0x37f600);
    L[8].value = (int)(b0 + 0x383e00);
    L[9].value = (int)(b0 + 0x388600);
    L[10].value = (int)(b0 + 0x38ce00);
    L[7].pad = 18432;
    L[8].pad = 18432;
    L[9].pad = 18432;
    L[10].pad = 18432;
    L[11].pad = 18432;
    L[12].pad = 18432;
    L[13].pad = 18432;
    L[14].pad = 18432;
    L[11].value = (int)(b0 + 0x391600);
    L[12].value = (int)(b0 + 0x395e00);
    L[13].value = (int)(b0 + 0x39a600);
    L[14].value = (int)(b0 + 0x39ee00);
    L[142].value = (int)b1;
    L[142].busy = 0;
    L[142].owner = 0;
    L[143].busy = 0;
    L[143].owner = 0;
    L[142].pad = 645120;
    L[143].pad = 645120;
    L[143].value = (int)(b1 + 0x9d800);
    InitLockEntry(L[144], 0, 0x20000, b1 + 0x13b000);
    L[146].busy = 0;
    L[146].owner = 0;
    L[146].value = (int)(b1 + 0x15b000);
    L[146].pad = 524288;
    L[147].busy = 0;
    L[147].value = (int)(b1 + 0x1db000);
    L[147].owner = 0;
    L[147].pad = 0x100000;
    L[148].value = (int)(b1 + 0x2db000);
    L[148].busy = 0;
    L[148].owner = 0;
    L[148].pad = 0xa00000;
    L[150].busy = 0;
    L[150].value = (int)(b1 + 0xcdb400);
    L[150].owner = 0;
    L[150].pad = 0x500000;
    InitLockEntry(L[151], 0, 0x64000, b1 + 0x11db400);
    InitLockEntry(L[149], 0, 0x400, b1 + 0xcdb000);
    L[16].value = (int)b1;
    L[16].busy = 0;
    L[16].pad = 645120;
    L[17].busy = 0;
    L[17].pad = 645120;
    L[18].busy = 0;
    L[18].pad = 645120;
    L[19].busy = 0;
    L[19].pad = 645120;
    L[20].busy = 0;
    L[20].pad = 645120;
    L[21].busy = 0;
    L[21].pad = 645120;
    L[16].owner = 1;
    L[17].owner = 1;
    L[18].owner = 1;
    L[19].owner = 1;
    L[20].owner = 1;
    L[21].owner = 1;
    L[17].value = (int)(b1 + 0x9d800);
    L[18].value = (int)(b1 + 0x13b000);
    L[19].value = (int)(b1 + 0x1d8800);
    L[20].value = (int)(b1 + 0x276000);
    L[21].value = (int)(b1 + 0x313800);
    m_lock4[0].pad = 524288;
    m_lock4[0].busy = 0;
    m_lock4[0].owner = 1;
    m_lock4[0].value = (int)(b1 + 0x3b1000);
    InitLockEntry(L[23], 1, 0xd00000, b1 + 0x431000);
    L[24].value = (int)(b1 + 0x1131000);
    L[25].value = (int)(b1 + 0x1159000);
    L[26].value = (int)(b1 + 0x1181000);
    L[24].busy = 0;
    L[27].value = (int)(b1 + 0x11a9000);
    L[24].owner = 1;
    L[24].pad = 163840;
    L[25].busy = 0;
    L[25].owner = 1;
    L[25].pad = 163840;
    L[26].busy = 0;
    L[28].value = (int)(b1 + 0x11d1000);
    L[26].owner = 1;
    L[26].pad = 163840;
    L[27].busy = 0;
    L[27].owner = 1;
    L[27].pad = 163840;
    L[28].busy = 0;
    L[28].owner = 1;
    L[28].pad = 163840;
    L[29].busy = 0;
    L[29].value = (int)(b1 + 0x11f9000);
    L[29].pad = 163840;
    L[30].value = (int)(b1 + 0x1221000);
    L[30].pad = 163840;
    L[31].value = (int)(b1 + 0x1249000);
    L[31].pad = 163840;
    L[29].owner = 1;
    L[32].pad = 163840;
    L[30].busy = 0;
    L[30].owner = 1;
    L[33].pad = 163840;
    L[32].value = (int)(b1 + 0x1271000);
    L[31].busy = 0;
    L[31].owner = 1;
    L[32].busy = 0;
    L[32].owner = 1;
    L[33].busy = 0;
    L[33].value = (int)(b1 + 0x1299000);
    L[33].owner = 1;
    {
        int p = (int)b1 + 0x12c1000;
        for (int i = 34; i < 52; i++) {
            L[i].value = p;
            p += 0x18000;
            L[i].busy = 0;
            L[i].owner = 1;
            L[i].pad = 0x18000;
        }
    }
    L[52].value = (int)(b1 + 0x1471000);
    L[52].busy = 0;
    L[52].owner = 1;
    L[52].pad = 0x176000;
    L[53].value = (int)(b1 + 0x15e7000);
    L[53].busy = 0;
    L[53].owner = 1;
    L[53].pad = 0x18000;
    {
        int p = (int)b1 + 0x15ff000;
        for (int i = 54; i < 66; i++) {
            L[i].value = p;
            p += 0x5a000;
            L[i].busy = 0;
            L[i].owner = 1;
            L[i].pad = 0x5a000;
        }
    }
    L[66].value = (int)b1;
    L[66].pad = 645120;
    L[66].busy = 0;
    L[67].value = (int)(b1 + 0x9d800);
    L[67].pad = 645120;
    L[67].busy = 0;
    L[66].owner = 2;
    L[67].owner = 2;
    L[68].value = (int)(b1 + 0x13b000);
    L[68].pad = 645120;
    L[68].busy = 0;
    L[68].owner = 2;
    L[69].pad = 645120;
    L[69].busy = 0;
    L[69].value = (int)(b1 + 0x1d8800);
    L[69].owner = 2;
    L[70].pad = 645120;
    L[70].busy = 0;
    L[70].owner = 2;
    L[70].value = (int)(b1 + 0x276000);
    L[71].pad = 645120;
    L[71].busy = 0;
    L[71].owner = 2;
    L[71].value = (int)(b1 + 0x313800);
    m_lock4[1].value = (int)(b1 + 0x3b1000);
    m_lock4[1].busy = 0;
    m_lock4[1].owner = 2;
    m_lock4[1].pad = 0x80000;
    L[73].value = (int)(b1 + 0x431000);
    L[73].busy = 0;
    L[73].owner = 2;
    L[73].pad = 0xa00000;
    {
        int p = (int)b1 + 0xe31000;
        for (int i = 74; i < 93; i++) {
            L[i].value = p;
            p += 0x28000;
            L[i].busy = 0;
            L[i].owner = 2;
            L[i].pad = 0x28000;
        }
    }
    {
        int p = (int)b1 + 0x1129000;
        for (int i = 93; i < 128; i++) {
            L[i].value = p;
            p += 0x18000;
            L[i].busy = 0;
            L[i].owner = 2;
            L[i].pad = 0x18000;
        }
    }
    L[128].value = (int)(b1 + 0x1471000);
    L[128].busy = 0;
    L[128].owner = 2;
    L[128].pad = 0x176000;
    L[129].value = (int)(b1 + 0x15e7000);
    L[129].busy = 0;
    L[129].owner = 2;
    L[129].pad = 0x18000;
    {
        int p = (int)b1 + 0x15ff000;
        for (int i = 130; i < 142; i++) {
            L[i].value = p;
            p += 0x5a000;
            L[i].busy = 0;
            L[i].owner = 2;
            L[i].pad = 0x5a000;
        }
    }
}

// FUNCTION: 0x000237d0
void C_vt_003AAE48::V01()
{
    XPhysicalFree(m_buffers[0]);
    XPhysicalFree(m_buffers[1]);
    XPhysicalFree(m_buffers[2]);
}

// FUNCTION: 0x00023800
void C_vt_003AAE48::Update()
{
    CStatusTable::Update();
    if (m_lock1D.busy > 0)
        m_lock1D.busy--;
    if (m_lock1E.busy > 0)
        m_lock1E.busy--;
    if (m_lock1F.busy > 0)
        m_lock1F.busy--;
    if (m_lock20.busy > 0)
        m_lock20.busy--;
    if (m_lock4[0].busy > 0)
        m_lock4[0].busy--;
    if (m_lock4[1].busy > 0)
        m_lock4[1].busy--;
}

// FUNCTION: 0x00023870
int C_vt_003AAE48::TryLock(int type, int index)
{
    switch (type) {
    case 0x1D:
        return TryAcquireInline(m_lock1D, mode);
    case 0x1E:
        return TryAcquireInline(m_lock1E, mode);
    case 0x1F:
        return TryAcquireInline(m_lock1F, mode);
    case 0x20:
        return TryAcquireInline(m_lock20, mode);
    case 4:
        if (mode == 0)
            return RecLock(r920).TryAcquire(mode);
        else if (mode == 2)
            return m_lock4[1].TryAcquire(mode);
        else
            return m_lock4[0].TryAcquire(mode);
    default:
        return CStatusTable::TryLock(type, index);
    }
}

// FUNCTION: 0x000239e0
void C_vt_003AAE48::SetDone(int type, int index)
{
    switch (type) {
    case 0x1D:
        m_lock1D.busy = kStatusDone;
        break;
    case 0x1E:
        m_lock1E.busy = kStatusDone;
        break;
    case 0x20:
        m_lock20.busy = kStatusDone;
        break;
    case 0x1F:
        m_lock1F.busy = kStatusDone;
        break;
    case 4:
        if (mode == 0)
            r920.state = kStatusDone;
        else if (mode == 2)
            m_lock4[1].busy = kStatusDone;
        else
            m_lock4[0].busy = kStatusDone;
        break;
    default:
        CStatusTable::SetDone(type, index);
        break;
    }
}

// FUNCTION: 0x00023b00
int C_vt_003AAE48::GetValue(int type)
{
    switch (type) {
    case 0x1D:
        return m_lock1D.pad;
    case 0x1E:
        return m_lock1E.pad;
    case 0x1F:
        return m_lock1F.pad;
    case 0x20:
        return m_lock20.pad;
    case 4:
        if (mode == 0)
            return r920.value;
        else if (mode == 2)
            return m_lock4[1].pad;
        else
            return m_lock4[0].pad;
    default:
        return CStatusTable::GetValue(type);
    }
}

// FUNCTION: 0x00023ab0
// Slot 5: for type 0xD, the id of the first record of the current mode's group when that group
// is unowned or owned by the current mode; 0 otherwise. Non-virtual here: the base declares slot 5 as void V05().
// Early `return 0`s plus a local copy of mode (kept in a register, not folded to 2) match (M39).
int C_vt_003AAE48::GetOwnerValue(int type, int index)
{
    if (type != 0xD)
        return 0;
    int m = mode;
    if (mode == 2) {
        if (r810.f8 < 0 || r810.f8 == m)
            return r820[0].id;
        return 0;
    }
    if (r350.f8 < 0 || r350.f8 == m)
        return r360[0].id;
    return 0;
}

// FUNCTION: 0x00023bb0 ?MinF@@
// Out-of-line copy of the core/maths.h inline, called (cdecl) from the AI at 0x16CCDC/0x16D07C.
HEADER_INLINE(float MinF(float a, float b))
