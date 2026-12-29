// The AI driver's planner: which lane it takes, which corner comes next and how to drive it, which car it chases or attacks and
// where it steers. Embedded at CRacer+0x1A00. The lane and corner part is src/ai/aiplanner.cpp, the behaviour
// src/ai/aibehaviour.cpp, avoiding others src/ai/aiavoidance.cpp and the steering src/ai/aiarbitrator.cpp.
#ifndef AI_AIPLANNER_H
#define AI_AIPLANNER_H

#include "world/entitymgr.h"

#include "core/vec4.h"
#include "ai/aispline.h"

struct CRacer;
struct CB3AIAvoidance;

// +0x2B0: the planner's CB3AIAvoidance (ai/aiavoidance.h). Its Prepare (0x16C3B0, this=ECX) and
// Update (0x16C450, this=EAX) are called through that class.
struct CAILanePicker                    // +0x2B0
{
};

// g_frameTime / g_worldTime: include/world/entitymgr.h (the 0x60EA00 object).

// CAIPlanner::m_cornerKind: what the planner knows of the road ahead.
enum ECornerKind
{
    CORNER_REAL     = 0,                // a corner, with an inside and an outside
    CORNER_STRAIGHT = 1,                // a stretch without a side to it, or one made up when no corner is left
    CORNER_UNKNOWN  = 2                 // not looked for yet, or the last one is behind the car
};

// CAIPlanner::m_cornerStage: the part of the corner the driver is heading for.
enum ECornerStage
{
    CORNERSTAGE_START  = 0,
    CORNERSTAGE_APEX   = 1,
    CORNERSTAGE_END    = 2,
    CORNERSTAGE_PASSED = 4
};

// CAIPlanner::m_cornerSide: the side of the road that is the corner's outside (side 0 is the left, side 1 the right).
enum ECornerSide
{
    CORNERSIDE_NONE  = 0,
    CORNERSIDE_SIDE1 = 2,
    CORNERSIDE_SIDE0 = 4,
    CORNERSIDE_RESET = 5                // no corner looked up yet
};

// An edge of the road for AILanePoint and the planner's edge positions (side 0 is the left, side 1 the right).
enum ERoadEdge
{
    ROADEDGE_SIDE0 = 1,
    ROADEDGE_SIDE1 = 2,
    ROADEDGE_NONE  = 16
};

// CAIPlanner::m_attackMode: how the driver matches another car's speed (UpdateAttack 0x16AF10, CB3AIDriver). Nothing ever sets
// 1 to 3.
enum EAttackMode
{
    ATTACK_NONE         = 0,
    ATTACK_WHILE_AHEAD  = 1,            // takes the target's speed while that car is ahead
    ATTACK_WHILE_BEHIND = 2,            // .. while it is behind
    ATTACK_KEEP_SPEED   = 3,            // .. always
    ATTACK_CATCH_UP     = 4,            // goes for m_attackTarget as fast as it can
    ATTACK_MATCH_SPEED  = 5             // goes for it and takes its speed
};

struct __declspec(align(16)) CAIPlanner
{
    char            m_pad000[0x04];
    CRacer         *m_driver;           // +0x004 the racer this planner belongs to (m_racer is the same one)
    char            m_pad008[0x10 - 0x08];
    CAISplineBlock  m_spline;           // +0x010 the path along the road
    int             m_behaviourState;              // +0x170
    char            m_pad174[0x180 - 0x174];
    CVec4           m_target;           // +0x180 position to steer at directly
    bool            m_aimAtTarget;              // +0x190 steer straight at m_target (ai/aiarbitrator)
    bool            m_attacking;              // +0x191
    bool            m_matchSpeed;              // +0x192
    char            m_pad193[0x19C - 0x193];
    float           m_behaviourEndTime;              // +0x19C (-1 = unset)
    float           m_startTime;        // +0x1A0 (g_worldTime when reset)
    char            m_pad1A4[0x1A8 - 0x1A4];
    float           m_sideGap;              // +0x1A8
    float           m_aheadGap;              // +0x1AC
    bool            m_linedUp;              // +0x1B0
    bool            m_canBlock;              // +0x1B1
    bool            m_canMatchSpeed;              // +0x1B2
    char            m_pad1B3[0x1B4 - 0x1B3];
    CRacer         *m_owner;            // +0x1B4 the behaviour's CAIBehaviour::m_owner, the same racer
    CRacer         *m_chasedRacer;              // +0x1B8 racer being chased (0 = none)
    char            m_pad1BC[0x1D0 - 0x1BC];
    float           m_roadSpeed;              // +0x1D0 how fast the road ahead may be driven (UpdateRoadSpeed)
    struct CRoadSeg *m_seg;             // +0x1D4 the road segment (lane) it follows
    unsigned short  m_node;             // +0x1D8 the node of m_seg (0xFFFF = none)
    char            m_pad1DA[0x1DC - 0x1DA];
    float           m_targetAcross;     // +0x1DC how far across the lane m_targetPoint lies, 0..1 (0x178190)
    float           m_carAlong;        // +0x1E0 how far the car is along the road from m_node to the next, 0..1
    float           m_oncomingWait;              // +0x1E4 seconds until it may use the oncoming lanes again
    float           m_oncomingTimeLeft;              // +0x1E8 seconds for which it still may
    float           m_driftCornerRadius; // +0x1EC 170 m: tighter corners are taken drifting (0x1787D0, 0x1772A0)
    bool            m_oncomingAllowed;              // +0x1F0 nodes of kinds 1 and 3 count as free (0x178520); in a real corner they always do
    bool            m_restrictedAllowed;    // +0x1F1 the same for kind 4 (NODEKIND_RESTRICTED)
    bool            m_1f2;              // +0x1F2 no reader found
    char            m_wideApex;            // +0x1F3 the corner's apex is taken a car's width further from the edge
    int             m_cornerSide;              // +0x1F4 ECornerSide
    int             m_cornerStage;              // +0x1F8 ECornerStage
    int             m_cornerKind;              // +0x1FC ECornerKind
    CVec4           m_targetPoint;              // +0x200 the point it drives to
    short           m_targetNode;          // +0x210 the node of m_seg that point is at
    char            m_driftCorner;      // +0x212 drift now (UpdateDriftFlag)
    char            m_takeDrifting;      // +0x213 this corner is one to drift: its speed is raised by 2 % (0x176150)
    short           m_cornerStartNode;              // +0x214 the corner's nodes
    short           m_cornerApexNode;              // +0x216
    short           m_cornerEndNode;          // +0x218
    char            m_pad21A[0x220 - 0x21A];
    CVec4           m_cornerStart;              // +0x220 the points to drive to at those nodes, near an edge of the road
    CVec4           m_cornerApex;              // +0x230
    CVec4           m_cornerExit;              // +0x240
    CVec4           m_exitDir;              // +0x250 the direction of the road at the corner's end
    signed char     m_edgeSegs[3];           // +0x260 for start, apex and end: the lane whose edge was taken (-1 = none),
    char            m_pad263;
    short           m_edgeNodes[3];           // +0x264 the node there
    char            m_pad26A[2];
    int             m_edgeSides[3];           // +0x26C and which edge: ERoadEdge
    char            m_pad278[0x280 - 0x278];
    CVec4           m_targetOffset;     // +0x280 from the car to m_targetPoint
    unsigned char   m_lane;             // +0x290 not a lane number: 0 once it has a lane (m_seg), 0xFF = none yet
    bool            m_restrictedSoft;  // +0x291 what a node of kind 4 gives when it is not free: 1 or 4 (0x178520)
    bool            m_oncomingSoft;              // +0x292 the same for kinds 1 and 3
    bool            m_293;              // +0x293 written, never read
    bool            m_294;              // +0x294 written, never read
    bool            m_295;              // +0x295 written, never read
    bool            m_forceTarget;              // +0x296 move the target point on at the next update in any case
    char            m_pad297[0x298 - 0x297];
    float           m_cornerRadius;     // +0x298 metres; the same number is taken as the speed for the corner in m/s (0x176150)
    float           m_unusedCornerSpeed; // +0x29C 0 from AIFindNextCorner; written, never read
    float           m_cornerAngle;      // +0x2A0 degrees between its first and its last node (0x1772A0); never read
    short           m_unusedCornerNode; // +0x2A4 written, never read
    short           m_cornerSearchNode;              // +0x2A6 0 or 0xFFFF
    char            m_pad2A8[0x2B0 - 0x2A8];
    CAILanePicker   m_lanes;            // +0x2B0
    char            m_pad2B1[0x720 - 0x2B1];
    CVec4           m_cruiseDir;        // +0x720 direction when not steering at anything
    char            m_pad730[0x734 - 0x730];
    float           m_cruiseTime;       // +0x734 seconds to the point, not a distance (CB3AIAvoidance::m_timeToTarget)
    float           m_avoidSpeed;              // +0x738
    float           m_73c;                     // +0x73C set to 20 (CB3AICar::Prepare); read as CB3AIAvoidance::m_48c
    float           m_leftRisk;              // +0x740 these four and m_side: CB3AIAvoidance's
    float           m_rightRisk;              // +0x744
    float           m_leftRiskSum;              // +0x748
    float           m_rightRiskSum;              // +0x74C
    char            m_pad750[0x75C - 0x750];
    char            m_side;             // +0x75C EAvoidSide (ai/aiavoidance.h)
    char            m_pad75D[0x760 - 0x75D];
    CRacer         *m_racer;            // +0x760 the racer this planner drives
    char            m_pad764[0x770 - 0x764];
    CVec4           m_steerDir;         // +0x770
    float           m_speedLimit;              // +0x780
    float           m_steerTime;        // +0x784 seconds to the point it steers at (metres while nearly standing)
    char            m_wantsDrift;              // +0x788 (a byte copy of m_driftCorner in TargetSteering, not a bool)
    bool            m_steering;         // +0x789
    char            m_pad78A[0x78C - 0x78A];
    int             m_aheadOfPlayer;    // +0x78C 0 = n/a, 1 = ahead of player 0, 2 = behind; no reader found
    int             m_attackMode;       // +0x790 EAttackMode
    CRacer         *m_attackTarget;     // +0x794
    bool            m_ignoreAvoidSpeed;              // +0x798

    __forceinline CB3AIAvoidance &Avoidance() { return *(CB3AIAvoidance *)&m_lanes; }     // +0x2B0 (ai/aiavoidance.h)

    void ResetLanes();                  // 0x176090 (ai/aiplanner; this=EAX, preserved) forgets the corner
    void Reset();                       // 0x179760 (ai/aiplannerreset; this=EAX)
    bool Prepare();                 // 0x175A10 (ai/aiplanner; this=ESI)
    bool InitSteering();                // 0x16AA50 (ai/aiarbitrator; this=EAX)
    void UpdateSteering(bool keep);     // 0x16AAC0 (ai/aiarbitrator; this on the stack, ret 8)
    void UpdateTarget();                // 0x175B10 (ai/aiplanner; this on the stack, ret 4)
    void CruiseSteering();              // 0x16ADF0 (ai/aiarbitrator; this=EAX)
    void TargetSteering();              // 0x16AE20 (ai/aiarbitrator; this=ESI)
    void UpdateAheadOfPlayer();         // 0x16AEA0 (ai/aiarbitrator; this=EDI)
    void UpdateAttack();                // 0x16AF10 (ai/aiarbitrator; this=ECX)
    void UpdateTargetAcross();          // 0x178190 (ai/aiplanner; this=EBX)
    void UpdateDriftFlag();             // 0x1787D0 (ai/aiplanner; this=EAX) sets the byte at +0x212
    float CarAlongShare();              // 0x1782B0 (ai/aiplanner; this=ECX) along the road to the next node, at most 1
    float CarAcrossShare();             // 0x178250 (ai/aiplanner; this=EAX) across the lane, 0..1
    void PointAlong(unsigned short node, float dist, CVec4 *out);   // 0x1781C0 (ai/aiplanner; this=EDI, node=ESI, ret 8)
    void SetAheadPoint(unsigned short node, CVec4 *out);            // 0x178100 (ai/aiplanner; this=EAX, node=ESI, ret 4)
    void ApplyLaneChoice();             // 0x1769E0 (ai/aiplanner; this=EAX) sets the target point
    void UpdateRoadSpeed();         // 0x176150 (ai/aiplanner; this=EDI; called from UpdateTarget 0x175B10)
    void CalculateNearEdgePosition(unsigned short node, int side, CVec4 *out, unsigned char *outSeg, unsigned short *outNode);   // 0x1778C0 (node=EAX, this on the stack; ret 0x14)
    void CalculateNextTargetPosition(); // 0x176AF0 (this on the stack, ret 4; not in the vtable)
    void CalculateEdgePosition(unsigned short apexNode, unsigned short startNode, int side, CVec4 *out,
                               unsigned char *outSeg, unsigned short *outNode);   // 0x177B90 (this on the stack, ret 0x1C)
    bool FindNextCorner();                   // 0x1771D0 (ai/aiplanner; this=EAX) looks up the next corner (AIFindNextCorner)
};
// 0x1772A0 (ai/aiplanner): the look-up in the track's corner table; self first, then 12 more stack args (ret 0x34).
struct CRoadSeg;
bool __stdcall AIFindNextCorner(CAIPlanner *self, CRoadSeg *seg, unsigned short node, short *startNode,
                                short *apexNode, short *endNode, float *radius, float *unusedSpeed, float *angle, int *side,
                                int *kind, char *takeDrifting, char *wideApex);
// 0x175A00: the CRT's acosf.
float AIAcosf(float x);

typedef char CheckSize_CAIPlanner[sizeof(CAIPlanner) == 0x7A0 ? 1 : -1];

// 0x16A9F0 (ai/aiarbitrator): resets the AI's shared counters and seeds the AI random generator once.
void AIResetShared();

#endif
