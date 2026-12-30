// CB3MemoryManager: who has which of the game's big blocks of memory. Slot 0 (0x22F60) of the derived CB3MemoryManagerXBox
// (gamemodes/memorymanagerxbox.h) allocates three buffers and divides them among the CMemoryBlock records below; a loader takes a record with
// TryAcquire(mode) and gets the address of its block.
// The menus (members named m_menu..), the events of one player, also online (m_race..), and the split screen (m_split..) are never there
// at the same time and use the same buffer, each divided in its own way; `mode` says whose turn it is.
// AcquireBlock, ReleaseBlock and GetBlockSize find a record by a type (EMemoryBlock), an index and the mode: types 1, 3, 4 and 5 have
// records for each mode; types 2, 6, 7, 9 and 13 for mode 2 and for the others; types 1, 2, 6, 7 and 21 have several, chosen by the index.
#ifndef GAME_MEMORYMANAGER_H
#define GAME_MEMORYMANAGER_H

#include "game/memoryblock.h"

enum
{
    kBlockGivenBack = 2,                    // for CMemoryBlock::busy: given back, free again after two frames (probably until the last picture that uses it is drawn)
};

// CB3MemoryManager::mode: who uses the memory now; also the owner of an entry (-1 = anybody).
enum EMemoryMode
{
    MEMMODE_NONE         = -1,
    MEMMODE_FRONT_END    = 0,
    MEMMODE_RACE         = 1,           // events of one player, also online
    MEMMODE_SPLIT_SCREEN = 2            // two players on one console
};

// The first argument of AcquireBlock, ReleaseBlock and GetBlockSize. 3 (m_rec164, m_rec484, m_rec914) and 20 (m_rec954) have no
// name: nothing uses them. Those of type 3 get no memory (Construct leaves them out), that of type 20 has 1 KB.
enum EMemoryBlock
{
    MEMBLOCK_RACE_CAMERAS         = 0,
    MEMBLOCK_CAR_MODELS           = 1,  // by car slot
    MEMBLOCK_TRAFFIC_MODELS       = 2,  // by model
    MEMBLOCK_ENVIRONMENT          = 4,
    MEMBLOCK_STATIC_TRACK         = 5,  // the part of the track that stays loaded
    MEMBLOCK_STREAM_A             = 6,  // the parts that are loaded on the way
    MEMBLOCK_STREAM_B             = 7,
    MEMBLOCK_SNAPSHOTS            = 8,
    MEMBLOCK_EVENT_DATA              = 9,  // all the data of an event, the pickups among them (world/eventdata.cpp)
    MEMBLOCK_GLOBAL_TEXT          = 10,
    MEMBLOCK_HEAD_TEXT            = 11,
    MEMBLOCK_PROGRESSION          = 12,
    MEMBLOCK_PROP_TABLE      = 13, // not of cars: the table of the props that stand on the track (CopyWorldStreamIndex, vehicle/vehiclemodel.cpp)
    MEMBLOCK_GLOBAL_TEXTURES      = 14,
    MEMBLOCK_SOUND_BANKS          = 15,
    MEMBLOCK_FRONT_END_TEXTURES   = 16,
    MEMBLOCK_MOVIE_PACKETS        = 17,
    MEMBLOCK_STAGE_HEADERS        = 18,
    MEMBLOCK_GLOBE                = 19,
    MEMBLOCK_LOADING_SCREEN       = 21, // 0 to 7
    MEMBLOCK_LOADING_SCREEN_TABLE = 22,
    // The next four are CB3MemoryManagerXBox's (gamemodes/memorymanagerxbox.h).
    MEMBLOCK_FONT_TEXTURES        = 0x1D,
    MEMBLOCK_SOUND_VOICES         = 0x1E,
    MEMBLOCK_MUSIC                = 0x1F,
    MEMBLOCK_STREAM_POOL          = 0x20
};

struct CB3MemoryManager
{
    // +0x000 vptr. m_recXXX is the entry at +0xXXX. Owner -1 = any mode.
    CMemoryBlock m_globalTextures;                     // +0x004 type 14: Data/Global.txd (game/gameobj.cpp)
    CMemoryBlock m_globalText;                     // +0x014 the game's texts (game/gameobj.cpp, frontend/screens/languageselect.cpp)
    CMemoryBlock m_headText;                     // +0x024 a second, small bank of texts, loaded with the first
    CMemoryBlock m_progressionData;                     // +0x034 Data/PrgData.bin
    CMemoryBlock m_soundBanks;                     // +0x044 the sound engine's places for banks of sounds (CSoundMgr::Start, audio/vehicleaudiomgr.cpp)
    CMemoryBlock m_raceCameraData;                     // +0x054 the race camera data (race/playerflow.cpp)
    CMemoryBlock m_snapshotBuffer;                     // +0x064 the packets of CSnapshotBuffer (score/score.cpp, world/b3world.cpp)
    CMemoryBlock m_loadingScreen[9];                  // +0x074 the loading screen's textures; [8] (+0x0F4) its packed table
    CMemoryBlock m_raceCarModels[6];                  // +0x104 vehicle models by slot, mode 1
    CMemoryBlock m_rec164;                     // +0x164
    CMemoryBlock m_raceStaticTrack;                     // +0x174 the track's fixed part, mode 1
    CMemoryBlock m_raceStreamBlocksA[10];                 // +0x184 world stream blocks A, mode 1
    CMemoryBlock m_raceStreamBlocksB[18];                 // +0x224 world stream blocks B, mode 1
    CMemoryBlock m_raceEventData;                     // +0x344 the event's data, mode 1
    CMemoryBlock m_racePropTable;                     // +0x354 the table of props, mode 1
    CMemoryBlock m_raceTrafficModels[12];                 // +0x364 traffic models, mode 1
    CMemoryBlock m_splitCarModels[6];                  // +0x424 vehicle models by slot, mode 2
    CMemoryBlock m_rec484;                     // +0x484
    CMemoryBlock m_splitStaticTrack;                     // +0x494 the track's fixed part, mode 2
    CMemoryBlock m_splitStreamBlocksA[19];                 // +0x4A4 world stream blocks A, mode 2
    CMemoryBlock m_splitStreamBlocksB[35];                 // +0x5D4 world stream blocks B, mode 2
    CMemoryBlock m_splitEventData;                     // +0x804 the event's data, mode 2
    CMemoryBlock m_splitPropTable;                     // +0x814 the table of props, mode 2
    CMemoryBlock m_splitTrafficModels[12];                 // +0x824 traffic models, mode 2
    CMemoryBlock m_menuCarModels[2];                  // +0x8E4 vehicle models by slot, mode 0
    CMemoryBlock m_globeData;                     // +0x904 the globe / scratch buffer
    CMemoryBlock m_rec914;                     // +0x914
    CMemoryBlock m_menuEnvironment;                     // +0x924 type 4, mode 0: the environment
    CMemoryBlock m_menuStaticTrack;                     // +0x934 the track's fixed part, mode 0
    CMemoryBlock m_frontEndTextures;                     // +0x944 Data/Frontend.txd (feloadtask)
    CMemoryBlock m_rec954;                     // +0x954
    CMemoryBlock m_moviePackets;                     // +0x964 the loader's packet buffer
    CMemoryBlock m_stageHeaders;                     // +0x974 Data/stagehed.bin
    int   mode;                         // +0x984 -1 none, 0 front end, 1 race of one player, 2 split screen (owner id of the entries)
    int   m_modeHold;                   // +0x988 frames left before mode resets to -1; until then no new mode can be set. A stage sets 2 when it ends

    // The base's own table of virtual functions is not in the game; the derived one is 0x3AAE48. Its slot 2 (0x23800) calls Update, and
    // its slots 3, 4 and 6 jump to AcquireBlock (from 0x23994), ReleaseBlock (0x23A64) and GetBlockSize (0x23B6C). Whether the base has
    // slots 0, 1 and 5 itself is not known.
    virtual void Construct();                         // 0x00022F60 (the derived CB3MemoryManagerXBox::Construct; CB3Game::Init calls it directly, this=ECX)
    virtual void Destruct();
    virtual void Update();                      // slot 2, 0x00018BD0 (this=ECX; game/memorymanager.cpp)
    virtual int  AcquireBlock(int type, int index);  // slot 3, 0x00019110 (this=ECX, ret 8; game/memorymanager.cpp)
    virtual void ReleaseBlock(int type, int index);  // slot 4, 0x00019460 (this=ECX, ret 8)
    virtual void PeekBlock();                  // slot 5; really int (int type, int index): PeekBlock in gamemodes/memorymanagerxbox.h
    virtual int  GetBlockSize(int type);            // slot 6, 0x000196F0 (this=ECX, ret 4): the entry's size

    bool SetMode(int newMode);                  // 0x000190F0 (this=EAX, mode=ECX; game/memorymanager.cpp)
};
typedef char CStatusTable_size_check[sizeof(CB3MemoryManager) == 0x98C ? 1 : -1];

#endif
