// How AI drivers avoid traffic and other cars (src/ai/aiavoidance.cpp). The space ahead is split into channels side by
// side; CB3AIAvoidanceMap holds the risk of each, CB3AIAvoidance (derived from it) picks the direction to steer. The
// object is embedded at CAIPlanner+0x2B0 (include/ai/aiplanner.h calls it CAILanePicker).
#ifndef AI_AIAVOIDANCE_H
#define AI_AIAVOIDANCE_H

#include "core/inobject.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "ai/aigaps.h"                  // CAIRacerBack, CAISegHolder
#include "traffic/trafficcar.h"         // CTrafficBody
#include "vehicle/carentity.h"

// A racer as the avoidance map reads it (the racer is also a car object: its world matrix is at
// +0x10, its collision body at +0x50). The same object as game/racers.h's CRacer.
struct __declspec(align(16)) CAIAvoidRacer
{
    char           m_pad00[0x10];
    CMatrix        m_matrix;            // +0x10 (position row = +0x40)
    CTrafficBody  *m_body;              // +0x50
    char           m_pad54[0x10DC - 0x54];
    float          m_time;              // +0x10DC race time
    char           m_pad10E0[0x1198 - 0x10E0];
    CAIRacerBack  *m_self;              // +0x1198 (progress.racer)
    char           m_pad119C[0x134C - 0x119C];
    int            m_state;             // +0x134C 0 = not racing
    char           m_pad1350[0x15DC - 0x1350];
    CAIAvoidRacer *m_lastHitBy;              // +0x15DC
    char           m_pad15E0[0x1654 - 0x15E0];
    float          m_lastRubTime;              // +0x1654
    char           m_pad1658[0x18C4 - 0x1658];
    CAISegHolder  *m_lane;              // +0x18C4
    unsigned short m_seg;               // +0x18C8
    char           m_pad18CA[2];
    float          m_roadFrac;          // +0x18CC how far from that node to the next, 0..1
    char           m_pad18D0[0x18E0 - 0x18D0];
    CVec4          m_roadDir;           // +0x18E0 direction of the road
    char           m_pad18F0[0x18FA - 0x18F0];
    bool           m_crashing;              // +0x18FA
    char           m_pad18FB[0x1920 - 0x18FB];
    int            m_kind;              // +0x1920 0 = human player
    char           m_pad1924[0x19BC - 0x1924];
    signed char    m_slot;              // +0x19BC
    // The planner (+0x1A00, ai/aiplanner.h); the four vectors are its spline's (ai/aispline.h's CAISplineBlock at +0x1A10).
    char           m_pad19BD[0x1AD0 - 0x19BD];
    CVec4          m_lastDir;           // +0x1AD0
    CVec4          m_lastRight;         // +0x1AE0
    CVec4          m_firstDir;          // +0x1AF0
    CVec4          m_firstRight;        // +0x1B00
    char           m_pad1B10[0x1B61 - 0x1B10];
    bool           m_diverted;          // +0x1B61 CAISplineBlock::m_diverted
    char           m_pad1B62[0x1B90 - 0x1B62];
    bool           m_aimAtTarget;       // +0x1B90 CAIPlanner::m_aimAtTarget
    char           m_pad1B91[0x1BB8 - 0x1B91];
    CAIAvoidRacer *m_chasedRacer;              // +0x1BB8
    char           m_pad1BBC[0x1BF4 - 0x1BBC];
    int            m_cornerSide;        // +0x1BF4
    int            m_cornerStage;       // +0x1BF8
    int            m_cornerKind;        // +0x1BFC 0 = the next corner is known
    char           m_pad1C00[0x2440 - 0x1C00];
    CCarEntity    *m_car;               // +0x2440
    float          m_carWidth;              // +0x2444
    float          m_carLength;              // +0x2448
    char           m_pad244C[0x27D8 - 0x244C];
    bool           m_out;               // +0x27D8
    char           m_pad27D9[0x27E0 - 0x27D9];
};

// Road-lane queries: 0x1742F0 (ai/ailane) the width of the drivable road at a node, 0x175390 (ai/aiplanner) the point at its edge
// on side 1 or 2, 0x174880 the direction across it. `lane` is a road segment (CRoadSeg) and `seg` a node.
// AILanePoint must keep the order (lane, seg, ...): its callers set up seg first.
float __stdcall AILaneLength(unsigned short from, CAISegHolder *lane, unsigned short to);
void  __stdcall AILanePoint(CAISegHolder *lane, unsigned short seg, int side, CVec4 *out);
void  __stdcall AILaneRight(CAISegHolder *lane, unsigned short seg, CVec4 *out);

// 0x1754B0 (ai/aiplanner): lane=EDI, seg=ESI, pos on the stack (ret 4); how far across the drivable road pos is, 0..1.
float __stdcall AILaneOffset(CAISegHolder *lane, unsigned short seg, const CVec4 *pos);

// The tuned risk scale (0x5A96EC, .data; set elsewhere).
extern float g_aiRiskScale;

// Near traffic per racer slot (traffic/trafficvehicle): up to 25 car indices per slot, and the counts.
#define g_aiNearCarIds IN_OBJECT(g_world, 0x3aff8, unsigned char (*)[][25])  // 0x006499F8
#define g_aiNearCarCount IN_OBJECT(g_world, 0x3b136, unsigned char (*)[])  // 0x00649B36

struct CRoadSeg;

// A flow (traffic) car as CB3AIAvoidanceMap::CheckCrashingTraffic reads it: velocity at +0xB0
// (w = speed), world matrix pointer at +0x204, traffic driver slot at +0x242B. Also read through the racer's car (+0x2440).
struct __declspec(align(16)) CAIFlowCar
{
    char     pad00[0xB0];
    CVec4    m_vel;                     // +0xB0 (w = speed at +0xBC)
    CVec4    m_direction;               // +0xC0 of the velocity (CCarFields::m_direction)
    char     padD0[0x204 - 0xD0];
    CMatrix *m_matrix;                  // +0x204
    char     pad208[0x242B - 0x208];
    signed char m_slot;                 // +0x242B
};

struct CB3AIAvoidanceMap;
// 0x16D420 (ai/aiavoidance; ten stack arguments, ret 0x28): adds the swept box of a crashing car:
// two world rows (p0/p1 are the translation rows of the matrix at the start and end of the sweep).
void __stdcall AIAddSweptBox(CB3AIAvoidanceMap *map, int kind, float side, float dist, float cover,
                   CVec4 *p0, CVec4 *p1, CVec4 *at0, CVec4 *at1, const CVec4 *box);

// The channels ahead of the car with the risk, the car or thing in the way, and the free space of each.
struct __declspec(align(16)) CB3AIAvoidanceMap
{
    CVec4          m_edgeLeft;                // +0x00
    CVec4          m_edgeRight;                // +0x10
    CVec4          m_carPos;                // +0x20
    CVec4          m_acrossDir;                // +0x30
    signed char    m_obstacleKind[256];            // +0x40 by channel: AddBox's kind of the nearest obstacle (4 traffic, 5 / 6 racers)
    unsigned char  m_freeSpace[256];            // +0x140 (0xFF = unused)
    short          m_coverDist[256];            // +0x240
    unsigned char  m_carChannels;               // +0x440
    unsigned char  m_carHighChannel;               // +0x441
    unsigned char  m_carLowChannel;               // +0x442
    char           m_pad443;
    float          m_roadWidth;               // +0x444
    float          m_carFromLeft;               // +0x448
    float          m_carFromRight;               // +0x44C
    float          m_riskFade;               // +0x450
    CAIAvoidRacer *m_racer;             // +0x454

    bool Prepare(CAIAvoidRacer *racer);                 // 0x16D200 (this=ECX, racer=EAX)
    void Update(bool crashing);                         // 0x16D2F0 (this=EAX, ret 4)
    void CheckTraffic();                                // 0x16EA40 (this=EAX)
    void AddTrafficCars();                              // 0x16EB60 (this=EAX)
    void CalculateCarCoverage();                        // 0x170100 (this=ESI)
    int  CalcRiskOfPosition(CAISegHolder *lane, unsigned short seg, const CVec4 *pos,
                            float *a, float *b, float *c);  // 0x16FB50 (this=ESI, lane=EBX, seg=EDI, ret 0x10)

    // Free space (0..8) and cover value of a channel: inline functions, defined in aiavoidance.cpp, whose GenerateTarget is the only user (the
    // copies it calls: 0x16C370 / 0x16C390, this=EAX, index=ECX).
    float GetFreeSpace(int i) const;
    float GetCoverValue(int i) const;

    void CalculateCarPositionInMap();                   // 0x170260 (this=EBX)
    void CheckNoGoZones();                              // 0x16F6C0 (this on the stack, ret 4)
    void CheckCrashingTraffic();                        // 0x16EC70 (this=EDI)
    void AddBox(const CMatrix *m, const CVec4 &v, bool a, bool b, int kind, const CVec4 *box);  // 0x16E5E0 (this=ESI, ret 0x18)
    void AddSpan(CRoadSeg *seg, unsigned short node, signed char risk, float cover, float c);   // 0x16F400 (this=EBX, seg=EAX, node=EDX, ret 0xC)
    void __fastcall GetChannelRisk(int channel, float *a, float *b, float *c);    // 0x16FCD0 (this=ECX, channel=EDX, ret 0xC)
};

// 0x16F000 (ai/aiavoidance): map on the stack, ret 4; the channel to aim at.
int __stdcall AIFindBestChannel(CB3AIAvoidanceMap *map);

// Picks the direction that avoids what is in the way, from the map.
struct __declspec(align(16)) CB3AIAvoidance : CB3AIAvoidanceMap
{
    CVec4          m_target;               // +0x460
    CVec4          m_targetDir;               // +0x470
    float          m_480;               // +0x480
    float          m_timeToTarget;               // +0x484
    float          m_targetSpeed;               // +0x488
    float          m_48c;               // +0x48C
    float          m_leftRisk;               // +0x490
    float          m_rightRisk;               // +0x494
    float          m_leftRiskSum;               // +0x498
    float          m_rightRiskSum;               // +0x49C
    struct CAIPlanner *m_planner;       // +0x4A0 the planner this is part of
    CAIAvoidRacer *m_owner;             // +0x4A4
    char           m_pad4a8[0x4AC - 0x4A8];
    unsigned char  m_side;               // +0x4AC
    unsigned char  m_rightChannel;      // +0x4AD edges of the gap found by GenerateTarget
    unsigned char  m_leftChannel;       // +0x4AE
    unsigned char  m_tick;              // +0x4AF

    bool Prepare();                                     // 0x16C3B0 (this=ECX)
    void Update();                                      // 0x16C450 (this=EAX)
    void GenerateTarget();                              // 0x16C4B0 (this=ESI)
};

// 0x1705F0 (this=ESI): resets one AI driver (callers 0x1A9EC0 and 0x1A9F00). `index` is unused but must stay:
// the callers' loops still count it.
class CB3AICar;
void ResetAIDriver(CB3AICar *self, int index);

#endif
