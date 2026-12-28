// CB3MemoryManager: the game's shared memory buffers. Slot 0 (0x22F60) of the derived CB3MemoryManagerXBox allocates three blocks and lays them
// out as a list of CLock entries behind the vtable pointer; a loader takes an entry with TryAcquire(mode) and gets its buffer.
// Entries are selected by (type, index) and by the table's mode (+0x984: 0, 1 or 2), so that the front end, the races of one player
// (also online) and the split screen (mode 2: the members named m_crash..) share the same memory. Both methods are virtual and are reached only by tail jumps from derived overrides (0x23A64 and 0x23B6C).
// Types 1, 3 and 5 have one entry per mode; types 2, 6, 7, 9 and 13 one for mode 2 and one for the others; types 1, 2, 6, 7
// and 21 are arrays indexed by the second argument.
#ifndef GAME_STATUSTABLE_H
#define GAME_STATUSTABLE_H

#include "game/locks.h"

enum
{
    kStatusDone = 2,
};

struct CB3MemoryManager
{
    // +0x000 vptr. m_recXXX is the entry at +0xXXX. Owner -1 = any mode.
    CLock m_globalTextures;                     // +0x004 type 14: Data/Global.txd (game/gameobj.cpp)
    CLock m_globalText;                     // +0x014 the global text bank (gameobj, headdu)
    CLock m_headText;                     // +0x024 the head text bank
    CLock m_progressionData;                     // +0x034 Data/PrgData.bin
    CLock m_soundBanks;                     // +0x044 audio (soundmgr, audio/soundmgrshutdown)
    CLock m_raceCameraData;                     // +0x054 the race camera data (entitymgr, race/playerflow)
    CLock m_snapshotBuffer;                     // +0x064 CSnapshotBuffer (score, entitymgr)
    CLock m_loadingScreen[9];                  // +0x074 the loading screen's textures; [8] (+0x0F4) its packed table
    CLock m_raceCarModels[6];                  // +0x104 vehicle models by slot, mode 1
    CLock m_rec164;                     // +0x164
    CLock m_raceStaticTrack;                     // +0x174 the track's fixed part, mode 1
    CLock m_raceStreamBlocksA[10];                 // +0x184 world stream blocks A, mode 1
    CLock m_raceStreamBlocksB[18];                 // +0x224 world stream blocks B, mode 1
    CLock m_racePickups;                     // +0x344 pickups / splines, mode 1
    CLock m_raceSharedCarData;                     // +0x354 vehicle models, mode 1
    CLock m_raceTrafficModels[12];                 // +0x364 traffic models, mode 1
    CLock m_crashCarModels[6];                  // +0x424 vehicle models by slot, mode 2
    CLock m_rec484;                     // +0x484
    CLock m_crashStaticTrack;                     // +0x494 the track's fixed part, mode 2
    CLock m_crashStreamBlocksA[19];                 // +0x4A4 world stream blocks A, mode 2
    CLock m_crashStreamBlocksB[35];                 // +0x5D4 world stream blocks B, mode 2
    CLock m_crashPickups;                     // +0x804 pickups / splines, mode 2
    CLock m_crashSharedCarData;                     // +0x814 vehicle models, mode 2
    CLock m_crashTrafficModels[12];                 // +0x824 traffic models, mode 2
    CLock m_menuCarModels[2];                  // +0x8E4 vehicle models by slot, mode 0
    CLock m_globeData;                     // +0x904 the globe / scratch buffer
    CLock m_rec914;                     // +0x914
    CLock m_menuEnvironment;                     // +0x924 type 4, mode 0: the environment
    CLock m_menuStaticTrack;                     // +0x934 the track's fixed part, mode 0
    CLock m_frontEndTextures;                     // +0x944 Data/Frontend.txd (feloadtask)
    CLock m_rec954;                     // +0x954
    CLock m_moviePackets;                     // +0x964 the loader's packet buffer
    CLock m_stageHeaders;                     // +0x974 Data/stagehed.bin
    int   mode;                         // +0x984 -1 none, 0 front end, 1 race of one player, 2 split screen (owner id of the entries)
    int   m_modeHold;                   // +0x988 frames left before mode resets to -1 (Start fails while > 0; Stop sets 2)

    // The base vtable (never emitted in the game) as the derived one 0x3AAE48 shows it: slot 2
    // 0x23800 calls Update, and slots 3, 4 and 6 tail-jump to AcquireBlock (0x23994), ReleaseBlock (0x23A64)
    // and GetBlockSize (0x23B6C). Slots 0, 1 and 5 are unknown.
    virtual void Construct();                         // 0x00022F60 (the derived CB3MemoryManagerXBox::Construct; CB3Game::Init calls it directly, this=ECX)
    virtual void Destruct();
    virtual void Update();                      // slot 2, 0x00018BD0 (this=ECX; game/locks.cpp)
    virtual int  AcquireBlock(int type, int index);  // slot 3, 0x00019110 (this=ECX, ret 8; game/locks.cpp)
    virtual void ReleaseBlock(int type, int index);  // slot 4, 0x00019460 (this=ECX, ret 8)
    virtual void QueryBlock();
    virtual int  GetBlockSize(int type);            // slot 6, 0x000196F0 (this=ECX, ret 4): the entry's size

    bool SetMode(int newMode);                  // 0x000190F0 (this=EAX, mode=ECX; game/locks.cpp)
};
typedef char CStatusTable_size_check[sizeof(CB3MemoryManager) == 0x98C ? 1 : -1];

#endif
