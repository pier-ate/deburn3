// The data of the event about to be played (CB3GameData): the start grid, checkpoints, pickups, ramps, traffic, road splines and
// track data, read from the track's file in steps (src/world/eventdata.cpp). The object lives at +0x1265C0 inside the world
// object, which 0x1A99F0 constructs. The "Env" in the names here is misleading: the sky and the sun are world/environment.h.
#ifndef WORLD_EVENTDATA_H
#define WORLD_EVENTDATA_H

#include "core/vec4.h"

// The reader of the event data's file (only slot 7 is used here).
class CEventDataFile
{
public:
    virtual void Open();
    virtual void Close();
    virtual void Read();
    virtual void Write();
    virtual void Seek();
    virtual void Update();
    virtual void Cancel();
    virtual int  Poll();                // slot 7
};

// What a pickup gives.
enum EPickupKind
{
    PICKUP_BOOST = 0,
    PICKUP_CASH_1 = 1,                  // three sizes of cash bonus
    PICKUP_CASH_2 = 2,
    PICKUP_CASH_3 = 3,
    PICKUP_HEARTBREAKER = 4,
    PICKUP_MULTIPLIER_1 = 5,
    PICKUP_MULTIPLIER_2 = 6,
    PICKUP_CRASHBREAKER = 7,
    PICKUP_STEAL = 8                    // takes the other player's score
};

// A pickup of the event's file.
struct SPickupPlace
{
    CVec4         pos;                  // +0x00
    unsigned char kind;                 // +0x10 EPickupKind
};

// A pickup on the road in crash mode: Update tests whether a car drives through it and gives the award.
struct CB3CrashPickup                         // 0x10 bytes
{
    SPickupPlace *m_rec;
    float m_takenTime;
    char m_taken;
    char m_09;
    char m_takenBy;                          // reset to -1
    char m_0B[5];

    void Update(float time);            // 0x0017C170 (this and time on the stack, ret 8)
};

// A crash ramp of the event's file (0x50 bytes).
struct CB3CrashModeRampStruct
{
    CVec4 row0;                         // +0x00
    CVec4 row1;                         // +0x10
    CVec4 row2;                         // +0x20
    CVec4 pos;                          // +0x30
    int   kind;                         // +0x40 0 small, 1 large, 2 and 3 higher on one side than on the other
};

// A box of six corner points round a crash ramp, by the kind of the ramp; Update finds the nearest one to each
// racer's car (src/fx/roadboxes.cpp).
struct CB3CrashRamp                      // 0x70 bytes
{
    CVec4 m_points[6];
    const CB3CrashModeRampStruct *m_rec;
    char m_pad64[0x0C];

    void Update(float *a, float *b, int numRacers);    // 0x0017D0F0 (this EAX, ret 0xC)
    bool Setup(const char *rec);                      // 0x0017CE70 (this EAX, rec ECX)
};

// A pickup of the event.
struct CB3CrashModePickupStruct                      // 0x20 bytes
{
    char          m_pos[0x10];
    unsigned char m_kind;               // +0x10 (g_pickupNames)
    unsigned char m_modes;              // +0x11 which sort of round it is for: 1 plain, 2 FlagB, 4 FlagA of the game mode
    char          m_pad12[0x20 - 0x12];
};

// The event's data block (+0x56C).
struct CEventPlaces
{
    char         m_grid[6][0x50];       // +0x000 the places on the start grid
    char         m_checks[2][0x20];     // +0x1E0 the "check" markers of m_lineMarkers
    char         m_finishes[2][0x20];   // +0x220 and the "finish" ones
    char         m_splitMarkers[12][0x20];     // +0x260 CB3GameData::m_splitMarkers
    CB3CrashModePickupStruct *m_pickups;               // +0x3E0 (an offset in the file, like the next)
    char        *m_ramps;            // +0x3E4 0x50 bytes each (CB3CrashRamp::Setup)
    int          m_3E8;
    int          m_numChecks;           // +0x3EC
    int          m_numFinishes;         // +0x3F0
    int          m_numSplitMarkers;            // +0x3F4
    int          m_numPickups;            // +0x3F8
    int          m_numRamps;         // +0x3FC
};
typedef char CheckSize_CEventPlaces[sizeof(CEventPlaces) == 0x400 ? 1 : -1];

struct CLineMarker                        // 0x10 bytes
{
    int  m_rec;
    int  m_texture;
    int  m_texture2;
    bool m_isFinish;

    void Reset()
    {
        m_texture2 = 0;
        m_isFinish = false;
        m_texture = 0;
        m_rec = 0;
    }
};

struct CSplitMarker
{
    int m_rec;
    int m_texture;
};

// What CB3CrashRamp::Update (0x17D0F0) uses.
struct CSlotCar;
#include "core/inobject.h"
#ifndef OWN_g_nearRampKinds
#define g_nearRampKinds IN_OBJECT(g_world, 0x1269e8, int (*)[])  // 0x007353E8 (g_eventMarkers+0x428) per racer slot: the kind of the crash ramp nearest to the car (fx/roadboxes.cpp); 2 and 3 throw it to one side
#else
extern int g_nearRampKinds[];  // 0x007353E8
#endif
// 0x00125790 (src/traffic/carbody.cpp): flag=AL, ch=EDI, car=ESI, target on the stack, ret 4.
void __stdcall ApplyCrashRamp(bool flag, CB3CrashRamp *ch, CSlotCar *car, void *target);

// The event's data.
class CB3GameData
{
public:
    void Reset();                       // 0x0018B150 (this EAX)

    CB3CrashPickup    m_pickups[20];            // +0x000
    CB3CrashRamp m_ramps[5];          // +0x140
    int         m_gridRecs[6];               // +0x370
    CLineMarker   m_lineMarkers[4];            // +0x388
    CSplitMarker    m_splitMarkers[12];            // +0x3C8
    char        m_nearRampKinds[0x458 - 0x428];
    char        m_filePath[0x100];      // +0x458 "tracks/US/C1_V1/Gamedata.bgd"
    int         m_crashEvent[2];        // +0x558 a CgsID
    int         m_lock;                  // +0x560
    char        m_564[0x578 - 0x564];
    CEventDataFile   *m_file;                 // +0x578 (slot 7 = Poll, 1 when idle)
    int         m_kind;                 // +0x57C 0..5 (see Configure)
    int         m_value;                  // +0x580
    int         m_mode;                 // +0x584 (1..0x18; see 0x18B250)
    bool        m_588;
    bool        m_trackSet;
    bool        m_eventSet;
    bool        m_sharedTraffic;

    void Shutdown();                    // 0x0018BD60 (this EAX; eventdata.cpp)
    void Configure(int kind, int value, bool flag);     // 0x0018BED0 (this EAX, kind ECX, value EDX)
    bool IsIdle();                      // 0x0018BF50 (this EAX)
    bool Prepare();                     // 0x0018B250 (this EDI): the load state machine

    // For Update (0x18BC90); +0x428, +0x42C and +0x56C are fields inside the unnamed parts above.
    unsigned char m_numPickups;           // +0x58C slots updated per frame
    CEventPlaces *&Data() { return *(CEventPlaces **)&m_564[0x56C - 0x564]; }
    int      &NearRampKinds() { return *(int *)&m_nearRampKinds[0]; }
    int      &NearRampKind1() { return *(int *)&m_nearRampKinds[4]; }
    void Update();                      // 0x0018BC90 (this ESI)
};

// The tables of the loaded track's data, nothing about pickups; pointers are kept as ints. The named members are in SEntityLayout
// (debug/entitylayout.h, from m_trackData on). The indices:
//   0 the block they lie in (CTrackData)    1 road segments (CRoadTrack), 5 how many    2 lane steps, 6 how many
//   3 speed profiles of the AI, 7 how many  4 the points of the road (CVec4)            8 the splits, 9 how many
#ifndef OWN_g_trackDataTables
#define g_trackDataTables IN_OBJECT(g_world, 0x12b764, int (*)[10])  // 0x0073A164
#else
extern int g_trackDataTables[10];  // 0x0073A164
#endif

#endif
