// The save-flow owner's Init (0x22EF0, slot 0 of g_saveFlow's class, vtable 0x3AAE28) and the game's status table (0x22F60-0x23B00, vtable 0x3AAE48),
// which adds six locks (types 4 and 0x1D-0x20) and three physical buffers to CStatusTable (game/statustable.h). Placeholder names.
// Row 34 of config/xcu/header_profiles.csv. Part of C_vt_003AAE48.cpp until dp1:
// the game's status table g_statusTable (0x3F9CC0) stands right behind this row's header vectors (0x3F9C50-0x3F9CBF) and in front of row 35's.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "cg1/statemachine.h"
#include "gamemodes/savestate.h"
#include "game/statustable.h"
#include "game/locks.h"
#include "core/defs.h"
#include "core/maths.h"
#include "core/startvalue.h"

// XAPI (not LTCG).
extern "C" void __stdcall XPhysicalFree(void *address);
#include "gamemodes/saveflow.h"

static const CgsID kSaveFlowIdle = 0x93CB4D00AA95607Fui64;
#include "gamemodes/statustable_aae48.h"
#include "core/inobject.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "gamemodes/task.h"
#include "core/rdataconst.h"
#include "game/racers.h"
#include "gamemodes/carparts.h"
#include "gamemodes/racestats.h"
#include "game/savegame.h"              // g_profile
#include "profile/calculateddata.h"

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
    l.value = (int)p;
    l.owner = owner;
    l.size = size;
}

// FUNCTION: 0x00022f60 (MATCH since h9c, 335 -> 0: every entry through one inline setter in the order busy, value, owner,
// size; the equal-step runs are loops the compiler unrolls (335 -> 300); each user of buffer 1 has its own base local loaded
// from m_buffers[1], so base + offset sums are not shared between the groups (300 -> 0). Older notes: w60f: no change (335, analysis only: the first diff is at the 146..150 run, where the game keeps each entry's {busy, owner, value, pad} stores together and shares a size register (`mov edx,0x80000` for L146.pad) while ours hoists the three `lea` value stores (0x930 / 0x940 / 0x950) above every edi store; the raw per-entry order is already what the source has, so this is the scheduler's tie-break on the shared zero register edi, not statement order); w49h: no change (335; conv agrees; frame 8 vs 0x14: ours spills three table constants (ebx -1, ebx, ebp) to [esp+0x18..0x20] at the end where the game keeps them in registers, a register-pressure difference of the late runs); w18d 382 -> 335: the run 7..14 as InitLockHead (owner, busy) calls: an inlined helper keeps its stores together and in order, where raw `L[i].owner/.busy` lines are sorted by source register (values, sizes, ebx, edi) by the scheduler: 382 -> 335 for the 7..14 run alone; the game's 7..14 values use EBP as lea temp (ours EAX: the 0x4800 constant's web is live there in the game), pads-before-values 362. Per-entry helpers in the game's field orders for 146/147/148/150 (BOVP/BVOP/VBOP) were worse (356; InitLockEntry with the wrong order 369); the next real difference is the 142/143 group, where ours hoists the 0x9d800 size register and L143's value above L142's owner store (game: value, busy, owner, busy, owner, then `mov ebx,0x9d800`), which shifts everything after it (16..21, 24..33, 66..71 are the same hoisting of lea+value stores). Before: esc446 440 -> 382: the entries the game stores in per-entry order (1-5, 1E-20, 15, 144, 151, 149, 23) go through the inline InitLockEntry helper, which keeps each entry's stores together (raw stores get bunched by constant); left: the 7..14, 16..21, 24..33, 66..71 runs where the game shares a constant register and interleaves entries, and frame 8 vs 0x14; tried: raw per-field order from the asm, int vs pointer base locals, loops for the 5 runs, helper for EVERY entry (445: strict per-entry order everywhere), helper value-first (412), helper via a CLock temporary copy (1745))
// Slot 0: allocates the three physical buffers and lays the lock table out over them. Entries
// are {busy, owner, size, ptr} (the CLock view, starting at +4): owner -1 = anyone, 1 and 2 = the
// two modes.
void C_vt_003AAE48::V00()
{
    CLock *L = reinterpret_cast<CLock *>(reinterpret_cast<char *>(this) + 4);
    mode = -1;
    m_modeHold = 0;
    m_buffers[0] = XPhysicalAlloc(0x3c3e00, MAXULONG_PTR, 0, 4);
    m_buffers[1] = XPhysicalAlloc(0x1a37000, MAXULONG_PTR, 0, 4);
    void *b2 = XPhysicalAlloc(0x20c00, MAXULONG_PTR, 0, 0x404);
    unsigned char *b0 = static_cast<unsigned char *>(m_buffers[0]);
    // The three users of buffer 1, each with its own base (h9c: with one shared base the compiler reuses
    // the base + offset sums across the groups; the game recomputes them).
    unsigned char *shared = static_cast<unsigned char *>(m_buffers[1]);
    unsigned char *one = static_cast<unsigned char *>(m_buffers[1]);
    unsigned char *two = static_cast<unsigned char *>(m_buffers[1]);
    m_buffers[2] = b2;
    InitLockEntry(L[0], -1, 0x180000, b0);
    InitLockEntry(L[1], -1, 0x41800, b0 + 0x180000);
    InitLockEntry(L[2], -1, 0x1000, b0 + 0x1c1800);
    InitLockEntry(L[3], -1, 0x5000, b0 + 0x1c2800);
    InitLockEntry(L[4], -1, 0x9800, b0 + 0x1c7800);
    InitLockEntry(m_lock1E, -1, 0x801c0, b0 + 0x1d1000);
    InitLockEntry(m_lock1F, -1, 0x20000, b0 + 0x251200);
    InitLockEntry(m_lock20, -1, 0x102000, b0 + 0x271200);
    InitLockEntry(L[5], -1, 0x8000, b0 + 0x373200);
    InitLockEntry(L[6], -1, 0x4000, b0 + 0x37b600);
    InitLockEntry(m_lock1D, -1, 0x20c00, static_cast<unsigned char *>(b2));
    InitLockEntry(L[15], -1, 0x20800, b0 + 0x3a3600);
    for (int i = 0; i < 8; i++)
        InitLockEntry(L[7 + i], -1, 0x4800, b0 + 0x37f600 + i * 0x4800);
    for (int i = 0; i < 2; i++)
        InitLockEntry(L[142 + i], 0, 0x9d800, shared + i * 0x9d800);
    InitLockEntry(L[144], 0, 0x20000, shared + 0x13b000);
    InitLockEntry(L[146], 0, 0x80000, shared + 0x15b000);
    InitLockEntry(L[147], 0, 0x100000, shared + 0x1db000);
    InitLockEntry(L[148], 0, 0xa00000, shared + 0x2db000);
    InitLockEntry(L[150], 0, 0x500000, shared + 0xcdb400);
    InitLockEntry(L[151], 0, 0x64000, shared + 0x11db400);
    InitLockEntry(L[149], 0, 0x400, shared + 0xcdb000);
    for (int i = 0; i < 6; i++)
        InitLockEntry(L[16 + i], 1, 0x9d800, one + i * 0x9d800);
    InitLockEntry(m_lock4[0], 1, 0x80000, one + 0x3b1000);
    InitLockEntry(L[23], 1, 0xd00000, one + 0x431000);
    for (int i = 0; i < 10; i++)
        InitLockEntry(L[24 + i], 1, 0x28000, one + 0x1131000 + i * 0x28000);
    for (int i = 0; i < 18; i++)
        InitLockEntry(L[34 + i], 1, 0x18000, one + 0x12c1000 + i * 0x18000);
    InitLockEntry(L[52], 1, 0x176000, one + 0x1471000);
    InitLockEntry(L[53], 1, 0x18000, one + 0x15e7000);
    for (int i = 0; i < 12; i++)
        InitLockEntry(L[54 + i], 1, 0x5a000, one + 0x15ff000 + i * 0x5a000);
    for (int i = 0; i < 6; i++)
        InitLockEntry(L[66 + i], 2, 0x9d800, two + i * 0x9d800);
    InitLockEntry(m_lock4[1], 2, 0x80000, two + 0x3b1000);
    InitLockEntry(L[73], 2, 0xa00000, two + 0x431000);
    for (int i = 0; i < 19; i++)
        InitLockEntry(L[74 + i], 2, 0x28000, two + 0xe31000 + i * 0x28000);
    for (int i = 0; i < 35; i++)
        InitLockEntry(L[93 + i], 2, 0x18000, two + 0x1129000 + i * 0x18000);
    InitLockEntry(L[128], 2, 0x176000, two + 0x1471000);
    InitLockEntry(L[129], 2, 0x18000, two + 0x15e7000);
    for (int i = 0; i < 12; i++)
        InitLockEntry(L[130 + i], 2, 0x5a000, two + 0x15ff000 + i * 0x5a000);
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
            return m_rec924.TryAcquire(mode);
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
            m_rec924.busy = kStatusDone;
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
        if (m_rec814.owner < 0 || m_rec814.owner == m)
            return m_rec814.value;
        return 0;
    }
    if (m_rec354.owner < 0 || m_rec354.owner == m)
        return m_rec354.value;
    return 0;
}

// FUNCTION: 0x00023b00
int C_vt_003AAE48::GetValue(int type)
{
    switch (type) {
    case 0x1D:
        return m_lock1D.size;
    case 0x1E:
        return m_lock1E.size;
    case 0x1F:
        return m_lock1F.size;
    case 0x20:
        return m_lock20.size;
    case 4:
        if (mode == 0)
            return m_rec924.size;
        else if (mode == 2)
            return m_lock4[1].size;
        else
            return m_lock4[0].size;
    default:
        return CStatusTable::GetValue(type);
    }
}

C_vt_003AAE48 g_statusTable;                             // 0x003F9CC0
// p5x: its vtable 0x3AAE48. Slot 5 is GetOwnerValue 0x23AB0 (declared outside the vtable, gamemodes/statustable_aae48.h); the base's slots 0
// and 1 stand only in the base's own vtable, which nothing uses.
#pragma comment(linker, "/alternatename:?V05@CStatusTable@@UAEXXZ=?GetOwnerValue@C_vt_003AAE48@@QAEHHH@Z")
#pragma comment(linker, "/alternatename:?V00@CStatusTable@@UAEXXZ=?V00@C_vt_003AAE48@@UAEXXZ")
#pragma comment(linker, "/alternatename:?V01@CStatusTable@@UAEXXZ=?V01@C_vt_003AAE48@@UAEXXZ")
