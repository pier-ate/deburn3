// CB3PlayerCar: a local player as a racer: loads the car model and follows the car round the track; CVehicle reads the pad and
// drives it (vehicle/localplayercar.cpp). Table 0x3B11A0; src/vehicle/vehiclemodel.cpp, 0x18C2C0-0x18E820. CB3AICar
// (ai/aidriver.h) is its AI sibling, with the same member offsets. The front end's show cars use the same objects.
#ifndef VEHICLE_VEHICLEMODEL_H
#define VEHICLE_VEHICLEMODEL_H

#include "core/defs.h"
#include "core/vec4.h"
#include "vehicle/modelbase.h"

class CB3PlayerCar : public CPlannedCar         // slots 8 and 9: vehicle/modelbase.h
{
public:
    virtual bool Prepare();
    virtual void Update();
    virtual void Release();                       // 0x18C6C0 (reset)
    virtual void StartCrashing(int a);                  // 0x18C7D0 (ret 4; a unused)
    virtual void StopCrashing();
    virtual CVec4 GetPosition();                      // 0x18CA70 (hidden result pointer on the stack, ret 4)
    virtual int  GetSlice();                       // 0x18CAC0
    virtual bool PrepareSound();                       // 0x18C6F0: claims a player or AI voice, returns its Init result

    // 0x18E670 (this=ESI, id on the stack, ret 8): remembers the car id and its category.
    void SetCar(CgsID id);

    char    m_pad04[0x40 - 4];
    CVec4   m_pos;                               // +0x40
    char    m_pad50[0x54 - 0x50];
    float   m_rollSin, m_rollCos, m_pitchSin, m_pitchCos;             // +0x54 (reset to 0, 1, 0, 1)
    char    m_pad64[0x18D0 - 0x64];
    int     m_slice;                             // +0x18D0
    char    m_pad18D4[0x18F0 - 0x18D4];
    int     m_retiredSlice;                             // +0x18F0
    char    m_pad18F4[0x18FA - 0x18F4];
    bool    m_crashing;                             // +0x18FA
    char    m_pad18FB[0x1970 - 0x18FB];
    int     m_carIdLo;                             // +0x1970 car id (low)
    int     m_carIdHi;                             // +0x1974 car id (high)
    char    m_pad1978[0x1980 - 0x1978];
    int     m_carCategory;                             // +0x1980 category of the car
    char    m_pad1984[0x19AB - 0x1984];
    bool    m_atReplayPlace;                             // +0x19AB drawn off its place while a slam shakes it
    char    m_pad19AC[0x2410 - 0x19AC];
    unsigned char m_lastCheckpoint;                       // +0x2410
    char    m_pad2411[0x2464 - 0x2411];
    int     m_loadState;                             // +0x2464
    char    m_pad2468[0x2470 - 0x2468];
    struct CPad **m_pads;                        // +0x2470 the player's pads (an entry of 0x24 bytes at g_game+0x28930)
    char    m_pad2474[0x2480 - 0x2474];
    char    m_crashRecorder[0x27D0 - 0x2480];    // +0x2480 an SFxObj (fx/fxtypes.h): CRaceProgress::crashRecorder points here
    int     m_playerIndex;                            // +0x27D0 local player index
    char    m_pad27D4[0x27D9 - 0x27D4];
    bool    m_watching;                             // +0x27D9
};
typedef char CheckSize_CB3PlayerCar[sizeof(CB3PlayerCar) == 0x27E0 ? 1 : -1];

// The third kind of racer (table 0x3B11C8): a car that a player on another console drives. The world owns five
// (SEntNetworkRacer, world/entitylayout.h).
class CVehicleAudioAI;
class CB3NetworkCar : public CB3RaceCar         // slots 3, 5 and 6: vehicle/modelbase.h
{
public:
    virtual bool Prepare();                       // 0x18C2C0 (this=ECX): resets the input record, then tail-calls CB3RaceCar::Prepare
    virtual void Update();
    virtual void Release();
    virtual void StopCrashing();
    virtual bool PrepareSound();                      // 0x18C3D0 (this=ECX): claims an AI engine voice and starts it
    virtual void OnSetActive(bool active);           // 0x18E6B0 (ret 4)

    // 0x18D0E0 (the .bgv loader) is CB3RaceCar::Prepare (vehicle/modelbase.h): call it qualified through a cast.

    char    m_pad04[0x179C - 4];
    int     m_driveStage;                             // +0x179C
    char    m_pad17A0[0x1924 - 0x17A0];
    CVehicleAudioAI *m_voice;                   // +0x1924
    char    m_pad1928[0x1970 - 0x1928];
    int     m_carIdLo;                             // +0x1970 car id (low)
    int     m_carIdHi;                             // +0x1974 car id (high)
    char    m_pad1978[0x19BC - 0x1978];
    signed char m_slot;                         // +0x19BC
};

// 0x18CB60 (self=EAX, on=ECX): lets the AI drive a local player's car, or gives it back. The flag is at +0x27D8.
class CB3AICar;
void SetAIControlled(CB3AICar *self, bool on);
// 0x18D020 (self=EAX): the state of any racer before its first car is loaded (callers 0x1705F0 and 0x1A9F29).
void ResetModelState(CB3AICar *self);

// 0x18E2A0 (self=EDX, segment=EBX, node on the stack, ret 4): true if no other racer is at this node of this road segment.
struct CRacer;
bool __stdcall IsRoadPlaceFree(CRacer *self, int segment, short node);

// 0x18E2F0 (node=ECX, seg=EDX, self/flag/outSeg/outNode on the stack, ret 0x10): goes across the lanes
// from `node` of `seg` (to link 1's side when `flag`, that is g_raceState.roadDirection, is false, link 0's when set) to the
// first node where a car may be put back and no other racer is; stores it in *outSeg / *outNode. Callers 0x1709F0, 0x18C940.
// Declared as the member CRoadSeg::FindFreeRoadNode(node, self, flag, outSeg, outNode) in ai/airoad.h; must be a member.

#endif
