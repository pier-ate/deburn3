// The memory manager's records: each has an owner mode, a busy count, a value (the address of a memory block) and a
// size. Taking a record, giving it back, its size, and the per-frame countdown of the busy counts.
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
#include "game/locks.h"
#include "game/statustable.h"
#include "gamemodes/savestate.h"
#include "frontend/menuflow.h"

// The file's own constants, in the game's order.
const float krLockSecondsPerFrame = 0.033366702f;                       // 1 / 29.97; no reader found

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants11(float r) { return r * krLockSecondsPerFrame; }

extern CStateMachine g_memCardSlave;  // 0x003F9A30 (vtable 0x3AAE00)

static const CgsID kStateSlaveSaving = 0x93D12267C53B0B63ui64;   // "MCSLAVSAVING"
static const CgsID kStateMasterSaving  = 0x93CB4D00E7330B63ui64;   // "MCMASTSAVING"

// FUNCTION: 0x00018b30
// Saves (again): if the master is in its saving state already, only the slave starts anew, otherwise the master does.
void SwitchSaveFlow()
{
    if (CurrentStateId(&g_memCardMaster) == kStateMasterSaving)
        g_memCardSlave.SetState(kStateSlaveSaving, 1);
    else
        g_memCardMaster.SetState(kStateMasterSaving, 1);
}

// FUNCTION: 0x00018b90
// CStateMachine::Notify on the front-end flow, inlined.
void NotifyMenuFlow(int a, int b)
{
    if (g_menuFlow.m_current)
        g_menuFlow.m_current->OnMessage(STATEMSG_NOTIFY, g_menuFlow.m_context, a, b);
}

// FUNCTION: 0x00018bb0 ?TryAcquire@CLock@@
// Free (busy 0) and not owned by someone else: take it and return its value; otherwise 0.
int CLock::TryAcquire(int id)
{
    if (owner >= 0 && owner != id)
        return 0;
    if (busy != 0)
        return 0;
    // ONLY-MATCHING: the volatile store. ReceiveSnapshot 0x2AEA0, a caller, needs it.
    *(volatile int *)&busy = -1;
    return value;
}

static inline void CountDown(int &n)
{
    if (n > 0)
        n--;
}

// FUNCTION: 0x00018bd0
// Virtual (slot 2 of CB3MemoryManager, game/statustable.h).
// Per-frame: run down every record's busy count, and the mode hold time.
void CB3MemoryManager::Update()
{
    if (m_modeHold > 0 && --m_modeHold == 0)
        mode = MEMMODE_NONE;
    CountDown(m_raceCameraData.busy);
    CountDown(m_snapshotBuffer.busy);
    CountDown(m_loadingScreen[0].busy);
    CountDown(m_loadingScreen[1].busy);
    CountDown(m_loadingScreen[2].busy);
    CountDown(m_loadingScreen[3].busy);
    CountDown(m_loadingScreen[4].busy);
    CountDown(m_loadingScreen[5].busy);
    CountDown(m_loadingScreen[6].busy);
    CountDown(m_loadingScreen[7].busy);
    CountDown(m_loadingScreen[8].busy);
    CountDown(m_globalText.busy);
    CountDown(m_headText.busy);
    CountDown(m_progressionData.busy);
    CountDown(m_racePickups.busy);
    CountDown(m_raceStaticTrack.busy);
    CountDown(m_rec164.busy);
    CountDown(m_raceSharedCarData.busy);
    CountDown(m_raceStreamBlocksA[0].busy);
    CountDown(m_raceStreamBlocksA[1].busy);
    CountDown(m_raceStreamBlocksA[2].busy);
    CountDown(m_raceStreamBlocksA[3].busy);
    CountDown(m_raceStreamBlocksA[4].busy);
    CountDown(m_raceStreamBlocksA[5].busy);
    CountDown(m_raceStreamBlocksA[6].busy);
    CountDown(m_raceStreamBlocksA[7].busy);
    CountDown(m_raceStreamBlocksA[8].busy);
    CountDown(m_raceStreamBlocksA[9].busy);
    for (int i = 0; i < 18; i++)
        CountDown(m_raceStreamBlocksB[i].busy);
    CountDown(m_crashPickups.busy);
    CountDown(m_crashStaticTrack.busy);
    CountDown(m_rec484.busy);
    CountDown(m_crashSharedCarData.busy);
    for (int i = 0; i < 19; i++)
        CountDown(m_crashStreamBlocksA[i].busy);
    for (int i = 0; i < 35; i++)
        CountDown(m_crashStreamBlocksB[i].busy);
    CountDown(m_globalTextures.busy);
    CountDown(m_soundBanks.busy);
    for (int i = 0; i < 12; i++) {
        CountDown(m_raceTrafficModels[i].busy);
        CountDown(m_crashTrafficModels[i].busy);
    }
    CountDown(m_raceCarModels[0].busy);
    CountDown(m_crashCarModels[0].busy);
    CountDown(m_raceCarModels[1].busy);
    CountDown(m_crashCarModels[1].busy);
    CountDown(m_raceCarModels[2].busy);
    CountDown(m_crashCarModels[2].busy);
    CountDown(m_raceCarModels[3].busy);
    CountDown(m_crashCarModels[3].busy);
    CountDown(m_raceCarModels[4].busy);
    CountDown(m_crashCarModels[4].busy);
    CountDown(m_raceCarModels[5].busy);
    CountDown(m_crashCarModels[5].busy);
    CountDown(m_menuCarModels[0].busy);
    CountDown(m_menuCarModels[1].busy);
    CountDown(m_menuEnvironment.busy);
    CountDown(m_rec914.busy);
    CountDown(m_menuStaticTrack.busy);
    CountDown(m_frontEndTextures.busy);
    CountDown(m_moviePackets.busy);
    CountDown(m_stageHeaders.busy);
    CountDown(m_globeData.busy);
    CountDown(m_rec954.busy);
}

// FUNCTION: 0x000190f0
bool CB3MemoryManager::SetMode(int newMode)
{
    if (m_modeHold > 0)
        return false;
    if (mode != newMode)
        mode = newMode;
    return true;
}

// FUNCTION: 0x00019110
// Virtual (slot 3 of CB3MemoryManager, game/statustable.h).
// Takes the memory for a kind of data in the current mode: its address, or 0 while somebody else has it.
int CB3MemoryManager::AcquireBlock(int type, int index)
{
    switch (type) {
    case MEMBLOCK_RACE_CAMERAS:
        return m_raceCameraData.TryAcquire(mode);
    case MEMBLOCK_CAR_MODELS:
        if (mode == MEMMODE_FRONT_END)
            return m_menuCarModels[index].TryAcquire(mode);
        else if (mode == MEMMODE_SPLIT_SCREEN)
            return m_crashCarModels[index].TryAcquire(mode);
        else
            return m_raceCarModels[index].TryAcquire(mode);
    case MEMBLOCK_TRAFFIC_MODELS:
        if (mode == MEMMODE_SPLIT_SCREEN)
            return m_crashTrafficModels[index].TryAcquire(mode);
        else
            return m_raceTrafficModels[index].TryAcquire(mode);
    case 3:
        if (mode == MEMMODE_FRONT_END)
            return m_rec914.TryAcquire(mode);
        else if (mode == MEMMODE_SPLIT_SCREEN)
            return m_rec484.TryAcquire(mode);
        else
            return m_rec164.TryAcquire(mode);
    case MEMBLOCK_STATIC_TRACK:
        if (mode == MEMMODE_FRONT_END)
            return m_menuStaticTrack.TryAcquire(mode);
        else if (mode == MEMMODE_SPLIT_SCREEN)
            return m_crashStaticTrack.TryAcquire(mode);
        else
            return m_raceStaticTrack.TryAcquire(mode);
    case MEMBLOCK_STREAM_A:
        if (mode == MEMMODE_SPLIT_SCREEN)
            return m_crashStreamBlocksA[index].TryAcquire(mode);
        else
            return m_raceStreamBlocksA[index].TryAcquire(mode);
    case MEMBLOCK_STREAM_B:
        if (mode == MEMMODE_SPLIT_SCREEN)
            return m_crashStreamBlocksB[index].TryAcquire(mode);
        else
            return m_raceStreamBlocksB[index].TryAcquire(mode);
    case MEMBLOCK_SNAPSHOTS:
        return m_snapshotBuffer.TryAcquire(mode);
    case MEMBLOCK_PICKUPS:
        if (mode == MEMMODE_SPLIT_SCREEN)
            return m_crashPickups.TryAcquire(mode);
        else
            return m_racePickups.TryAcquire(mode);
    case MEMBLOCK_GLOBAL_TEXT:
        return m_globalText.TryAcquire(mode);
    case MEMBLOCK_HEAD_TEXT:
        return m_headText.TryAcquire(mode);
    case MEMBLOCK_SHARED_CAR_DATA:
        if (mode == MEMMODE_SPLIT_SCREEN)
            return m_crashSharedCarData.TryAcquire(mode);
        else
            return m_raceSharedCarData.TryAcquire(mode);
    case MEMBLOCK_PROGRESSION:
        return m_progressionData.TryAcquire(mode);
    case MEMBLOCK_GLOBAL_TEXTURES:
        return ((CLock *)&m_globalTextures.busy)->TryAcquire(mode);
    case MEMBLOCK_SOUND_BANKS:
        return m_soundBanks.TryAcquire(mode);
    case MEMBLOCK_FRONT_END_TEXTURES:
        return m_frontEndTextures.TryAcquire(mode);
    case MEMBLOCK_MOVIE_PACKETS:
        return m_moviePackets.TryAcquire(mode);
    case MEMBLOCK_STAGE_HEADERS:
        return m_stageHeaders.TryAcquire(mode);
    case MEMBLOCK_GLOBE:
        return m_globeData.TryAcquire(mode);
    case 20:
        return m_rec954.TryAcquire(mode);
    case MEMBLOCK_LOADING_SCREEN:
        return m_loadingScreen[index].TryAcquire(mode);
    case MEMBLOCK_LOADING_SCREEN_TABLE:
        return m_loadingScreen[8].TryAcquire(mode);
    }
    return 0;
}

// FUNCTION: 0x00019460
// Gives back the record that AcquireBlock took: its busy count runs down from kStatusDone.
void CB3MemoryManager::ReleaseBlock(int type, int index)
{
    switch (type) {
    case MEMBLOCK_RACE_CAMERAS:
        m_raceCameraData.busy = kStatusDone;
        break;
    case MEMBLOCK_CAR_MODELS:
        if (mode == MEMMODE_FRONT_END)
            m_menuCarModels[index].busy = kStatusDone;
        else if (mode == MEMMODE_SPLIT_SCREEN)
            m_crashCarModels[index].busy = kStatusDone;
        else
            m_raceCarModels[index].busy = kStatusDone;
        break;
    case MEMBLOCK_TRAFFIC_MODELS:
        if (mode == MEMMODE_SPLIT_SCREEN)
            m_crashTrafficModels[index].busy = kStatusDone;
        else
            m_raceTrafficModels[index].busy = kStatusDone;
        break;
    case 3:
        if (mode == MEMMODE_FRONT_END)
            m_rec914.busy = kStatusDone;
        else if (mode == MEMMODE_SPLIT_SCREEN)
            m_rec484.busy = kStatusDone;
        else
            m_rec164.busy = kStatusDone;
        break;
    case MEMBLOCK_STATIC_TRACK:
        if (mode == MEMMODE_FRONT_END)
            m_menuStaticTrack.busy = kStatusDone;
        else if (mode == MEMMODE_SPLIT_SCREEN)
            m_crashStaticTrack.busy = kStatusDone;
        else
            m_raceStaticTrack.busy = kStatusDone;
        break;
    case MEMBLOCK_STREAM_A:
        if (mode == MEMMODE_SPLIT_SCREEN)
            m_crashStreamBlocksA[index].busy = kStatusDone;
        else
            m_raceStreamBlocksA[index].busy = kStatusDone;
        break;
    case MEMBLOCK_STREAM_B:
        if (mode == MEMMODE_SPLIT_SCREEN)
            m_crashStreamBlocksB[index].busy = kStatusDone;
        else
            m_raceStreamBlocksB[index].busy = kStatusDone;
        break;
    case MEMBLOCK_SNAPSHOTS:
        m_snapshotBuffer.busy = kStatusDone;
        break;
    case MEMBLOCK_PICKUPS:
        if (mode == MEMMODE_SPLIT_SCREEN)
            m_crashPickups.busy = kStatusDone;
        else
            m_racePickups.busy = kStatusDone;
        break;
    case MEMBLOCK_GLOBAL_TEXT:
        m_globalText.busy = kStatusDone;
        break;
    case MEMBLOCK_HEAD_TEXT:
        m_headText.busy = kStatusDone;
        break;
    case MEMBLOCK_SHARED_CAR_DATA:
        if (mode == MEMMODE_SPLIT_SCREEN)
            m_crashSharedCarData.busy = kStatusDone;
        else
            m_raceSharedCarData.busy = kStatusDone;
        break;
    case MEMBLOCK_PROGRESSION:
        m_progressionData.busy = kStatusDone;
        break;
    case MEMBLOCK_GLOBAL_TEXTURES:
        m_globalTextures.busy = kStatusDone;
        break;
    case MEMBLOCK_SOUND_BANKS:
        m_soundBanks.busy = kStatusDone;
        break;
    case MEMBLOCK_FRONT_END_TEXTURES:
        m_frontEndTextures.busy = kStatusDone;
        break;
    case MEMBLOCK_MOVIE_PACKETS:
        m_moviePackets.busy = kStatusDone;
        break;
    case 20:
        m_rec954.busy = kStatusDone;
        break;
    case MEMBLOCK_STAGE_HEADERS:
        m_stageHeaders.busy = kStatusDone;
        break;
    case MEMBLOCK_GLOBE:
        m_globeData.busy = kStatusDone;
        break;
    case MEMBLOCK_LOADING_SCREEN:
        m_loadingScreen[index].busy = kStatusDone;
        break;
    case MEMBLOCK_LOADING_SCREEN_TABLE:
        m_loadingScreen[8].busy = kStatusDone;
        break;
    }
}

// FUNCTION: 0x000196f0
// The size of a type's records in the current mode.
int CB3MemoryManager::GetBlockSize(int type)
{
    switch (type) {
    case MEMBLOCK_RACE_CAMERAS:
        return m_raceCameraData.size;
    case MEMBLOCK_CAR_MODELS:
        if (mode == MEMMODE_FRONT_END)
            return m_menuCarModels[0].size;
        if (mode == MEMMODE_SPLIT_SCREEN)
            return m_crashCarModels[0].size;
        return m_raceCarModels[0].size;
    case MEMBLOCK_TRAFFIC_MODELS:
        if (mode == MEMMODE_SPLIT_SCREEN)
            return m_crashTrafficModels[0].size;
        return m_raceTrafficModels[0].size;
    case 3:
        if (mode == MEMMODE_FRONT_END)
            return m_rec914.size;
        if (mode == MEMMODE_SPLIT_SCREEN)
            return m_rec484.size;
        return m_rec164.size;
    case MEMBLOCK_STATIC_TRACK:
        if (mode == MEMMODE_FRONT_END)
            return m_menuStaticTrack.size;
        if (mode == MEMMODE_SPLIT_SCREEN)
            return m_crashStaticTrack.size;
        return m_raceStaticTrack.size;
    case MEMBLOCK_STREAM_A:
        if (mode == MEMMODE_SPLIT_SCREEN)
            return m_crashStreamBlocksA[0].size;
        return m_raceStreamBlocksA[0].size;
    case MEMBLOCK_STREAM_B:
        if (mode == MEMMODE_SPLIT_SCREEN)
            return m_crashStreamBlocksB[0].size;
        return m_raceStreamBlocksB[0].size;
    case MEMBLOCK_SNAPSHOTS:
        return m_snapshotBuffer.size;
    case MEMBLOCK_PICKUPS:
        if (mode == MEMMODE_SPLIT_SCREEN)
            return m_crashPickups.size;
        return m_racePickups.size;
    case MEMBLOCK_GLOBAL_TEXT:
        return m_globalText.size;
    case MEMBLOCK_HEAD_TEXT:
        return m_headText.size;
    case MEMBLOCK_SHARED_CAR_DATA:
        if (mode == MEMMODE_SPLIT_SCREEN)
            return m_crashSharedCarData.size;
        return m_raceSharedCarData.size;
    case MEMBLOCK_PROGRESSION:
        return m_progressionData.size;
    case MEMBLOCK_GLOBAL_TEXTURES:
        return m_globalTextures.size;
    case MEMBLOCK_SOUND_BANKS:
        return m_soundBanks.size;
    case MEMBLOCK_FRONT_END_TEXTURES:
        return m_frontEndTextures.size;
    case MEMBLOCK_MOVIE_PACKETS:
        return m_moviePackets.size;
    case 20:
        return m_rec954.size;
    case MEMBLOCK_STAGE_HEADERS:
        return m_stageHeaders.size;
    case MEMBLOCK_GLOBE:
        return m_globeData.size;
    case MEMBLOCK_LOADING_SCREEN:
        return m_loadingScreen[0].size;
    case MEMBLOCK_LOADING_SCREEN_TABLE:
        return m_loadingScreen[8].size;
    }
    return -1;
}
