// The save-game image (0x00420C88): three 0xEA00-byte save slots, each a signed snapshot of the
// game progress, the options and the profile record (src/game/savegame.cpp).
#ifndef GAME_SAVEGAME_H
#define GAME_SAVEGAME_H

#include "core/inobject.h"
#include "cg1/statemachine.h"
#include "gamemodes/saveflow.h"

enum
{
    kSaveVersion   = 0x10,
    kNumSaveSlots  = 3,
    kSaveSlotSize  = 0xEA00,
    kSignatureSize = 20
};

// The medals kept in a profile (SProfileRecord::raceMedal, crashMedal). One more than the MEDAL_ numbers of a race (score/scorestate.h).
enum EProfileMedal
{
    PROFILEMEDAL_NONE   = 0,            // -1 too
    PROFILEMEDAL_BRONZE = 1,
    PROFILEMEDAL_SILVER = 2,
    PROFILEMEDAL_GOLD   = 3
};

// The career progress block (0x0044D680, 0xE330 bytes). Copied wholesale into a save slot.
struct SGameProgress
{
    unsigned data[0x38CC];
};

// The options block (0x004AE1A0 = g_game+0x7000, 0x40 bytes). Copied wholesale into a save slot.
struct SGameOptions
{
    char  pad00[0x30];
    char  screenX;                      // +0x30 (0x4AE1D0) signed, *0.0075 into 0x4D6198
    char  screenY;                      // +0x31 (0x4AE1D1) signed, *-0.0075 into 0x4D619C
    char  pad32[0x39 - 0x32];
    signed char djOn;                   // +0x39 (0x4AE1D9) 0/1: the row "DJ" of the sound options (CB3MyBurnoutSettingsAudioPage, signed compares)
    bool  playAtRandom;             // +0x3A (0x4AE1DA) play the songs at random, else in order (CB3MyBurnoutSettingsEATraxPage)
    bool  takedownCamera;               // +0x3B (0x4AE1DB) show the car that the player has taken down
    char  pad3C;
    bool  chaseView1;                   // +0x3D (0x4AE1DD) player 1's camera: behind the car, else on the bumper (g_viewModePlayer1, CAMVIEW_BEHIND 2 or CAMVIEW_BUMPER 5)
    bool  chaseView2;                   // +0x3E (0x4AE1DE) player 2's (g_viewModePlayer2)
    bool  autosave;                     // +0x3F (0x4AE1DF) autosave on (the NEW PROFILE screen 0x7CF30 clears it)
};
typedef char CheckSize_SGameOptions[sizeof(SGameOptions) == 0x40 ? 1 : -1];

// The current profile's record (0x49C bytes; the live one is at 0x0044CB20, and g_profile 0x0044CFBC,
// the dword right after it, points at it). The profile state continues past the record: g_profile,
// g_profileResets +0x4A0, g_calculatedData +0x4A8, g_raceStats +0xB00.
struct SProfileRecord
{
    unsigned timestamp;                 // +0x000 seconds, stamped by Stamp() (0x1BD50)
    float    playTime;                  // +0x004
    unsigned short name[9];             // +0x008
    unsigned short playerNames[2][9];   // +0x01A the two names last used for two players at this console, at first "P1" and "P2"
    char     pad03E[2];
    union
    {
        int  counters[2];               // +0x040 the next two as ResetProfileRecord clears them
        struct
        {
            int burnoutPoints;          // +0x040
            int crashDamage;            // +0x044 dollars: the results of all crash events, multipliers and bonuses too
        };
    };
    unsigned carUses[67];               // +0x048 races driven with each car
    int      takedownsPerClass[7];      // +0x154 by the class of the own car (g_vehicleCategory)
    int      takedownsPerTrack[36];     // +0x170
    unsigned onlineTakedowns;           // +0x200
    unsigned offlineSlams;              // +0x204
    unsigned onlineSlams;               // +0x208
    float    oncomingBest[36];          // +0x20C per track: metres in the oncoming lane in one go
    int      oncomingCar;               // +0x29C car index of the best of all tracks (-1 = none)
    float    driftBest[36];             // +0x2A0 per track: metres of one drift
    int      driftCar;                  // +0x330 car index (-1 = none)
    int      onlineRaces;               // +0x334
    int      onlineCrashes;             // +0x338 crash events
    int      offlineRaces;              // +0x33C
    int      offlineCrashes;            // +0x340
    unsigned goalCounts[15];            // +0x344 best counts in one race (racestats.h's CGoalSet::values)
    // The medal of the last race or crash event, until CommitPendingMedal takes it over.
    int      pendingIndex;              // +0x380 race or crash event, -1 = none
    char     pendingMedal;              // +0x384
    char     pendingIsRace;             // +0x385
    // Medals: -1 or 0 none, 1 bronze, 2 silver, 3 gold.
    char     raceMedal[73];             // +0x386
    char     crashMedal[100];           // +0x3CF
    bool     signatureDone[20];              // +0x433 the signature takedowns (the takedown targets are worked out from goalCounts)
    bool     headlineDone[10];          // +0x447
    bool     carOwned[67];              // +0x451
    char     lastRace;                  // +0x494 the last race driven,
    char     lastCrashEvent;            // +0x495 the last crash event,
    char     lastRaceMedal;             // +0x496 and what they brought
    char     lastCrashMedal;            // +0x497
    char     prevRaceMedal;             // +0x498 the medals before them
    char     prevCrashMedal;            // +0x499
    bool     lastWasRace;               // +0x49A
    bool     empty;                     // +0x49B

    bool IsTrackOpen(CgsID id);         // 0x0001BCC0 (thiscall, ret 8; `this` unused, profile/profile)
    void Stamp();                       // 0x0001BD50 (this=ESI): timestamp from the clock, empty = false
    void UpdateLongestOncoming(float value, CgsID car, CgsID track);  // 0x0001BA00 (this=EDI, value=XMM0, ret 0x10)
    void UpdateLongestDrift(float value, CgsID car, CgsID track);  // 0x0001BAF0 (this=EDI, value=XMM0, ret 0x10)
};
typedef char CheckSize_SProfileRecord[sizeof(SProfileRecord) == 0x49C ? 1 : -1];

// The live profile record's reset (0x0001B5C0, this=EBX; profile/profile).
bool ResetProfile(SProfileRecord *record);   // returns true in AL (callers ignore it)
// Apply a profile record to the live tables (0x0001BE60, record=EAX; profile/profile).
void ApplyProfile(SProfileRecord *record);

// One signed save: progress, options, profile, checksum and signature.
struct SSaveSlot
{
    int            version;             // +0x0000 kSaveVersion when valid
    SGameProgress  progress;            // +0x0004
    SGameOptions   options;             // +0xE334
    SProfileRecord profile;             // +0xE374
    unsigned       checksum;            // +0xE810 sum of the dwords before it
    char           padE814[0xE9EC - 0xE814];
    unsigned char  signature[kSignatureSize];   // +0xE9EC XCalculateSignature of +0..+0xE9EC

    unsigned Sum() const
    {
        unsigned sum = 0;
        const unsigned *p = reinterpret_cast<const unsigned *>(this);
        for (int i = 0; i < 0x3A04; i++)
            sum += p[i];
        return sum;
    }
};
typedef char CheckSize_SSaveSlot[sizeof(SSaveSlot) == kSaveSlotSize ? 1 : -1];

// The save-game image: the three slots and what writes, checks and restores them.
class CSaveGame
{
public:
    void     Save(int slot, const unsigned short *name, int resetAll, int resetProfile);  // 0x18300
    void     Load(int slot);                                                       // 0x18440
    int      Validate(int slot);                                                   // 0x18510
    unsigned Checksum(int slot);                                                   // 0x185C0
    bool     VerifySignature(int slot);                                            // 0x185F0

    unsigned  m_checksum;               // +0x00 checksum of the loaded slot
    unsigned  m_timestamp[kNumSaveSlots];       // +0x04 each slot's profile timestamp
    char      m_empty[kNumSaveSlots];   // +0x10 (char: Validate sign-extends it)
    float     m_loadTime;               // +0x14 m_time when the slot was loaded: what has passed since is added to the play time
    // +0x18 seconds since the start of the program: CB3Game::Update adds one tick (1/60 s) per picture, so it is slow whenever the game
    // draws fewer than 60 a second, and the play time comes out too short
    float     m_time;
    SSaveSlot m_slots[kNumSaveSlots];   // +0x1C
};

// CSaveGame::Validate: a slot against what was loaded. All callers ask only whether it is damaged.
enum ESlotCheck
{
    SLOTCHECK_SAME    = 0,
    SLOTCHECK_DIFFERS = 1,
    SLOTCHECK_DAMAGED = 2
};

// SSaveBlock::status, set by the save flow (profile/profiles.cpp).
enum ESlotStatus
{
    SLOTSTATUS_OK      = 0,             // also before the slot was looked at
    SLOTSTATUS_NO_FILE = 1,
    SLOTSTATUS_DAMAGED = 2              // wrong size, or Validate says so
};

// One block of a save file: where it comes from and how big it is (laid out by 0x21C20).
struct SSaveBlock
{
    const char *name;                   // +0x00 g_slotNames: "Profile 1" ..
    void    *data;                      // +0x04 the SSaveSlot in memory
    unsigned size;                      // +0x08
    int      index;                     // +0x0C
    int      status;                    // +0x10 ESlotStatus
};

// The memory-unit job the save flow runs (this=ESI of 0x18650; the context of g_memCardMaster).
class CSaveJob
{
public:
    void Init();                                                // 0x18650 (this=ESI)
    void Start(const unsigned short *name, int resetProfile, int slot);// 0x18880 (this=EDX)
    void StartSlot(int slot, const unsigned short *name, int resetProfile);   // 0x21CE0 (this=EDX, slot=EAX, ret 8)
    void Setup();                                               // 0x21C20 (this=EAX): lays out the three slot blocks

    int        m_loadedSlot;            // +0x00 the slot of the profile in use: the autosave writes it
    int        m_slot;                  // +0x04 slot being written (3 = none)
    unsigned   m_bytes;                 // +0x08 what a save takes on the disk: whole clusters (Setup; Init first sets whole KB)
    SSaveBlock m_blocks[3];             // +0x0C (sizes at +0x14, +0x28, +0x3C)
    SSaveBlock m_current;               // +0x48
    SSaveBlock *m_blocksEnd;            // +0x5C behind the last block that the flow has to go through
    SSaveBlock *m_block;                // +0x60 the block it is at
    int        m_maxSize;                    // +0x64 copy of the save device's, the free bytes at most 0x7FFFFFFF (-1 = not asked yet)
    int        m_68;                    // +0x68 no reader found
    int        m_clustersNeeded;        // +0x6C disk clusters a save needs; the prompts tell how many are missing
    int        m_clustersFree;          // +0x70 free clusters of the device when Setup ran or the last prompt was built
    int        m_clusterSize;           // +0x74 bytes
};
typedef char CheckSize_CSaveJob[sizeof(CSaveJob) == 0x78 ? 1 : -1];      // the profile record 0x44CB20 follows

// 0x189C0: puts both save flows back to idle (the front end calls it when it starts and on its way out).
void ResetSaveFlows();
void StartLoad();                       // 0x18790 (no arguments): reads the three slots to load one
void StartPreSaveCheck();                          // 0x18700 (no arguments): the same before a save

extern CSaveGame       g_saveGame;      // 0x00420C88
extern SGameProgress   g_progress;      // 0x0044D680
#define g_options IN_OBJECT(g_game, 0x7000, SGameOptions *)  // 0x004AE1A0 (= g_game+0x7000)
extern CSaveJob        g_saveJob;       // 0x0044CAA8 (the slot save job)
extern SProfileRecord *g_profile;       // 0x0044CFBC (racestats.h's CGoalSet is a view of the record)

// The profile record handed over by value in a one-member struct. Must be a struct: HighestCrashEventGroup 0x1E180 never reads
// its argument, and the linker drops an unread pointer but not an unread struct.
struct SProfileArg
{
    SProfileRecord *record;
};
static __forceinline SProfileArg ProfileArg(SProfileRecord *record)
{
    SProfileArg arg;
    arg.record = record;
    return arg;
}
int __stdcall HighestCrashEventGroup(SProfileArg unused);       // 0x1E180 (profile.cpp): the highest group of crash events that is open

#endif
