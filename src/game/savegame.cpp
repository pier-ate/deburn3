// Save game image and the save-flow entry points (config/tu_split.csv tu 13, 0x182E0-0x18B30,
// .CRT$XCU segment 7). Placeholder names; see include/game/savegame.h.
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include <xtl.h>
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "gamemodes/racestats.h"
#include "core/conv.h"
#include "input/options.h"              // CGameOptions::ApplySound; CSoundMgr (audio/soundmgr.h)
#include "profile/records.h"             // MergeRecords
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 10 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krSaveAlmostOne = 0.999999f;
const float krSaveValue2    = 2.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants10(float r) { return r * krSaveAlmostOne + r * krSaveValue2; }

extern CSaveFlowMaster g_saveFlowMaster;        // 0x003F9A30 (vtable 0x3AAE00)

// The state tables of the two owners and the shared clock.
extern const CStateEntry g_saveFlowStates[];    // 0x003850A8
extern const CStateEntry g_saveMasterStates[];  // 0x00384F68 (profile/profiles.cpp)
#define g_stateClock IN_OBJECT(g_game, 0x7040, CStateClock *)  // 0x004AE1E0

// The copy of the unlocked tables the loader refreshes (profile_001).
#include "profile/calculateddata.h"

// Options applied on load.
#define g_steerX IN_OBJECT(g_graphicsManager.m_screenOffset, 0, float *)  // 0x004D6198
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

// FUNCTION: 0x00018440 ?Load@CSaveGame@@
// Copy a slot back into the live game. The profile goes through memcpy from a pointer taken before
// the first copies (esc660): memcpy sets up count, source, destination in that order (`mov ecx,0x127`
// before `add esi,0xe390`, like the records memcpy below), a struct assignment source, count, destination;
// the pointer local makes the reload of the slot base its own step ahead of the count.
void CSaveGame::Load(int slot)
{
    CONV_STACK_THIS();
    SProfileRecord *profile = g_profile;
    const SProfileRecord *src = &m_slots[slot].profile;
    g_progress = m_slots[slot].progress;
    g_options = m_slots[slot].options;
    ResetProfile(profile);
    memcpy(profile, src, sizeof(SProfileRecord));
    ApplyProfile(profile);
    memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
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

// The profile's timestamp as the 4-byte aggregate Validate copies (esc660).
struct SStampView { unsigned value; };

// FUNCTION: 0x00018510 ?Validate@CSaveGame@@
// 2: the slot is damaged; 1: it differs from what was loaded; 0: unchanged.
// The timestamp is copied as a 4-byte aggregate before the compare (esc660): a scalar local is
// forwarded into the compare and VC then loads the LEFT operand (`mov edx,[m_timestamp]; cmp edx,[ts]`
// or the reverse with the operands swapped); an aggregate copy (or memcpy into a local) is not
// forwarded, so the copy is the load and the compare is the game's `cmp [m_timestamp], edx`.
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
        if (!m_empty[i]) {
            SStampView ts = *(const SStampView *)&(&s->profile)[i].timestamp;
            if (m_timestamp[i] != ts.value)
                return 1;
        }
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
    g_graphicsManager.m_screenOffset.y = g_options.steerY * -0.0075f;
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const CStateEntry g_saveFlowStates[6] = {         // 0x003850A8
    { 0x93CB4D00AA95607Fui64, 24 }, { 0x93CB4D00D778FCEFui64, 48 }, { 0x93CB4D00E7330B63ui64, 80 },
    { 0x93CB4D00BE87CA23ui64, 104 }, { 0x93CB4D008244256Fui64, 136 }, { 0x0000000000000000ui64, 0 },
};
int g_saveDeleteResult;                                  // 0x003F9C20
CSaveGame g_saveGame;                                    // 0x00420C88
SGameProgress g_progress;                                // 0x0044D680
// ==== end of data ====
