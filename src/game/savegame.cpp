// The save game: filling it from the live game and back, its checksum and signature, and the functions that start saving,
// loading and formatting. See include/game/savegame.h.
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
#include "core/inobject.h"
#include <xtl.h>
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "gamemodes/racestats.h"
#include "core/conv.h"
#include "input/options.h"              // CGameOptions::ApplySound; CSoundMgr (audio/soundmgr.h)
#include "profile/records.h"             // MergeRecords
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
extern const float g_k384028 = 0.999999f;                // 0x00384028 read by the jolts of the controller (krSaveAlmostOne), not by this file
const float krSaveValue2    = 2.0f;

// A constant the game's file also has; where it reads it is not known. Like the headers' inline functions this one only keeps it in the file.
inline float UnplacedConstants10(float r) { return r * krSaveValue2; }

extern CStateMachine g_memCardSlave;            // 0x003F9A30 (a CB3MemCardSlaveFSM, vtable 0x3AAE00)

// The state tables of the two owners and the shared clock.
extern const CStateEntry g_memCardMasterStates[];    // 0x003850A8
extern const CStateEntry g_memCardSlaveStates[];  // 0x00384F68 (profile/profiles.cpp)
#define g_stateClock IN_OBJECT(g_game, 0x7040, CStateClock *)  // 0x004AE1E0

// The copy of the unlocked tables the loader refreshes (profile/profile).
#include "profile/calculateddata.h"

// Options applied on load.
#define g_screenOffsetX IN_OBJECT(g_graphicsManager.m_screenOffset, 0, float *)  // 0x004D6198
// Applied with CGameOptions::ApplySound (0x20860, input/options.h; the same 0x40-byte block as
// SGameOptions) and CSoundMgr::ApplyOptions (0x135350, g_soundMgr). The saved records are merged
// with MergeRecords (0x1F6F0, profile/records.h).

static const CgsID kStateMasterBootCheck     = 0x93CB4D008244256Fui64;
static const CgsID kStateMasterSaving   = 0x93CB4D00E7330B63ui64;   // "MCMASTSAVING"
static const CgsID kStateMasterPreSaveCheck     = 0x93CB4D00D778FCEFui64;
static const CgsID kStateMasterLoading   = 0x93CB4D00BE87CA23ui64;
static const CgsID kStateMasterIdle    = 0x93CB4D00AA95607Fui64;
static const CgsID kStateSlaveIdle    = 0x93D12267889D607Fui64;
static const CgsID kStateSlaveCheckForCard  = 0x93D12267661960F7ui64;
static const CgsID kStateSlaveFormatting   = 0x93D1226778721623ui64;

// Fields of the save flow's states (saveflow.cpp, CSaveFlowObject) that are set here when a state starts anew.
#define g_preSaveCheckPending IN_OBJECT(g_memCardMaster, 0x48, int *)    // 0x003F9BE8 (m_preSaveCheck.m_checkPending)
#define g_preSaveSlotsDone IN_OBJECT(g_memCardMaster, 0x4c, int *)     // 0x003F9BEC (m_preSaveCheck.m_slotsDone)
#define g_loadSlotsDone IN_OBJECT(g_memCardMaster, 0x80, int *)   // 0x003F9C20 (m_loading.m_slotsDone)

// FUNCTION: 0x000182e0 ?CurrentStateId@@
// The compiler's own copy of the header inline (include/cg1/statemachine.h).
HEADER_INLINE(CgsID CurrentStateId(const CStateMachine *sm))

// Copy at most n characters and terminate at dst[n].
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
// Fill a slot from the live game, then checksum and sign it. With `resetAll` the profiles of all three slots are emptied first (only
// `slot` is written to the disk) and the career progress is copied, which it is not without; with `resetProfile` the slot gets a new profile instead of the live one.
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
// Copy a slot back into the live game. The profile must stay a memcpy from a pointer taken before the first copies.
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

// Validate's integrity test: version, checksum, signature.
static __forceinline bool SaveSlotIntact(CSaveGame *save, int slot)
{
    const SSaveSlot *s = &save->m_slots[slot];
    if (s->version != kSaveVersion)
        return false;
    if (save->Checksum(slot) != s->checksum)
        return false;
    return save->VerifySignature(slot);
}

// ONLY-MATCHING: Validate must copy the profile's timestamp as a struct before the compare.
struct SStampView { unsigned value; };

// FUNCTION: 0x00018510 ?Validate@CSaveGame@@
// Whether the slot is damaged, differs from what was loaded, or is unchanged (ESlotCheck). The loop runs once, so it compares with
// the time stamp of slot 0 whichever slot was asked for: for the others the answer "differs" is not to be trusted. Nobody uses it.
int CSaveGame::Validate(int slot)
{
    SSaveSlot *s = &m_slots[slot];
    if (!SaveSlotIntact(this, slot))
        return SLOTCHECK_DAMAGED;
    if (m_checksum != s->checksum)
        return SLOTCHECK_DIFFERS;
    for (unsigned i = 0; i < 1; i++) {
        bool empty = (&s->profile)[i].empty != 0;
        if (m_empty[i] != empty)
            return SLOTCHECK_DIFFERS;
        if (!m_empty[i]) {
            SStampView ts = *(const SStampView *)&(&s->profile)[i].timestamp;
            if (m_timestamp[i] != ts.value)
                return SLOTCHECK_DIFFERS;
        }
    }
    return SLOTCHECK_SAME;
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
    // Not virtual calls: each names the class's own Init.
    static_cast<CB3MemCardMasterFSM &>(g_memCardMaster).CB3MemCardMasterFSM::Init((int)this, g_memCardMasterStates, &g_stateClock);
    static_cast<CB3MemCardSlaveFSM &>(g_memCardSlave).CB3MemCardSlaveFSM::Init((int)&g_memCardMaster, g_memCardSlaveStates,
                                                                               &g_stateClock);
    m_bytes = 0;
    m_blocksEnd = 0;
    m_block = 0;
    m_68 = 0;
    m_slot = 3;
    m_maxSize = -1;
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
// Before a save: looks what is in the three slots (CB3MCMasterPreSaveCheckState), or starts anew if that already runs.
void StartPreSaveCheck()
{
    MarkSlotsEmpty();
    if (CurrentStateId(&g_memCardMaster) == kStateMasterPreSaveCheck) {
        g_preSaveSlotsDone = 0;
        g_preSaveCheckPending = 1;
        g_memCardSlave.SetState(kStateSlaveCheckForCard, 0);
        return;
    }
    g_memCardMaster.SetState(kStateMasterPreSaveCheck, 0);
}

// FUNCTION: 0x00018790
void StartLoad()
{
    MarkSlotsEmpty();
    if (CurrentStateId(&g_memCardMaster) == kStateMasterLoading) {
        g_loadSlotsDone = 0;
        g_memCardSlave.SetState(kStateSlaveCheckForCard, 0);
        return;
    }
    g_memCardMaster.SetState(kStateMasterLoading, 0);
}

// The check that the game makes at its start: is there room for a save (CB3MCMasterBootCheckState)?
// FUNCTION: 0x00018810
void StartBootCheck()
{
    ChangeState(&g_memCardMaster, kStateMasterBootCheck, 0);
}

// FUNCTION: 0x00018880 ?Start@CSaveJob@@
void CSaveJob::Start(const unsigned short *name, int resetProfile, int slot)
{
    g_saveGame.Save(slot, name, 1, resetProfile);
    m_blocksEnd = &m_current + 1;       // only the one block
    m_block = &m_current;
    m_slot = slot;
    ChangeState(&g_memCardMaster, kStateMasterSaving, 1);
}

// FUNCTION: 0x00018910
// Load a slot into the game and apply its options. The records set since the game started are first merged into the slot's.
void __stdcall LoadGame(int slot, int *loaded)
{
    MergeRecords((SRecords *)&g_saveGame.m_slots[slot].progress, (const SRecords *)&g_progress);
    g_saveGame.Load(slot);
    g_viewModePlayer1 = g_options.chaseView1 ? 2 : 5;         // CAMVIEW_BEHIND or CAMVIEW_BUMPER (race/playerflow.h)
    g_viewModePlayer2 = g_options.chaseView2 ? 2 : 5;
    g_screenOffsetX = g_options.screenX * 0.0075f;
    g_graphicsManager.m_screenOffset.y = g_options.screenY * -0.0075f;
    CGameOptions *options = (CGameOptions *)&g_options;
    options->ApplySound();
    g_soundMgr.ApplyOptions(options);
    *loaded = slot;
}

// FUNCTION: 0x000189c0
void ResetSaveFlows()
{
    ChangeState(&g_memCardMaster, kStateMasterIdle, 0);
    ChangeState(&g_memCardSlave, kStateSlaveIdle, 0);
    if (g_saveDevice.m_state != SAVESTATE_IDLE && g_saveDevice.m_state != SAVESTATE_ERROR)
        g_saveDevice.Poll(SAVEPOLL_LOOK, 0);
}

// FUNCTION: 0x00018ac0
void StartFormat()
{
    ChangeState(&g_memCardSlave, kStateSlaveFormatting, 0);
}

