// The road graph the AI drives by (src/ai/aiplanner.cpp). A road segment (CRoadSeg) lives in a table at 0x0060EA2C,
// inside the world object 0x60EA00; each points at a track, an array of nodes that name the nodes that follow them.
#ifndef AI_AIROAD_H
#define AI_AIROAD_H

#include "core/inobject.h"
#include "core/vec4.h"

// A point of the road with its two ways on. 10 bytes.
struct CRoadNode
{
    short          m_slice;             // +0x00 the slice of the track it lies in (CRaceProgress::slice)
    unsigned char  m_pad02;
    unsigned char  m_flags;           // +0x03 (flags & 7) == 5 blocks
    unsigned char  m_seg[2];            // +0x04 segment reached along link 0/1 (0xFF = none)
    unsigned short m_next[2];           // +0x06 node reached along link 0/1
};

// How far along its segment a node lies. 8 bytes.
struct CRoadDistance
{
    float          m_atEnd;             // +0x00 length of the segment up to the end of this node
    float          m_pad04;
};

// The points and nodes of a road segment, in driving order.
struct CRoadTrack
{
    void          *m_points;            // +0x00 the edges of the road, two point numbers for each node (CAILaneLink)
    const CRoadDistance *m_distances;   // +0x04 one for each node
    CRoadNode     *m_nodes;             // +0x08
    unsigned short m_count;             // +0x0C
    bool           m_loops;             // +0x0E

    // 0x173C60 (ai/aiplanner; this=EDI, from=ECX, count=EDX): true if none of the `count` nodes from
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

    bool      IsAtOrAhead(unsigned short a, unsigned short b); // 0x174A50 (this=EAX, a on the stack, b=ESI; ret 4)
    void      GetRightVector(unsigned short node, CVec4 *out);  // 0x1746F0 (this=ECX, ret 8)
    CRoadSeg *Step(unsigned short *node, int link);         // 0x175360 (this=EAX, node=ECX, link on the stack; ret 4)

    // 0x174740: node=EAX, this and out on the stack (ret 8).
    void GetRoadDirection(unsigned short node, CVec4 *out);
    // 0x175930: this=EDI, node=ESI, pos and a float on the stack (ret 8); returns XMM0.
    float Distance(unsigned short node, CVec4 *pos, float f);
    // 0x175860: this=EDI, node=EAX, pos on the stack (ret 4); returns XMM0.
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
    float     DistanceAlongLink(CVec4 *pos, unsigned short node);       // 0x174AF0 (this=EAX, pos and node on the stack; ret 8; result XMM0)
    int       GetLaneUseFlags(unsigned short from, CAIPlanner *pl, unsigned short to);  // 0x178310 (this=ECX, from=EDX; pl, to on the stack; ret 8)
    // 0x174050 (ai/ailane): node=ECX, this=EDX, ctx on the stack (ret 4); mask of the lane edges the position ctx (a CVec4)
    // is beyond. "Key" here and in WalkLanesToFindPosition is a node of the road.
    // Must stay a member without a calling convention: the callers set up node before this.
    unsigned  OutsideFlags(unsigned short node, CWorldPos *ctx);
    // 0x18E2F0 (vehiclemodel): node=ECX, this=EDX, self/flag/outSeg/outNode on the stack (ret 0x10); the
    // first free node past `node` (link 1 when !flag, link 0 when set). Must stay a member without a calling
    // convention, like OutsideFlags, and node must be an int: as an unsigned short it goes on the stack.
    bool      FindFreeRoadNode(int node, CRacer *self, bool flag, CRoadSeg **outSeg,
                               unsigned short *outNode);
};
#define g_roadSegs IN_OBJECT(g_world, 0x2c, CRoadSeg (*)[])  // 0x0060EA2C

// 0x174FE0 (ai/aiplanner): link=EAX, seg=ECX, node=EDI; returns the segment reached (0 = none).
CRoadSeg *RoadNextOnLink(unsigned short *node, CRoadSeg *seg, int link);

// 0x174BE0 (ai/aiplanner): seg, a, b all on the stack (ret 0xC); result XMM0.
float __stdcall RoadSpanBetween(CRoadSeg *seg, float a, float b);

// 0x173C40 (ai/aiplanner): slot in AL, count in EDX, start on the stack (cdecl).
bool RoadRangeClear(unsigned char slot, unsigned short count, unsigned short start);
// 0x175190 (ai/aiplanner): five stack args, ret 0x14.
void __stdcall RoadStepFind(CRoadSeg *seg, unsigned short node, int link, unsigned char *outSeg, unsigned short *outNode);
void __stdcall RoadFind(CRoadSeg *seg, unsigned short node, int link, unsigned char *outSeg, unsigned short *outNode, bool fwd);   // 0x1752A0 (ai/aiplanner; seg=EAX, node=DX, the rest on the stack, ret 0x10)

#include "core/vec4init.h"
extern CVec4F g_vecUp;                  // 0x0040A8C0 (0, 1, 0, 0) defined in vehicle/contactimpulse.cpp

// Four floats copied as plain dwords (no 16-byte alignment).
struct CVec4Raw { float x, y, z, w; };

// The path state at CAIPlanner+0x10; only what 0x178AA0 reads.
struct CAIPathState
{
    char   m_pad00[0x10];
    CVec4  m_targetPosition;                        // +0x10
    char   m_pad20[0x70 - 0x20];
    CVec4  m_divertedPosition;                        // +0x70
    char   m_pad80[0x151 - 0x80];
    bool   m_diverted;                       // +0x151 selects m_divertedPosition over m_targetPosition

    CVec4Raw GetTargetPosition();            // 0x178AA0 (this=ECX, hidden return slot in EAX)

};



// An entry of the planner's sort (0x172780 is its qsort comparator).
struct CAISortEntry
{
    int  m_index;
    int  m_difficulty;
    bool m_isAI;
};
int CompareSortEntries(const CAISortEntry *a, const CAISortEntry *b);   // 0x172780 (cdecl)

// The two edges of a lane at a node, as indices into the point table.
struct CAILaneLink { unsigned short m_a, m_b; };            // 4 bytes
struct CAILaneLinks { CAILaneLink *m_links; };
// A road segment (CRoadSeg) whose links index the point table g_trackDataTables[4] (a CVec4 array).
struct CAILaneView
{
    unsigned char m_id;                 // +0x00
    char          m_pad01[3];
    CAILaneLinks *m_links;              // +0x04 its track (CRoadTrack), of which only the points are read
    float SegLength(unsigned short i);  // 0x1748D0 (this=ECX, i=EAX): horizontal length of link i
    unsigned SideFlags(CVec4 *pos, unsigned short node, float thr);   // 0x173E40 (this=EAX, three stack args; ret 0xC)
    bool Right0(unsigned short i, CVec4 *out);  // 0x174610 (this=ECX, i=EAX, out on the stack; ret 4)
    bool Right1(unsigned short i, CVec4 *out);  // 0x174680 (same shape, the b halves)
    // 0x178B80 (ai/aiplanner): this=ECX, node=EAX, at=EDX, two stack args (ret 8). Must stay a member.
    void After(unsigned short node, CVec4 *at, int unk, CVec4 *out);
};
// 0x178AD0 (ai/aiplanner): node=EDI, out=ESI, three stack args (ret 0xC): a value forwarded to 0x178B80,
// the lane view and the fraction t; the point t of the way along the link, stored in *out.
void __stdcall AILaneLerp(int unk, CAILaneView *v, unsigned short node, CVec4 *out, float t);
// 0x1744F0 / 0x174580 (ai/aiplanner): i=EAX, v=ESI, out=EDI, caller-pop; true when the link has distinct ends.
bool AILaneRight2(CAILaneView *v, unsigned short i, CVec4 *out);     // must keep this parameter order for its caller 0x15F0A0
bool AILaneRight3(unsigned short i, CAILaneView *v, CVec4 *out);

// 0x1785C0 (ai/aiplanner): slot=AL, three stack args (ret 0xC).
int __stdcall RoadLaneCheck(CAIPlanner *a, unsigned char slot, unsigned short from, unsigned short to);

// 0x174F70 (ai/aiplanner): seg=ESI, node=EDI, delta=DL; caller-pop; returns the segment reached.
CRoadSeg *RoadAdvanceNode(unsigned short *node, signed char delta, CRoadSeg *seg);

// 0x178830 (ai/aiplanner): p=EAX, v=ECX; clears the path state, returns true.
bool CAIPathReset(CAIPathState *p, int v);


// 0x1756E0 (ai/aiplanner): seg=EDX, idx and ctx on the stack (ret 8), ECX unused; walks the road to the node nearest ctx.
struct CWorldPos;
CRoadSeg * __fastcall WalkDrivableLanesToFindPosition(int unused, CRoadSeg *seg, unsigned short *idx, CWorldPos *ctx);


// 0x173CB0 (ai/aiplanner, CB3AILane::FindClosestDriveableAILaneSegment): four stack args (cdecl). Finds the road
// segment/node whose lane centre is nearest `pos`: *outSeg = segment (0 = none), *outNode, *outFlag = 0.
// `side` (in the PS2 version's signature too) is never read, so it is not passed, but the caller 0x176290 needs it declared.
void FindClosestDriveableAILaneSegment(CRoadSeg **outSeg, unsigned short *outNode, unsigned char *outFlag, const CVec4 *pos,
                                       signed char side);

// 0x178630 (ai/aiplanner): four stack args (ret 0x10); true when each of `count` nodes from `node` of `seg` reaches `target`
// by walking link 0, else link 1, along clear lanes.
bool __stdcall RoadLinkReaches(CRoadSeg *seg, CRoadSeg *target, unsigned short node, unsigned short count);

#endif
