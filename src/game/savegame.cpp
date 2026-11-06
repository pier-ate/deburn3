// Save game image and the save-flow entry points (config/tu_split.csv tu 13, 0x182E0-0x18B30,
// .CRT$XCU segment 7). Placeholder names; see include/game/savegame.h.
#include <xtl.h>
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "gamemodes/racestats.h"
#include "core/conv.h"
#include "input/options.h"              // CGameOptions::ApplySound; CSoundMgr (audio/soundmgr.h)
#include "profile/records.h"             // MergeRecords

extern CSaveFlowMaster g_saveFlowMaster;        // 0x003F9A30 (vtable 0x3AAE00)

// The state tables of the two owners and the shared clock.
extern const CStateEntry g_saveFlowStates[];    // 0x003850A8
extern const CStateEntry g_saveMasterStates[];  // 0x00384F68
extern CStateClock       g_stateClock;          // 0x004AE1E0

// The fixed profile blocks the loader refreshes (profile_001).
struct SRecordHead { char data[0x162]; };
extern SRecordHead g_records;           // 0x0044CFC8
extern SRecordHead g_recordsShown;      // 0x0044D4B8

// Options applied on load.
extern float g_steerX;                  // 0x004D6198
extern float g_steerY;                  // 0x004D619C
extern int   g_viewModeA;               // 0x004D075C
extern int   g_viewModeB;               // 0x004D13AC
// Applied with CGameOptions::ApplySound (0x20860, input/options.h; the same 0x40-byte block as
// SGameOptions) and CSoundMgr::ApplyOptions (0x135350, g_soundMgr). The saved records are merged
// with MergeRecords (0x1F6F0, profile/records.h).

static const CgsID kStateSlaveIdle     = 0x93CB4D008244256Fui64;
static const CgsID kStateSlaveSaving   = 0x93CB4D00E7330B63ui64;   // "MCSLAVSAVING"
static const CgsID kStateSlaveLoad     = 0x93CB4D00D778FCEFui64;
static const CgsID kStateSlaveDelete   = 0x93CB4D00BE87CA23ui64;
static const CgsID kStateSlaveReset    = 0x93CB4D00AA95607Fui64;
static const CgsID kStateMasterIdle    = 0x93D12267889D607Fui64;
static const CgsID kStateMasterCancel  = 0x93D12267661960F7ui64;
static const CgsID kStateMasterCheck   = 0x93D1226778721623ui64;

// The flow owners' state variables read here.
extern int g_saveLoadPending;           // 0x003F9BE8
extern int g_saveLoadResult;            // 0x003F9BEC
extern int g_saveDeleteResult;          // 0x003F9C20

// FUNCTION: 0x000182e0 ?CurrentStateId@@
// Out-of-line copy of the header inline (include/cg1/statemachine.h) at the head of this module.
HEADER_INLINE(CgsID CurrentStateId(const CStateMachine *sm))

// Copy at most n characters and terminate at dst[n] (an inline helper: the loop is inlined into Save
// with its own register set).
static inline void CopyName(unsigned short *dst, const unsigned short *src, int n)
{
    unsigned short *end = dst + n;
    *dst = *src;
    while (dst < end) {
        if (*src == 0)
            return;
        *++dst = *++src;
    }
    *end = 0;
}

// FUNCTION: 0x00018300 ?Save@CSaveGame@@
// Fill a slot from the live game, then checksum and sign it.
void CSaveGame::Save(int slot, const unsigned short *name, int resetAll, int resetProfile)
{
    CONV_STACK_THIS();
    SSaveSlot *s = &m_slots[slot];
    s->version = kSaveVersion;
    if (resetAll) {
        for (int i = 0; i < kNumSaveSlots; i++)
            ResetProfile(&m_slots[i].profile);
        m_slots[slot].progress = g_progress;
    }
    m_slots[slot].options = g_options;
    SProfileRecord *record = &m_slots[slot].profile;
    if (resetProfile) {
        ResetProfile(record);
    } else {
        *record = *g_profile;
        record->playTime += m_time - m_loadTime;
    }
    if (name)
        CopyName(m_slots[slot].profile.name, name, 8);
    record->Stamp();
    m_slots[slot].checksum = s->Sum();
    HANDLE h = XCalculateSignatureBegin(XCALCSIG_FLAG_NON_ROAMABLE);
    if (h != INVALID_HANDLE_VALUE) {
        XCalculateSignatureUpdate(h, reinterpret_cast<const BYTE *>(s), 0xE9EC);
        XCalculateSignatureEnd(h, s->signature);
    }
}

// FUNCTION: 0x00018440 ?Load@CSaveGame@@  (NONMATCHING esc565: 600 s permuter 6, no look-alike; the reloaded value is the spilled slot pointer in `this`'s stack home; `mov ecx,0x127` and `add esi,0xe390` swapped before the profile copy; tried: slot pointer local at top/after ResetProfile, memcpy, g_profile, char* base, dword loop, profile local after the copies, SSaveSlot ref/ptr local (6), rec ptr before ResetProfile (7), g_goalSet reloaded per use (10), driver ResetProfile stand-in simplified (Save/others regress); suspect: scheduler tie, maybe the ResetProfile/ApplyProfile stand-ins in the driver, try the real profile_001 bodies; esc322: `SProfileRecord &dst = *profile; dst = ...` and `const SProfileRecord &src = m_slots[slot].profile; *profile = src;` both 6; class: load-fill "ready" (esc281, tools/loadfill.py hint ready); best score 6)
// Copy a slot back into the live game.
void CSaveGame::Load(int slot)
{
    CONV_STACK_THIS();
    SProfileRecord *profile = g_profile;
    g_progress = m_slots[slot].progress;
    g_options = m_slots[slot].options;
    ResetProfile(profile);
    *profile = m_slots[slot].profile;
    ApplyProfile(profile);
    memcpy(&g_recordsShown, &g_records, sizeof(g_records));
    m_loadTime = m_time;
    for (int i = 0; i < kNumSaveSlots; i++) {
        m_timestamp[i] = m_slots[i].profile.timestamp;
        m_empty[i] = m_slots[i].profile.empty != 0;
    }
    m_checksum = m_slots[slot].checksum;
}

// Validate's integrity test (version, checksum, signature), inlined there (esc250, ddc's form).
static __forceinline bool SaveSlotIntact(CSaveGame *save, int slot)
{
    const SSaveSlot *s = &save->m_slots[slot];
    if (s->version != kSaveVersion)
        return false;
    if (save->Checksum(slot) != s->checksum)
        return false;
    return save->VerifySignature(slot);
}

// FUNCTION: 0x00018510 ?Validate@CSaveGame@@  (NONMATCHING best score 1: esc317 class: commutative compare operand order (skip); also tried: m_timestamp - ts != 0 / xor forms (4), m_slots[slot]-based profile (base change does not move the cmp);esc250 ported ddc's forceinline SaveSlotIntact helper and loop form (96 -> 1); left only the timestamp compare direction: the game loads the profile's timestamp and does cmp [m_timestamp], edx, ours cmp edx, [m_timestamp]; `m_timestamp != ts`, `!(m_timestamp == ts)`, a ts temp all load m_timestamp instead (VC loads the left operand). Before: the game places the shared `return 2` after the third test and walks a profile pointer by 0x49C in the one-pass loop; registers at entry match. esc559, all still 1-2 (30 variants + 283 permuter --gen mix variants): (int)/(unsigned) casts on either or both sides, m_timestamp declared int with `(int)` on the profile side, the timestamp in a local before or inside the empty test, a `const unsigned &`, pointer locals, parentheses, `a - b != 0`, `<`/`>` pair. A scan of MATCH functions finds the game's memory-first `cmp [m_timestamp], edx` only where the loaded value is used again later (0x1539B0, 0x19CB40: ltcg-matching.md esc559), which this loop has no visible trace of; best score 1)
// 2: the slot is damaged; 1: it differs from what was loaded; 0: unchanged.
int CSaveGame::Validate(int slot)
{
    SSaveSlot *s = &m_slots[slot];
    if (!SaveSlotIntact(this, slot))
        return 2;
    if (m_checksum != s->checksum)
        return 1;
    for (unsigned i = 0; i < 1; i++) {
        bool empty = (&s->profile)[i].empty != 0;
        if (m_empty[i] != empty)
            return 1;
        if (!m_empty[i] && !((&s->profile)[i].timestamp == m_timestamp[i]))
            return 1;
    }
    return 0;
}

// FUNCTION: 0x000185c0 ?Checksum@CSaveGame@@
unsigned CSaveGame::Checksum(int slot)
{
    const unsigned *p = reinterpret_cast<const unsigned *>(&m_slots[slot]);
    unsigned sum = 0;
    for (int i = 0; i < 0x3A04; i++)
        sum += p[i];
    return sum;
}

// FUNCTION: 0x000185f0 ?VerifySignature@CSaveGame@@
bool CSaveGame::VerifySignature(int slot)
{
    SSaveSlot *s = &m_slots[slot];
    XCALCSIG_SIGNATURE sig;
    HANDLE h = XCalculateSignatureBegin(XCALCSIG_FLAG_NON_ROAMABLE);
    if (h != INVALID_HANDLE_VALUE) {
        XCalculateSignatureUpdate(h, reinterpret_cast<const BYTE *>(s), 0xE9EC);
        XCalculateSignatureEnd(h, &sig);
    }
    int diff = memcmp(&sig, s->signature, kSignatureSize);
    if (diff != 0)
        return false;
    return true;
}

// FUNCTION: 0x00018650 ?Init@CSaveJob@@
void CSaveJob::Init()
{
    static_cast<CSaveFlow &>(g_saveFlow).InitFlow((int)this, g_saveFlowStates, &g_stateClock);
    g_saveFlowMaster.InitFlow((int)&g_saveFlow, g_saveMasterStates, &g_stateClock);
    m_bytes = 0;
    m_5C = 0;
    m_60 = 0;
    m_68 = 0;
    m_slot = 3;
    m_64 = -1;
    g_saveGame.m_checksum = 0;
    memset(g_saveGame.m_empty, 1, sizeof(g_saveGame.m_empty));
    g_saveGame.m_loadTime = 0.0f;
    g_saveGame.m_time = 0.0f;
    unsigned kb = 4;
    for (int i = 0; i < 3; i++)
        kb += (m_blocks[i].size + 0x3FF) / 0x400;
    m_bytes = kb * 0x400;
}

static inline void MarkSlotsEmpty()
{
    for (int i = 0; i < kNumSaveSlots; i++)
        g_saveGame.m_slots[i].profile.empty = true;
}

// FUNCTION: 0x00018700
// Start loading: hand over to the master flow if a load is already running.
void StartLoad()
{
    MarkSlotsEmpty();
    if (CurrentStateId(&g_saveFlow) == kStateSlaveLoad) {
        g_saveLoadResult = 0;
        g_saveLoadPending = 1;
        g_saveFlowMaster.SetState(kStateMasterCancel, 0);
        return;
    }
    g_saveFlow.SetState(kStateSlaveLoad, 0);
}

// FUNCTION: 0x00018790
void StartDelete()
{
    MarkSlotsEmpty();
    if (CurrentStateId(&g_saveFlow) == kStateSlaveDelete) {
        g_saveDeleteResult = 0;
        g_saveFlowMaster.SetState(kStateMasterCancel, 0);
        return;
    }
    g_saveFlow.SetState(kStateSlaveDelete, 0);
}

// FUNCTION: 0x00018810
void StopSaveFlow()
{
    ChangeState(&g_saveFlow, kStateSlaveIdle, 0);
}

// FUNCTION: 0x00018880 ?Start@CSaveJob@@
void CSaveJob::Start(const unsigned short *name, int resetProfile, int slot)
{
    g_saveGame.Save(slot, name, 1, resetProfile);
    m_5C = &m_5C;
    m_60 = &m_current;
    m_slot = slot;
    ChangeState(&g_saveFlow, kStateSlaveSaving, 1);
}

// FUNCTION: 0x00018910
// Load a slot into the game and apply its options.
void __stdcall LoadGame(int slot, int *loaded)
{
    MergeRecords((SRecords *)&g_saveGame.m_slots[slot].progress, (const SRecords *)&g_progress);
    g_saveGame.Load(slot);
    g_viewModeA = g_options.flag3D ? 2 : 5;
    g_viewModeB = g_options.flag3E ? 2 : 5;
    g_steerX = g_options.steerX * 0.0075f;
    g_steerY = g_options.steerY * -0.0075f;
    CGameOptions *options = (CGameOptions *)&g_options;
    options->ApplySound();
    g_soundMgr.ApplyOptions(options);
    *loaded = slot;
}

// FUNCTION: 0x000189c0
void ResetSaveFlows()
{
    ChangeState(&g_saveFlow, kStateSlaveReset, 0);
    ChangeState(&g_saveFlowMaster, kStateMasterIdle, 0);
    if (g_saveDevice.m_state != 0 && g_saveDevice.m_state != 0xD)
        g_saveDevice.Poll(1, 0);
}

// FUNCTION: 0x00018ac0
void CheckSaveFlow()
{
    ChangeState(&g_saveFlowMaster, kStateMasterCheck, 0);
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
int g_saveLoadPending = 0;                               // 0x003f9be8
int g_saveLoadResult = 0;                                // 0x003f9bec
// ==== end datadefs ====
