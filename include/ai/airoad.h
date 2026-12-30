// The road network the AI drives by (src/ai/ailane.cpp and src/ai/aiplanner.cpp). A road segment (CRoadSeg) is one lane; they
// lie in a table at 0x0060EA2C, inside the world object. Its track is a row of nodes in driving order; the next node ahead is
// simply the next one in the row, and each node names the lane beside it on either side ("link" or "side" 0 on the left and 1 on the
// right).
#ifndef AI_AIROAD_H
#define AI_AIROAD_H

#include "core/inobject.h"
#include "core/vec4.h"

// The kind of a node: the low three bits of CRoadNode::m_flags. 0 and 2 are ordinary road (2 is as rare as 3: about 100 nodes each in
// all the tracks' files, against more than 40000 each of 0 and 1). No track has 6 or 7, though 0x18E2F0 asks for 7 and would put no
// car back there.
enum ENodeKind
{
    NODEKIND_ONCOMING_1 = 1,            // the oncoming lanes; what tells the two kinds apart is not known
    NODEKIND_ONCOMING_3 = 3,
    NODEKIND_RESTRICTED = 4,            // a strip beside the lanes, typically 3 m wide; to be used only with permission
                                        // (CAIPlanner::m_restrictedAllowed)
    NODEKIND_BLOCKED    = 5,            // nobody can drive here; most are the 50 m on either side of the road
    NODEKIND_MASK       = 7
};

// The top two bits of CRoadNode::m_flags: where across the lane a car that left the road is put back (RepositionCarInLane 0x18E3E0),
// between the lane's edge points m_a and m_b. With both bits it is the middle; with none, no car is put back at this node
// (FindFreeRoadNode).
enum EPutBack
{
    PUTBACK_NEAR_A = 0x40,              // a fifth of the way from m_a to m_b
    PUTBACK_NEAR_B = 0x80,              // four fifths
    PUTBACK_MASK   = 0xC0
};

// Where a position lies beside or beyond a stretch of lane: the bits that CRoadSeg::OutsideFlags returns (0 = inside).
enum EOutside
{
    OUTSIDE_SIDE0   = 1,                // beside it, where the lane on side 0 is
    OUTSIDE_SIDE1   = 2,
    OUTSIDE_AHEAD   = 4,                // further along the road
    OUTSIDE_BEHIND  = 8,
    OUTSIDE_NO_STEP = 0x10              // not a bit: the walks along the road start with it as "the last step went nowhere"
};

// Whether a driver may use a lane: the bits of CRoadSeg::GetLaneUseFlags, RoadLaneCheck and RoadLaneState (0 = yes).
enum ELaneUse
{
    LANEUSE_AVOID      = 1,             // only if there is nothing better
    LANEUSE_TRACK_ENDS = 2,             // an open track ends on the way
    LANEUSE_FORBIDDEN  = 4              // blocked, or the driver must not use it now
};

// A node of a lane with the lanes to its two sides. 10 bytes.
struct CRoadNode
{
    short          m_slice;             // +0x00 the slice of the track it lies in (CRaceProgress::slice)
    unsigned char  m_corner;                // +0x02 the corner the node lies in (index of a SCornerEntry, ai/aiplanner.cpp), 0xFF = none
    unsigned char  m_flags;             // +0x03 low three bits: ENodeKind; top two: EPutBack
    unsigned char  m_seg[2];            // +0x04 the lane beside it on side 0/1 (0xFF = none)
    unsigned short m_next[2];           // +0x06 the node there that lies beside this one
};

// How far along its segment a node lies. 8 bytes.
struct CRoadDistance
{
    float          m_atEnd;             // +0x00 length of the segment up to the end of this node
    float          m_pad04;
};

// The two edges of a lane at a node, as indices into the point table g_trackDataTables[4] (CVec4s). 4 bytes.
struct CAILaneLink { unsigned short m_a, m_b; };

// The points and nodes of a road segment, in driving order.
struct CRoadTrack
{
    CAILaneLink   *m_points;            // +0x00 the edges of the lane, one entry for each node and one more for the end
    const CRoadDistance *m_distances;   // +0x04 one for each node
    CRoadNode     *m_nodes;             // +0x08
    unsigned short m_count;             // +0x0C
    bool           m_loops;             // +0x0E

    // 0x173C60 (ai/ailane; this=EDI, from=ECX, count=EDX): true if none of the `count` nodes from
    // `from` (wrapping on a looped track) is of kind 5.
    bool ClearAhead(unsigned short from, unsigned short count);
    bool GetSplineIndices(unsigned short node, int *out);   // 0x178D20 (six node numbers; false when the track has < 6 nodes)
};

struct CAIPlanner;
struct CWorldPos;
struct CRacer;
// A stretch of road with one lane. Positions on it are node numbers.
struct CRoadSeg
{
    unsigned char m_id;                 // +0x00
    char          m_pad01[3];
    CRoadTrack   *m_track;              // +0x04

    CRoadNode *Node(unsigned short n) { return &m_track->m_nodes[n]; }

    // 0x174A50 (this=EAX, a on the stack, b=ESI; ret 4): true when a is at or ahead of b.
    bool      IsAtOrAhead(unsigned short a, unsigned short b);
    void      GetLeftVector(unsigned short node, CVec4 *out);   // 0x1746F0 (this=ECX, ret 8): the vector across the lane, to the left
    CRoadSeg *Step(unsigned short *node, int link);         // 0x175360 (this=EAX, node=ECX, link on the stack; ret 4)

    // 0x174740: node=EAX, this and out on the stack (ret 8). The direction of the lane at the node, not normalised.
    void GetRoadDirection(unsigned short node, CVec4 *out);
    // 0x175930: this=EDI, node=ESI, pos and margin on the stack (ret 8); returns XMM0. How far across the lane, 0..1.
    float Distance(unsigned short node, CVec4 *pos, float margin);
    // 0x175860: this=EDI, node=EAX, pos on the stack (ret 4); returns XMM0. How far along the road to the next node, 0..1.
    float DistanceTo(unsigned short node, CVec4 *pos);
    // 0x174A90: this=ECX, a=EDX, b=ESI; track length from node b to node a (float in XMM0).
    float Span(unsigned short a, unsigned short b);
    // 0x175250: this=ESI, node=EDI, link on the stack (ret 4); the segment reached (this if none).
    CRoadSeg *StepSeg(unsigned short *node, int link);
    float     DistanceAtNode(float t);                      // 0x174E70 (this=EAX, t on the stack; ret 4)
    CRoadSeg *StepLink(int link, unsigned short *node);     // 0x175020 (this=ECX, link=EAX, node on the stack; ret 4)
    CRoadSeg *AdvanceNode(unsigned short *node, signed char delta);   // 0x174EE0 (this=ECX, node=EAX, delta on the stack; ret 4)
    unsigned  LaneState(CAIPlanner *pl, unsigned short node);    // 0x178520 (this=ECX, pl=EDX, node on the stack; ret 4)
    CRoadSeg *FollowLink(unsigned short *node, int link);        // 0x1750C0 (this=ECX, node and link on the stack; ret 8)
    // 0x174AF0 (this=EAX, pos and node on the stack; ret 8; result XMM0): metres past the node along the road, not sideways.
    float     DistanceAlongLink(CVec4 *pos, unsigned short node);
    // Whether the planner's driver may use the lane's nodes from..to: 0 = yes, else bits (4 must not, 1 should avoid, 2 the
    // track ends). It compares no lanes.
    int       GetLaneUseFlags(unsigned short from, CAIPlanner *pl, unsigned short to);  // 0x178310 (this=ECX, from=EDX; pl, to on the stack; ret 8)
    // 0x174050 (ai/ailane): node=ECX, this=EDX, ctx on the stack (ret 4); mask of the lane edges the position ctx (a CVec4)
    // (EOutside) is beyond.
    // Must stay a member without a calling convention: the callers set up node before this.
    unsigned  OutsideFlags(unsigned short node, CWorldPos *ctx);
    // 0x18E2F0 (vehiclemodel): node=ECX, this=EDX, self/flag/outSeg/outNode on the stack (ret 0x10); the
    // first free lane across the road beside `node` (towards side 1 when !flag, side 0 when set), never this one. Must stay a member without a calling
    // convention, like OutsideFlags, and node must be an int: as an unsigned short it goes on the stack.
    bool      FindFreeRoadNode(int node, CRacer *self, bool flag, CRoadSeg **outSeg,
                               unsigned short *outNode);
};
#define g_roadSegs IN_OBJECT(g_world, 0x2c, CRoadSeg (*)[])  // 0x0060EA2C

// 0x174FE0 (ai/aiplanner): link=EAX, seg=ECX, node=EDI; returns the segment reached (0 = none).
CRoadSeg *RoadNextOnLink(unsigned short *node, CRoadSeg *seg, int link);

// 0x174BE0 (ai/aiplanner): seg, a, b all on the stack (ret 0xC); result XMM0.
float __stdcall RoadSpanBetween(CRoadSeg *seg, float a, float b);

// 0x173C40 (ai/ailane): slot in AL, count in EDX, start on the stack (cdecl).
bool RoadRangeClear(unsigned char slot, unsigned short count, unsigned short start);
// 0x175190 (ai/aiplanner): five stack args, ret 0x14.
void __stdcall RoadStepFind(CRoadSeg *seg, unsigned short node, int link, unsigned char *outSeg, unsigned short *outNode);
void __stdcall RoadFind(CRoadSeg *seg, unsigned short node, int link, unsigned char *outSeg, unsigned short *outNode, bool fwd);   // 0x1752A0 (ai/aiplanner; seg=EAX, node=DX, the rest on the stack, ret 0x10)

#include "core/vec4init.h"
extern CVec4F g_vecUp;                  // 0x0040A8C0 (0, 1, 0, 0) defined in vehicle/contactimpulse.cpp

// Four floats copied as plain dwords (no 16-byte alignment).
struct CVec4Raw { float x, y, z, w; };

// A racer in the sort by difficulty of CB3AIDriver::CalcDifficultyIndex (0x172780 is its qsort comparator).
struct CAISortEntry
{
    int  m_index;
    int  m_difficulty;
    bool m_isAI;
};
int CompareSortEntries(const CAISortEntry *a, const CAISortEntry *b);   // 0x172780 (cdecl)

// A road segment with the functions for the edges of its lane. Has no members of its own; the class stays because the symbols of
// matched functions name it.
struct CAILaneView : public CRoadSeg
{
    float GetWidth(unsigned short i);  // 0x1748D0 (this=ECX, i=EAX): width of the lane at node i
    unsigned SideFlags(CVec4 *pos, unsigned short node, float thr);   // 0x173E40 (this=EAX, three stack args; ret 0xC)
    bool OutwardLeft(unsigned short i, CVec4 *out);  // 0x174610 (this=ECX, i=EAX, out on the stack; ret 4)
    bool OutwardRight(unsigned short i, CVec4 *out);  // 0x174680 (same shape, the b halves)
};
// 0x178AD0 (ai/aiplanner): node=EDI, out=ESI, three stack args (ret 0xC): a value forwarded to 0x178B80,
// the lane view and the fraction t; the point t of the way across the lane at the node, stored in *out.
void __stdcall AILaneLerp(int unk, CAILaneView *v, unsigned short node, CVec4 *out, float t);
// 0x1744F0 / 0x174580 (ai/ailane): i=EAX, v=ESI, out=EDI, caller-pop. AILaneForward = the way forwards at
// right angles to the line across the road, AILaneBackward = backwards; true when the lane has a width at the node.
bool AILaneForward(CAILaneView *v, unsigned short i, CVec4 *out);     // must keep this parameter order for its caller 0x15F0A0
bool AILaneBackward(unsigned short i, CAILaneView *v, CVec4 *out);

// 0x1785C0 (ai/aiplanner): slot=AL, three stack args (ret 0xC). As GetLaneUseFlags for lane number `slot`.
int __stdcall RoadLaneCheck(CAIPlanner *a, unsigned char slot, unsigned short from, unsigned short to);

// 0x174F70 (ai/aiplanner): seg=ESI, node=EDI, delta=DL; caller-pop; returns the segment reached.
CRoadSeg *RoadAdvanceNode(unsigned short *node, signed char delta, CRoadSeg *seg);

// 0x1756E0 (ai/aiplanner): seg=EDX, idx and ctx on the stack (ret 8), ECX unused; walks the road to the node nearest ctx.
struct CWorldPos;
CRoadSeg * __fastcall WalkDrivableLanesToFindPosition(int unused, CRoadSeg *seg, unsigned short *idx, CWorldPos *ctx);


// 0x173CB0 (ai/ailane, CB3AILane::FindClosestDriveableAILaneSegment): four stack args (cdecl). Finds the road
// segment/node whose lane centre is nearest `pos`: *outSeg = segment (0 = none), *outNode, *outFlag = 0.
// `side` (in the PS2 version's signature too) is never read, so it is not passed, but the caller 0x176290 needs it declared.
void FindClosestDriveableAILaneSegment(CRoadSeg **outSeg, unsigned short *outNode, unsigned char *outFlag, const CVec4 *pos,
                                       signed char side);

// 0x178630 (ai/aiplanner): four stack args (ret 0x10); true when at each of `count` nodes from `node` on, a car could change from
// lane `seg` to lane `target` without crossing a blocked one.
bool __stdcall RoadLinkReaches(CRoadSeg *seg, CRoadSeg *target, unsigned short node, unsigned short count);

#endif
