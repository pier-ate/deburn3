// The traffic system (g_trafficSystem, 0x006137E0; src/world/trafficsystem.cpp): it owns the drivers, the lane records and the
// traffic lights, starts cars on the roads near the players and takes them away again.
#ifndef WORLD_TRAFFICSYSTEM_H
#define WORLD_TRAFFICSYSTEM_H

#include "core/inobject.h"
#include <stddef.h>
#include "core/random.h"
#include "traffic/trafficcar.h"
#include "world/trafficlight.h"
#include "core/loadsteps.h"

// CB3TrafficSystem::m_loadState, the steps of UpdateLoad after LOADSTEP_BEGIN.
enum ETrafficLoadStep
{
    TRAFFICSTEP_LIST   = 2,             // collect the ids of the vehicles in the track's traffic data
    TRAFFICSTEP_MODELS = 3,             // load their models, set up their springs and weights
    TRAFFICSTEP_SET_UP = 4              // empty the pools, set up everything else from the data; it stays here
};

// CB3TrafficSystem::m_modelLoadState, the steps of UpdateModelLoad between LOADSTEP_BEGIN and LOADSTEP_READY.
enum EModelLoadStep
{
    MODELSTEP_NEXT = 2,                 // ask the load queue for the next model
    MODELSTEP_WAIT = 3                  // until it is in
};

// CB3TrafficSystem::m_stage: which part of the next set of figures StepSectionLoad puts into force.
enum ETrafficStage
{
    TRAFFICSTAGE_LIGHTS    = 0,         // the times of the traffic lights
    TRAFFICSTAGE_LANES     = 1,         // the pieces of lanes to fill or empty
    TRAFFICSTAGE_SPEEDS    = 2,
    TRAFFICSTAGE_AMOUNTS   = 3,         // vehicles per minute
    TRAFFICSTAGE_GAPS      = 4,         // the tables of the gaps between cars
    TRAFFICSTAGE_WAYS_OUT  = 5,
    TRAFFICSTAGE_SCHEDULES = 6,         // planned vehicles
    TRAFFICSTAGE_NEXT      = 7          // when does the set after this one begin?
};

inline void ClearSlotBit(unsigned *bits, unsigned char n)
{
    unsigned short word = n >> 5;
    bits[word] &= ~(1 << (n % 32));
}

// Bit n of a bitmap of 32-bit words (the traffic slot and route bitmaps).
inline void SetSlotBit(unsigned *bits, unsigned char n)
{
    unsigned short word = n >> 5;
    bits[word] |= 1 << (n % 32);
}

extern unsigned char gau8NextTrafficParam[0x3E80];          // 0x00494F00 for each point of all lanes the lane record at it or the next one ahead, 0xFF = none
extern unsigned char gauTrafficSegmentLock8[];                      // 0x00498D80 for each of these points two bits: in the stretch of player 0, 1

// A vehicle that can appear on the track (0x18 bytes).
struct CSpawnEntry
{
    int keyA;                           // +0x00 the vehicle's id (a CgsID)
    int keyB;                           // +0x04
    unsigned char colourPercent[8];     // +0x08 how often each colour, in percent
    int weight;                         // +0x10 how often among its kind (PickSpawnEntry)
    int m_pad14;

    unsigned char PickColour();         // 0x1A5F90 (this=ESI): a random colour by these percentages
};
// The entries of one kind of vehicle.
struct CSpawnTable
{
    CSpawnEntry *entries;               // +0x00
    int          count;                 // +0x04
    int          weightSum;               // +0x08 the sum of their weights
};

// What CB3TrafficSystem::m_data points to (the level's traffic description). camera/trackscene.h's CTrackScene, which turns
// its offsets into pointers, is the same block.
struct CTrafficData
{
    int           fixedKeys[5][2];      // +0x00 the ids of vehicles chosen one by one
    char         m_pad28[0x2C - 0x28];
    struct CJunctionLaneSet *junctions; // +0x2C the lanes of each junction (world/trafficjunction.h)
    int           numJunctions;         // +0x30
    struct CLightLanes *lightLanes;     // +0x34 the lanes of each traffic light
    int           numLights;            // +0x38
    struct CNodeLinks *nodeLinks;       // +0x3C the lanes of each road node
    int           numNodes;             // +0x40
    struct CLaneInfo *laneInfos;        // +0x44
    int           numLaneInfos;         // +0x48
    struct CTrafficSettings *sections;      // +0x4C sets of figures, one after the other in force (world/trafficsystem.cpp)
    int           numSections;          // +0x50
    CSpawnTable   tables[6];            // +0x54 kinds 1, 2, 5, 3, 4, 11
    char          m_pad9C[0xA4 - 0x9C];
    struct CTrafficStretch *stretches;  // +0xA4 which part of the track has traffic (world/trafficsystem.cpp)
    int           numStretches;         // +0xA8
    struct CGlowPoint *glowPoints;      // +0xAC where they are (world/trafficnode.h)
    int           numGlows;             // +0xB0 lamps of the traffic lights
    unsigned char flags;                // +0xB4 TRAFFICDATA_*
    unsigned char fixedMask;            // +0xB5 which of fixedKeys are in use
    unsigned char numFixed;             // +0xB6
};
enum
{
    TRAFFICDATA_TIMED_SECTIONS = 1,     // the sets of figures change at times, not at places
    TRAFFICDATA_CROSSING_SIDE  = 2,     // the CTrafficCar::exitSide of the turn that crosses the oncoming lanes: set (left) where
                                        // the traffic drives on the right (USA, Europe), clear where it drives on the left
    TRAFFICDATA_SCRIPTED       = 4
};

// All traffic of the track (one, g_trafficSystem): the roads as the traffic knows them, the lights, and up to 254 cars, which come and
// go around the racers. A car here follows its lane without physics; once hit it becomes a CPoolCar and is no longer the traffic's.
class CB3TrafficSystem
{
public:
    CTrafficData   *m_data;                 // +0x00
    unsigned char   m_nodes[255][0x118];    // +0x00004 CRoadNode records (world/roadnet.h), m_numNodes in use
    unsigned char   m_junctions[7][0x20];   // +0x116EC CTrafficJunction records (world/trafficjunction.h), m_numJunctions in use
    CTrafficLight   m_lights[128];          // +0x117CC m_numLights in use
    unsigned char   m_laneEntries[128][8];  // +0x123CC CLaneEntry records (world/trafficnode.h), m_numLaneEntries in use
    char            m_pad127CC[0x127D0 - 0x127CC];
    unsigned char   m_drivers[254][0x180];  // +0x127D0 CB3TrafficVehicle records (g_trafficDrivers; typed through the casts in Init)
    unsigned char   m_cars[254][0x50];      // +0x2A4D0 CTrafficCar records (g_trafficCars)
    unsigned char   m_frames[254][0x50];    // +0x2F430 CTrafficFrame records (g_trafficFrames): place and speed of each car on its lane
    unsigned __int64 m_modelIds[12];        // +0x34390 (CgsID) the vehicles of this track
    int             m_models[12];           // +0x343F0 their models (SCarPartModel *, physics/cardamage.h), by CB3TrafficVehicle::m_modelIndex:
                                            //          the memory locks held for them
    int             m_modelCrashValues[12];  // +0x34420 what each is worth in a crash (g_vehicleCrashValues, SetModelCrashValue)
    signed char     m_numModels;            // +0x34450
    char            m_pad34451[3];
    float           m_racerDist[6][254];    // +0x34454 distance from each racer to each traffic car (g_trafficRacerDist)
    unsigned char   m_inRangeIndices[6][254];    // +0x35C24 per racer the m_numInRange vehicles in range of it (CB3TrafficVehicle::m_index)
    unsigned char   m_aiNearCarIds[6][0x19];       // +0x36218
    unsigned char   m_nearCarIds[6][8];          // +0x362AE
    char            m_pad362DE[0x362E0 - 0x362DE];
    unsigned        m_usedDrivers[8];       // +0x362E0 bitmap by CB3TrafficVehicle::m_index: set = in use, not free
    unsigned        m_usedRoutes[8];        // +0x36300 bitmap by CTrafficCar::index: set = in use, not free
    unsigned        m_controlledGlows[8];             // +0x36320 bitmap by glow point: set = a lamp that a traffic light switches
    unsigned        m_sectionWindow;                // +0x36340 slices behind its start in which a set of figures can still begin
    char            m_pad36344[0x36348 - 0x36344];
    int             m_seedA;                // +0x36348 (g_trafficRandom, 0x00649B28)
    int             m_seedB;                // +0x3634C
    unsigned char   m_numInRange[6];             // +0x36350
    unsigned char   m_numAiNearCars[6];             // +0x36356
    unsigned char   m_numNearCars[6];             // +0x3635C
    char            m_pad36362[0x36364 - 0x36362];
    CB3TrafficVehicle *m_freeHead;          // +0x36364 list of the free vehicles
    CB3TrafficVehicle *m_freeTail;          // +0x36368
    CTrafficCar    *m_freeRoutes;          // +0x3636C head of the free route list (linked through CTrafficCar::carInFront)
    CB3TrafficVehicle *m_removedHead;          // +0x36370 online: list of removed vehicles that are not free yet
    CB3TrafficVehicle *m_removedTail;          // +0x36374
    unsigned char   m_removedRing[0x20];    // +0x36378 frames that each of them still waits, in the same order
    unsigned char   m_removedRingHead;      // +0x36398 place of the oldest driver of the queue in m_removedRing
    unsigned char   m_removedRingPos;       // +0x36399 and of the next one
    char            m_pad3639A[0x3639C - 0x3639A];
    unsigned char  *m_laneCars;             // +0x3639C gau8NextTrafficParam, 0x3E80 bytes (g_laneCars)
    float           m_nextSectionTime;                // +0x363A0 when the next set of figures begins: its race time,
    unsigned short  m_nextSectionSlice;                // +0x363A4 or slice of the track
    unsigned char   m_nextSectionLap;                // +0x363A6 and lap
    unsigned char   m_racerSection[2];             // +0x363A7 per local player the stretch of the track it is in
    unsigned char   m_spansLeft[2];             // +0x363A9 and how many of its pieces of lanes are still to be filled or emptied
    unsigned char   m_maxDrivers;                // +0x363AB
    unsigned char   m_numUsedDrivers;           // +0x363AC vehicles in use
    unsigned char   m_numNodes;             // +0x363AD live entries of the node table at +4
    unsigned char   m_numLaneEntries;       // +0x363AE
    unsigned char   m_numLights;            // +0x363AF
    unsigned char   m_numJunctions;         // +0x363B0
    unsigned char   m_section;                // +0x363B1 the set of figures that comes next (CTrafficData::sections)
    unsigned char   m_stage;                // +0x363B2 step of the change to it: ETrafficStage
    unsigned char   m_sub;                  // +0x363B3 and how many of its pieces of lanes are done
    unsigned char   m_trailerLoads[3];        // +0x363B4 the loads that trailers carry on this track (RandomTrailerLoad)
    unsigned char   m_timedSections;        // +0x363B7 TRAFFICDATA_TIMED_SECTIONS: the next set of figures begins at a time
    unsigned char   m_scripted;             // +0x363B8 TRAFFICDATA_SCRIPTED: the cars start from the nodes' schedules
    unsigned char   m_hasEdgeBits;          // +0x363B9 two local players: gauTrafficSegmentLock8 tells their stretches apart
    unsigned char   m_crossingSide;         // +0x363BA TRAFFICDATA_CROSSING_SIDE; with 0 the traffic lights' lamps lie side by side
    unsigned char   m_active;               // +0x363BB g_trafficActive: the task has traffic (its setup.traffic; src/game/gameobj.cpp)
    unsigned char   m_movingForward;                // +0x363BC the player drives round the track the right way (one flag for both)
    unsigned char   m_loadingSection;       // +0x363BD StepSectionLoad runs
    unsigned char   m_spawnStopped;                // +0x363BE g_trafficSpawnStopped: no new cars (a player's race is over, in some modes)
    char            m_pad363BF;
    char            m_drawPose[0x1040];     // +0x363C0 SCarDamage (physics/cardamage.h): filled for each car as it is drawn
    int             m_37400;                // +0x37400 written, never read
    int             m_37404;                // +0x37404 written, never read
    float           m_paintLevels[26];            // +0x37408 three rows of eight, then two more; written, no reader is known
    char            m_pad37470[0x374F0 - 0x37470];
    bool            m_modelRead;            // +0x374F0 set by the load queue when a model is in
    signed char     m_loadingModel;         // +0x374F1 index into m_modelIds
    char            m_pad374F2[2];
    int             m_modelLoadId;          // +0x374F4 request in the load queue
    int             m_loadState;            // +0x374F8 UpdateLoad's: ELoadStep, ETrafficLoadStep
    int             m_modelLoadState;       // +0x374FC UpdateModelLoad's: ELoadStep, EModelLoadStep

    void Init();                                        // 0x1A3EA0 (this=EAX)
    void ResetAll();                                    // 0x1A10E0 (this=ESI)
    bool TestEdgeBit(int side, unsigned short index);   // 0x1A4150 (this=EAX, ret 8)
    void QueueFreeDriver(CB3TrafficVehicle *d);               // 0x1A41A0 (this=EAX, d=ECX)
    void QueueRemoved(CB3TrafficVehicle *d);               // 0x1A41F0 (this=EAX, d=ECX)
    CB3TrafficVehicle *TakeFreeDriver();                                // 0x1A38F0 (this=EDX)
    unsigned char RandomTrailerLoad();                         // 0x1A30B0 (this=ECX)
    CTrafficCar *TakeFreeRoute();                          // 0x1A3A10 (this=EAX)
    void FreeRoute(CTrafficCar *route);                 // 0x1A3A80 (this=ECX, route=EAX)
    void ReleaseCar(CB3TrafficVehicle *car, bool restart); // 0x1A3970 (this=ESI, car=EAX, ret 4)
    void SetModelCrashValue(struct SVehicleKey key, int slot);   // 0x1A2860 (this and the key by value on the stack, ret 0x10)
    bool StepRacerSection(int value, int idx);            // 0x1A33B0 (this=ESI, ret 8)
    void SetModelCrashValues();                            // 0x1A2770 (this=ESI)
    bool UpdateLoad();                                  // 0x1A13F0 (this=EAX): the traffic load state machine (CB3World::Prepare step), true when done
    bool UpdateModelLoad();                             // 0x1A4260 (this on the stack, ret 4): steps the .btv traffic model loads, true when done
    // 0x1A55D0 (this=ECX, i=EAX, three stack arguments, ret 0xC): queues the glow of lamp i of CTrafficData::glowPoints
    void DrawLightGlow(int i, const CVec4 *offset, const CVec4 *colour, const struct CTrafficRacer *racer);
    // 0x1A2B20 (this on the stack, ret 0x38).
    CB3TrafficVehicle *SpawnOnLink(int type, int key0, int key1, int trailerType, int trailerIdLo, int trailerIdHi, struct CTrafficPath *path, float pathParam,
                     float speedMph, float flow, unsigned char paint, unsigned char trailerPaint, unsigned char spawnFlags);
};
typedef char CheckSize_TrafficWorldSeed[offsetof(CB3TrafficSystem, m_seedA) == 0x36348 ? 1 : -1];
typedef char CheckSize_TrafficWorldDist[offsetof(CB3TrafficSystem, m_racerDist) == 0x34454 ? 1 : -1];
typedef char CheckSize_TrafficWorld[sizeof(CB3TrafficSystem) == 0x37500 ? 1 : -1];
typedef char CheckSize_TrafficWorldDrivers[offsetof(CB3TrafficSystem, m_drivers) == 0x127D0 ? 1 : -1];
typedef char CheckSize_TrafficWorldEnd[offsetof(CB3TrafficSystem, m_movingForward) == 0x363BC ? 1 : -1];
#define g_trafficSystem IN_OBJECT(g_world, 0x4de0, CB3TrafficSystem *)  // 0x006137E0

// 0x00111680 (mgr=EAX, car=EBX): takes the car out of the entity table (src/vehicle/entitytable.cpp), which g_driverMgr is.
void RemoveTrafficVehicle(void *mgr, CB3TrafficVehicle *car);
#define g_driverMgr IN_OBJECT(g_world, 0x3c910, char (*)[])  // 0x0064B310

// Qsort comparators of 0x1A4710.
int CompareByKeyByte9(const void *a, const void *b);    // 0x1A46D0
int CompareByFloat4(const void *a, const void *b);      // 0x1A46B0
int CompareByKeyDword12(const void *a, const void *b);  // 0x1A46F0 (the draw list of the cars that were hit: the dword at +0xC, never written)
// 0x001A4710 CB3TrafficSystem::Render (stdcall, ret 8): draws for `view` the traffic and the cars that were hit (g_crashedTraffic).
void __stdcall RenderTraffic(CB3TrafficSystem *traffic, int view);

#endif
