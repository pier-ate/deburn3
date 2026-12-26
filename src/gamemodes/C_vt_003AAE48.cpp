// The save-flow owner's Init and the game's status table (config/tu_split.csv tu 33,
// 0x22EF0-0x23BD0). 0x22EF0 is slot 0 of g_saveFlow's class (vtable 0x3AAE28); the rest are
// slots of the derived status table at 0x3F9CC0 (vtable 0x3AAE48), which adds six locks
// (types 4 and 0x1D-0x20) and three physical buffers to CStatusTable (game/statustable.h).
// Placeholder names.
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "cg1/statemachine.h"
#include "gamemodes/savestate.h"
#include "game/statustable.h"
#include "game/locks.h"
#include "core/defs.h"
#include "core/maths.h"

// The file's own constants, in the game's order (row 35 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/startvalue.h"
const float krLightDamageBoost = 0.95f;
const float krHeavyDamageBoost = 0.7f;
const float krPartEffectTime   = 0.5f;
const int kiPartPriority[7] = { 3, 6, 0, 1, 5, 4, 2 };              // part types in the order they come off
const float krTimerBStart      = 10.0f;
const float krTimerCStart      = 4.0f;
const float krTimerCRestart    = 4.0f;

const float krCrashCost[9] = { StartValue(0.04f), StartValue(0.04f), StartValue(0.0f), StartValue(0.0f), StartValue(0.0f), StartValue(0.0f), StartValue(0.025f), StartValue(0.15f), StartValue(0.15f) }; // 0x004D58D0 0.04 0.04 0 0 0 0 0.025 0.15 0.15 boost drained per reason

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants35(float r) { return r * krTimerBStart + r * krTimerCStart + r * krTimerCRestart; }

// XAPI (not LTCG).
extern "C" void __stdcall XPhysicalFree(void *address);


// class C_vt_003AAE28: gamemodes/saveflow.h
#include "gamemodes/saveflow.h"

static const CgsID kSaveFlowIdle = 0x93CB4D00AA95607Fui64;

// The derived status table (0x3F9CC0): gamemodes/statustable_aae48.h.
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

// FUNCTION: 0x00023bb0 ?MinF@@
// Out-of-line copy of the core/maths.h inline, called (cdecl) from the AI at 0x16CCDC/0x16D07C.
HEADER_INLINE(float MinF(float a, float b))

// ---- gamemodes_002.cpp before the merge (tools/filemerge.py) ----
struct CFrontEndRequest;

extern CFrontEndRequest g_frontEndRequest;      // 0x00463C78
extern class CMenuFlow g_menuFlow;  // 0x00567170
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner, vtable 0x3AC188)
void __stdcall Func_61FC0(const void *request);                   // 0x00061FC0 (frontend/loadscreen.cpp)

static const CgsID kFrontEndReturnState = 0x94413EA3518C496Cui64;

// FUNCTION: 0x00023bd0
// Called from a mode's update (0x267FF) once its end timer has run out.
// The game pushes &g_frontEndFlow (SetState keeps `this` and the id on the stack, ret 0xC) and
// Func_61FC0 pops its own argument (__stdcall).
void ReturnToFrontEnd()
{
    if (!g_noFrontEndReturn) {
        g_game.current->owner->Slot7();
        Func_61FC0(&g_frontEndRequest);
        g_frontEndFlow.SetState(kFrontEndReturnState, 0);
    }
}

// FUNCTION: 0x00023c10
// ICF keeps this copy for every `return false` virtual in the game (211 vtable slots).
bool CB3GameMode::Slot63()
{
    return false;
}

// FUNCTION: 0x00023c20
void CB3GameMode::DrainBoost(CRacer *racer, int unused, int reason)
{
    bool nearlyEmpty = racer->progress.boost < g_k3A69C4;
    float amount;

    switch (reason) {
    case BOOSTDRAIN_0:
    case BOOSTDRAIN_1:
    case BOOSTDRAIN_2:
    case BOOSTDRAIN_3:
    case BOOSTDRAIN_7:
    case BOOSTDRAIN_8:
        amount = krCrashCost[reason];
        break;
    case BOOSTDRAIN_4:
    case BOOSTDRAIN_5:
    case BOOSTDRAIN_6:
        amount = krCrashCost[reason] * g_frameTime;
        break;
    default:
        amount = 0.0f;
        break;
    }

    if (reason == BOOSTDRAIN_7 || reason == BOOSTDRAIN_8) {
        if (nearlyEmpty)
            amount = racer->progress.boost;
        else if (amount >= racer->progress.boost)
            amount = racer->progress.boost - g_k3A7ED8;
    }

    racer->progress.boost -= amount;
    if (racer->progress.boost < 0.0f)
        racer->progress.boost = 0.0f;
}

// ---- gamemodes_003.cpp before the merge (tools/filemerge.py) ----
// Index of the first part of the given type, or -1.
static inline int FindPart(const CPartLayout *layout, int type)
{
    for (int i = 0; i < layout->m_numParts; i++) {
        if (layout->m_partType[i] == type)
            return i;
    }
    return -1;
}

// FUNCTION: 0x00023cf0
// Knocks the first attached part (in priority order) loose. Called with the racer in EAX.
void DetachNextPart(CRacer *racer)
{
    CCarEntity *car = g_playerSlots[racer->progress.slot].car;
    CPartLayout *layout = CarDef(car)->m_layout;
    int numParts = layout->m_numParts;

    for (int k = 0; k < 7; k++) {
        int type = kiPartPriority[k];
        int part = -1;
        for (int i = 0; i < numParts; i++) {
            if (type == layout->m_partType[i]) {
                part = i;
                break;
            }
        }
        if (part >= 0 && CarDamage(car)->m_partState[part] == PART_ATTACHED) {
            if (car->m_control == 1)
                CarEffects(car)->FlashPart(car, part, 1.0f, krPartEffectTime);
            CarEffects(car)->PlayEffect(car, *(const CgsID *)&racer->progress.snapA, 1.0f, krPartEffectTime);
            char &state = CarDamage(car)->m_partState[part];
            if (state == PART_ATTACHED || state == PART_LOOSE)
                state = PART_DETACHED;
            return;
        }
    }
}

// m3s: 42 -> 4 found, not used (below 0 only the note): in phase 1, equal-arm ternaries on both words of the PlayEffect call,
// `l ? car->m_racer->progress.snapA : car->m_racer->progress.snapA` (the same for snapB), together with the detach written as
// phase 2 has it, `if (state == PART_ATTACHED || state == PART_LOOSE) state = PART_DETACHED;` (each alone 59-68). Left then:
// the racer in EAX and snapB in ECX (game ECX, EDX). 137 forms; arms on the racer, the effects, the car, the part, the guard or
// the control test, nested arms, locals in either order all stay at 4.
// h13c: 42 holds (11 forms: effect call per arm 160, part state through a reference / switch / inline).
// m5s (21 forms, 42 holds): equal arms on snapA 41, on snapB 47, on both 59 (fewer register rows, but the state's address is formed
// before its load, 3 instructions short); on the racer, the car or the damage pointer 42-47.
// FUNCTION: 0x00023de0 (MATCH m5b 42 -> 0: PlayEffect takes one CgsID, and phase 1's detach is one `||` test. History: h10c: 42 after 15 forms of the effect call and the detach as inlines with locals; h5h: 42 holds after ~175 forms and every FlashPart / PlayEffect parameter order; the scratch
// registers run one step off from 0x23F8B to 0x240B8. Older: phase-1 detach block: game loads the state through ECX=[car+0xCC4] then `lea ecx` and stores via [ecx], ours stores [eax+ebp+0x4B2] (1 byte shorter), plus eax/ecx/edx naming at the PlayEffect set-up and the IsStructuralPart table; tried: hoisted type/count locals, state read forms, char&/char* state locals, damage local before/after the effects, do-while phase 2; esc154: a forceinline `DetachIfOn(char *p)` / `(char &s)` helper for the phase-1 store 68 (the game's phase 2 is the lea-first form, phase 1 loads [ecx+ebp+0x4B2] before its lea); the PlayEffect set-up and the d load are an EAX/ECX rename (game racer=ECX, d=ECX; ours EAX); hk3_35: pointer-walk outer loop over g_playerSlots (ps++) 44 = same, CCarEntity** walk 52, `char *p = &CarDamage(car)->...` re-evaluated after PlayEffect 68, `CRacer *racer` local 44 = same, `char *p` ptr-read form 68; the UpdateCarParts-only driver (build/agent_hk3_35/drv_upd.cpp) shows no diff rows for 0x23de0 (rows print for DetachNextPart only), so the remaining diff is unseen; suspect: the PlayEffect stand-in (this=EBX via asm xor esi/edi, the notes' "NOT yet reproduced") sets the post-call register homes (racer ECX vs EAX), and the phase-1 store form; best score 44; esc239: the decompdecomp rewrite below (index loops, re-read state tests) scores 42)
// h18c (42 holds): the car at each place of FlashPart's and PlayEffect's parameter lists, header, stand-ins and all
// callers changed together (20 builds): 42; the two words as one 64-bit id: 55; racer / words / damage / state in array
// elements (34 forms): 42 at best.
// f9a (42 holds): every row left is an EAX/ECX/EDX name from phase 1's PlayEffect set-up to the first load of
// phase 2 (game racer=ECX, snapB=EDX, snapA=EAX, then damage=ECX / state=AL; ours EAX/ECX/EDX, EAX / CL); phase 2,
// with the same calls, agrees. xmmclobber.py --gp: no callee pair differs. Tried in phase 1: snapA/snapB int locals
// in either order 42 (same code), a `char s` local for the first state test 42 (same code), the detach as one
// `||` test, a `char &` or a switch 68-72.
void UpdateCarParts()
{
    for (int slot = 0; slot < g_raceState.numRacers; slot++) {
        int count = 0;
        CCarEntity *car = g_playerSlots[slot].car;
        int numParts;
        if (CarPartsLocked(car)) {
            continue;
        }
        if (car->m_racer->progress.boost < krHeavyDamageBoost) {
            CarDamage(car)->m_level = 2;
        } else if (car->m_racer->progress.boost < krLightDamageBoost) {
            CarDamage(car)->m_level = 1;
        }
        CPartLayout *layout = CarDef(car)->m_layout;
        numParts = layout->m_numParts;
        for (int i = 0; i < numParts; i++) {
            char state = CarDamage(car)->m_partState[i];
            if (state != PART_GONE3 && state != PART_GONE4) {
                if (IsStructuralPart(layout->m_partType[i])) {
                    count++;
                }
            }
        }
        int kept = (int)((float) numParts * MinF(0.1f + car->m_racer->progress.boost, 1.0f));
        int excess = count - kept;
        while (excess > 0) {
            for (int k = 0; k < 7; k++) {
                CPartLayout *l = CarDef(car)->m_layout;
                int type = kiPartPriority[k];
                int part = -1;
                for (int i = 0; i < (l->m_numParts); i++) {
                    if (type == l->m_partType[i]) {
                        part = i;
                        break;
                    }
                }
                if (part >= 0) {
                    if (CarDamage(car)->m_partState[part] == PART_ATTACHED) {
                        if (car->m_control == 1) {
                            CarEffects(car)->FlashPart(car, part, 1.0f, krPartEffectTime);
                        }
                        CarEffects(car)->PlayEffect(car, *(const CgsID *)&car->m_racer->progress.snapA, 1.0f, krPartEffectTime);
                        if (CarDamage(car)->m_partState[part] == PART_ATTACHED || CarDamage(car)->m_partState[part] == PART_LOOSE) {
                            CarDamage(car)->m_partState[part] = PART_DETACHED;
                        }
                    }
                    if (PART_DETACHED == CarDamage(car)->m_partState[part]) {
                        if (IsStructuralPart(CarDef(car)->m_layout->m_partType[part])) {
                            DetachPart(car, part);
                            excess--;
                            break;
                        }
                    }
                }
            }
        }
        {
            int loose = 0;
            for (int i = 0; i < numParts; i++) {
                char state = CarDamage(car)->m_partState[i];
                if (PART_ATTACHED == state || PART_LOOSE == state) {
                    loose++;
                }
            }
            excess = loose - kept;
        }
        while (excess > 0) {
            CPartLayout *l = CarDef(car)->m_layout;
            for (int k = 0; k < 7; k++) {
                int type = kiPartPriority[k];
                int part = -1;
                for (int i = 0; i < (l->m_numParts); i++) {
                    if (type == l->m_partType[i]) {
                        part = i;
                        break;
                    }
                }
                if (part >= 0) {
                    char s = CarDamage(car)->m_partState[part];
                    if (s == PART_ATTACHED || s == PART_LOOSE) {
                        if (car->m_control == 1) {
                            CarEffects(car)->FlashPart(car, part, 1.0f, krPartEffectTime);
                        }
                        CarEffects(car)->PlayEffect(car, *(const CgsID *)&car->m_racer->progress.snapA, 1.0f, krPartEffectTime);
                        if (CarDamage(car)->m_partState[part] == PART_ATTACHED || CarDamage(car)->m_partState[part] == PART_LOOSE) {
                            CarDamage(car)->m_partState[part] = PART_DETACHED;
                        }
                        excess--;
                        break;
                    }
                }
            }
        }
    }
}

// ---- gamemodes_004.cpp before the merge (tools/filemerge.py) ----
// FUNCTION: 0x000241a0
// Racer in EDX; the slot-3 call is a tail jump.
void RefillBoost(CRacer *racer)
{
    CRacerSlotObject *object = g_racerSlots[racer->progress.slot].m_object;
    racer->progress.boost = 1.0f;
    object->OnBoostRefilled();
}

// FUNCTION: 0x000241d0
// Slot 57 of most modes. `this` and `unused` are dropped by LTCG (ret 0xC).
void CB3GameMode::GetQueryValue(int unused, const CModeQuery *query, int *out)
{
    *out = query->m_value;
}

// ---- gamemodes_005.cpp before the merge (tools/filemerge.py) ----
// Game-mode rule objects inside g_game whose races don't count towards the goals.
#define g_teamRules2 IN_OBJECT(g_game, 0x2db54, CB3GameMode *)  // 0x004D4CF4 (g_game+0x2DB54)
#define g_modeNoGoalsB IN_OBJECT(g_game, 0x2dbac, CB3GameMode *)  // 0x004D4D4C (g_game+0x2DBAC)
#define g_teamRules3 IN_OBJECT(g_game, 0x2dc5c, CB3GameMode *)  // 0x004D4DFC (g_game+0x2DC5C)

// FUNCTION: 0x000241e0
void CB3GameMode::ResetForRace()
{
    for (int i = 0; i < g_raceState.numLocal; i++) {
        m_timerA[i] = 0.0f;
        m_timerB[i] = 10.0f;     // the game loads 0x3A7F34 (g_k3A7F34); referencing it breaks the harness match (p576)
        m_timerC[i] = 4.0f;
    }
    if (g_profile)
        g_raceStats.Reset(g_calculatedData.m_targetMet);
}

// FUNCTION: 0x000242d0
int CB3GameMode::Slot60(int value)
{
    return value;
}

// FUNCTION: 0x000242e0
// (f8b: 25 -> MATCH with the function pinned in the driver, no source change; see the note under this one.
// History: esc599: racer read through `CRacer *const *pr = &racer`, `CRacer *&`, `CRacer *const &` (to make it a non-enregistered param whose loads CSE late): all 25; permuter 600 s 25; push ebp/load of racer at entry instead of just before first use - lazy save; tried: early-return mode checks, forceinline helper for the racer block, progress pointer local, racer early returns, virtual caller using racer after the call; suspect: shrink-wrapping of a stack param's EBP home, see rules esc23 Lazy saves; best score 25; f7b: all 25: racer tests in a nested if, the mode test / the goal loop / the message stores as `static __forceinline` helpers, `if (set) {..}`, `CRacer *const racer`, a `shown` copy for the message, a second call site in the driver; our code is the game's except that `push ebp; mov ebp,[racer]` sits at entry, not in the block after the mode tests)
// f8b lab (build/agent_f8b/gm, 11 builds): the entry `push ebp; mov ebp,[racer]` stays when any one part is
// removed (the `!set` return, Slot44, Record, three of the mode tests, one racer test, the loop, the flag local).
// Without the two message stores racer becomes an ESI register parameter (ret 4): unpinned, racer is a
// register-candidate parameter that LTCG leaves on the stack, and such a parameter is loaded into its register in
// the entry block. With the convention fixed (PIN_METHOD in harness/gamemodes/gamemodes_005.drv.cpp) the load and
// the EBP save sink to the block that dominates racer's uses, as in the game. The game's 0x242E0 is in no vtable
// and both callers (the slot-23 overrides 0x278B0 / 0x29DF0; the base slot holds NopArg 0x249B0) push both
// arguments. Why the game keeps the convention fixed is open, so the whole-program link may still differ
// (follow-up in docs/research/batches/f8b.md).
void CB3GameMode::RecordGoals(const CRaceEvent *event, CRacer *racer)
{
    const CGoalSet *set = reinterpret_cast<const CGoalSet *>(g_profile);
    if (!set)
        return;
    g_raceStats.Record(event, Slot44());
    CB3GameMode *mode = g_game.current->mode;
    if (g_game.current != &g_special && mode != &g_teamRules2 && mode != &g_modeNoGoalsB &&
        mode != &g_teamRules3 && racer->progress.kind == 0 && racer->progress.playerIndex == 0) {
        bool any = false;
        for (int i = 0; i < kNumGoals; i++) {
            if (!g_raceStats.goalMet[i] && IsGoalMet(set, i)) {
                g_raceStats.goalMet[i] = true;
                any = true;
            }
        }
        if (any) {
            racer->progress.message = 0x91;
            racer->progress.messageTime = 1.0f;
        }
    }
}

#ifdef B3_WHOLE_PROGRAM
// Link-only (g17; the form of g9's LinkOnly_MusicStreamUpdate / g11's LinkOnly_FxMemberPins): this function is NOT
// in the image; nothing references it and /OPT:REF drops it. RecordGoals 0x242E0 keeps its DECLARED convention
// in the game (this=ECX, event and racer pushed, ret 8) and, with it, the `push ebp; mov ebp,[racer]` sunk to the
// block that uses racer. No image function explains that: both callers (0x278B0, 0x29DF0) are direct calls that
// push both arguments, 0x242E0 is in no vtable and a raw dword scan of the image finds no pointer to it (g4), and
// f8b's 11 builds show that an unpinned RecordGoals loads racer in the entry block whatever the body looks like,
// while a function whose address is taken (R1) gets the game's code with no source change. So the original
// took its address somewhere the linker removed (a virtual slot of a class that is never constructed is the
// likely form). Whole-program link only: the harness driver pins it with PIN_METHOD.
void LinkOnly_RecordGoalsPin(void (CB3GameMode::**record)(const CRaceEvent *, CRacer *))
{
    *record = &CB3GameMode::RecordGoals;
}
#endif

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
C_vt_003AAE48 g_statusTable;                             // 0x003F9CC0 (q33x: from core/objdata.cpp, the data of row 34)
// p5x: its vtable 0x3AAE48. Slot 5 is GetOwnerValue 0x23AB0 (declared outside the vtable, gamemodes/statustable_aae48.h); the base's slots 0
// and 1 stand only in the base's own vtable, which nothing uses.
#pragma comment(linker, "/alternatename:?V05@CStatusTable@@UAEXXZ=?GetOwnerValue@C_vt_003AAE48@@QAEHHH@Z")
#pragma comment(linker, "/alternatename:?V00@CStatusTable@@UAEXXZ=?V00@C_vt_003AAE48@@UAEXXZ")
#pragma comment(linker, "/alternatename:?V01@CStatusTable@@UAEXXZ=?V01@C_vt_003AAE48@@UAEXXZ")
// ==== end of data ====
