// The data of the event about to be played (CB3GameData): the start grid, checkpoints, pickups, ramps, traffic, road splines and
// track data, read from the track's file in steps (src/world/eventdata.cpp). The object lives at +0x1265C0 inside the world
// object (its constructor: 0x1A9930). Its members are in world/eventmarkers.h.
#ifndef WORLD_EVENTDATA_H
#define WORLD_EVENTDATA_H

#include "core/vec4.h"
#include "world/eventmarkers.h"

// The reader of the event data's file.
class CEventDataReader
{
public:
    virtual void Open();
    virtual void Close();                           // slot 1
    virtual void Read(void *dest, int size);        // slot 2
    virtual void Write();
    virtual void Seek(__int64 offset, int whence);  // slot 4
    virtual void Update();
    virtual void Cancel();
    virtual int  Poll();                            // slot 7: 1 when idle
};

// What CB3CrashRamp::Update (0x17D0F0) uses.
struct CSlotCar;
#include "core/inobject.h"
#ifndef OWN_g_nearRampKinds
#define g_nearRampKinds IN_OBJECT(g_world, 0x1269e8, int (*)[])  // 0x007353E8 (g_eventMarkers+0x428) per racer slot: the kind of the crash ramp nearest to the car (fx/crashramps.cpp); 2 and 3 throw it to one side
#else
extern int g_nearRampKinds[];  // 0x007353E8
#endif
// 0x00125790 (src/traffic/wreckparts.cpp): flag=AL, ch=EDI, car=ESI, target on the stack, ret 4.
void __stdcall ApplyCrashRamp(bool flag, CB3CrashRamp *ch, CSlotCar *car, void *target);

// The event's data, for the code that loads and updates it.
class CB3GameData : public CEventMarkers
{
public:
    void Reset();                       // 0x0018B150 (this EAX)
    void Shutdown();                    // 0x0018BD60 (this EAX; eventdata.cpp)
    void Configure(int kind, int value, bool flag);     // 0x0018BED0 (this EAX, kind ECX, value EDX)
    bool IsIdle();                      // 0x0018BF50 (this EAX)
    bool Prepare();                     // 0x0018B250 (this EDI): the load state machine
    void Update();                      // 0x0018BC90 (this ESI)
};

// The tables of the loaded track's data, nothing about pickups; pointers are kept as ints. The named members are in SEntityLayout
// (world/entitylayout.h, from m_trackData on). The indices:
//   0 the block they lie in (CTrackData)    1 road segments (CRoadTrack), 5 how many    2 corners, 6 how many
//   3 speed profiles of the AI, 7 how many  4 the points of the road (CVec4)            8 the splits, 9 how many
#ifndef OWN_g_trackDataTables
#define g_trackDataTables IN_OBJECT(g_world, 0x12b764, int (*)[10])  // 0x0073A164
#else
extern int g_trackDataTables[10];  // 0x0073A164
#endif

#endif
