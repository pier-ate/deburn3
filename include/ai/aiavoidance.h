// How AI drivers avoid traffic and other cars (src/ai/aiavoidance.cpp). The space ahead is split into channels side by
// side; CB3AIAvoidanceMap holds the risk of each, CB3AIAvoidance (derived from it) picks the direction to steer. The
// object is embedded at CAIPlanner+0x2B0 (include/ai/aiplanner.h calls it CAILanePicker).
#ifndef AI_AIAVOIDANCE_H
#define AI_AIAVOIDANCE_H

#include "core/inobject.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "ai/aigaps.h"
#include "ai/aiplanner.h"
#include "ai/airoad.h"
#include "ai/aispline.h"
#include "game/racers.h"
#include "traffic/trafficcar.h"
#include "vehicle/carentity.h"

// Road-lane queries: 0x1742F0 (ai/ailane) the width of the drivable road at a node, 0x175390 (ai/aiplanner) the point at its edge
// on the side of an ERoadEdge, 0x174880 the direction across it, to the right. `seg` is a node of the road segment `lane`.
// AILanePoint must keep the order (lane, seg, ...): its callers set up seg first. Its CAISegHolder is a CRoadSeg: the type's
// name is part of the function's label in aiplanner.cpp.
struct CAISegHolder;
float __stdcall AILaneTotalWidth(unsigned short from, CRoadSeg *lane, unsigned short to);
void  __stdcall AILanePoint(CAISegHolder *lane, unsigned short seg, int side, CVec4 *out);
void  __stdcall AILaneRight(CRoadSeg *lane, unsigned short seg, CVec4 *out);

// 0x1754B0 (ai/aiplanner): lane=EDI, seg=ESI, pos on the stack (ret 4); how far across the drivable road pos is, 0 (left) to 1.
float __stdcall AILaneOffset(CRoadSeg *lane, unsigned short seg, const CVec4 *pos);

// Channels per metre across the road, 5 (0x5A96EC, .data; krInvMoveTime of aiavoidance.cpp).
extern float g_aiRiskScale;

// Near traffic per racer slot (traffic/trafficvehicle): up to 25 car indices per slot, and the counts.
#define g_aiNearCarIds IN_OBJECT(g_world, 0x3aff8, unsigned char (*)[][25])  // 0x006499F8
#define g_aiNearCarCount IN_OBJECT(g_world, 0x3b136, unsigned char (*)[])  // 0x00649B36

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

// What lies nearest in a channel (CB3AIAvoidanceMap::m_obstacleKind).
enum EObstacle
{
    OBSTACLE_NONE            = 0,
    OBSTACLE_BLOCKED_EDGE    = 1,       // a blocked lane at the edge of the road
    OBSTACLE_BLOCKED_BETWEEN = 2,       // a blocked stretch between two lanes
    OBSTACLE_CRASHED_TRAFFIC = 3,
    OBSTACLE_TRAFFIC         = 4,
    OBSTACLE_CRASHING_RACER  = 5,
    OBSTACLE_RACER           = 6,
    OBSTACLE_RESTRICTED      = 7        // nothing in the way, but a lane that may be used only with permission
};

// The side on which CB3AIAvoidance goes round what is in the way (m_side, and the planner's m_side at the same place).
enum EAvoidSide
{
    AVOID_LEFT  = 1,                    // the higher channels
    AVOID_RIGHT = 2,                    // the lower ones
    AVOID_NONE  = 0x10
};

struct CB3AIAvoidanceMap;
// 0x16D420 (ai/aiavoidance; ten stack arguments, ret 0x28): adds the swept box of a car: its position and forward row at the
// start and the end of the sweep, how far `ahead` along the road it is, and the distance and the time to it.
void __stdcall AIAddSweptBox(CB3AIAvoidanceMap *map, int kind, float ahead, float dist, float time,
                   CVec4 *startPos, CVec4 *endPos, CVec4 *startAt, CVec4 *endAt, const CVec4 *box);

// The channels ahead of the car with the risk, the car or thing in the way, and the free space of each.
struct __declspec(align(16)) CB3AIAvoidanceMap
{
    CVec4          m_edgeLeft;                // +0x00
    CVec4          m_edgeRight;                // +0x10
    CVec4          m_carPos;                // +0x20
    CVec4          m_acrossDir;                // +0x30
    signed char    m_obstacleKind[256];            // +0x40 EObstacle by channel
    unsigned char  m_freeSpace[256];            // +0x140 time until it is reached: 0xFF is 8 s, or nothing there
    short          m_coverDist[256];            // +0x240 distance to it: 32767 is 500 m, or nothing there
    unsigned char  m_carChannels;               // +0x440
    unsigned char  m_carHighChannel;               // +0x441
    unsigned char  m_carLowChannel;               // +0x442
    char           m_pad443;
    float          m_roadWidth;               // +0x444
    float          m_carFromLeft;               // +0x448
    float          m_carFromRight;               // +0x44C
    float          m_riskFade;               // +0x450 how much the entries are faded out: 1 - nearness, 0 without full physics (0x105BD0)
    CRacer        *m_racer;             // +0x454

    bool Prepare(CRacer *racer);                        // 0x16D200 (this=ECX, racer=EAX)
    void Update(bool fullPhysics);                      // 0x16D2F0 (this=EAX, ret 4)
    void CheckRaceCar();                                // 0x16EA40 (this=EAX)
    void CheckTraffic();                              // 0x16EB60 (this=EAX)
    void CalculateCarCoverage();                        // 0x170100 (this=ESI)
    int  CalcRiskOfPosition(CRoadSeg *lane, unsigned short seg, const CVec4 *pos,
                            float *average, float *crowded, float *largest);  // 0x16FB50 (this=ESI, lane=EBX, seg=EDI, ret 0x10)

    // Free time (0..8 s) and distance (m) of a channel: inline functions, defined in aiavoidance.cpp, whose GenerateTarget is the only user (the
    // copies it calls: 0x16C370 / 0x16C390, this=EAX, index=ECX).
    float GetFreeSpace(int i) const;
    float GetCoverValue(int i) const;

    void CalculateCarPositionInMap();                   // 0x170260 (this=EBX)
    void CheckNoGoZones();                              // 0x16F6C0 (this on the stack, ret 4)
    void CheckCrashingTraffic();                        // 0x16EC70 (this=EDI)
    // 0x16E5E0 (this=ESI, ret 0x18)
    void AddBox(const CMatrix *m, const CVec4 &v, bool crashing, bool racecar, int kind, const CVec4 *box);
    // 0x16F400 (this=EBX, seg=EAX, node=EDX, ret 0xC)
    void AddSpan(CRoadSeg *seg, unsigned short node, signed char kind, float time, float dist);
    // 0x16FCD0 (this=ECX, channel=EDX, ret 0xC)
    void __fastcall GetChannelRisk(int channel, float *average, float *crowded, float *largest);
};

// 0x16F000 (ai/aiavoidance): map on the stack, ret 4; the channel to aim at.
int __stdcall AIFindBestChannel(CB3AIAvoidanceMap *map);

// Picks the direction that avoids what is in the way, from the map.
struct __declspec(align(16)) CB3AIAvoidance : CB3AIAvoidanceMap
{
    CVec4          m_target;               // +0x460
    CVec4          m_targetDir;               // +0x470
    float          m_480;               // +0x480 written, never read
    float          m_timeToTarget;               // +0x484
    float          m_targetSpeed;               // +0x488
    float          m_48c;               // +0x48C the planner's m_73c, always 20: below 50 racers count for the speed too
    float          m_leftRisk;               // +0x490 the average risk over a car's width in the gap on that side
    float          m_rightRisk;               // +0x494
    float          m_leftRiskSum;               // +0x498 the sum over the channels with less than 2 s free on the way there
    float          m_rightRiskSum;               // +0x49C
    struct CAIPlanner *m_planner;       // +0x4A0 the planner this is part of
    CRacer        *m_owner;             // +0x4A4
    char           m_pad4a8[0x4AC - 0x4A8];
    unsigned char  m_side;               // +0x4AC EAvoidSide
    unsigned char  m_rightChannel;      // +0x4AD the middles of the gaps on the two sides (GenerateTarget)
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
