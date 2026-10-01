// Road / traffic network (wave 1, world_013). Nodes are 0x118-byte records at 0x006137E4;
// junctions list the nodes (and the point on each node's spline) that meet there. Names are
// placeholders.
#ifndef WORLD_ROADNET_H
#define WORLD_ROADNET_H

struct CRoadSpline
{
    int  m_00;
    int *pointPos;                      // +0x04 distance of each point along the road
};

struct CRoadNode                        // 0x118 bytes
{
    char         m_pad00[0x40];
    CRoadSpline *spline;                // +0x40
    char         m_pad44[0x118 - 0x44];
};
extern CRoadNode g_roadNodes[];         // 0x006137E4

enum { kMaxJunctionLinks = 24 };
enum { LINK_NODE, LINK_POINT };

struct CJunction
{
    char          m_pad00[6];
    unsigned char links[2][kMaxJunctionLinks];      // +0x06 [LINK_NODE][i], +0x1E [LINK_POINT][i]
    char          m_pad36[0x48 - 0x36];
    unsigned char numLinks;                         // +0x48
};

class CRoadNetwork
{
public:
    // The link with the largest position <= pos (0x19E5B0) / smallest position > pos (0x19E640).
    // `this` is unused: LTCG drops it and keeps the callee pop (ret 0x10).
    CRoadNode *FindLinkAtOrBefore(const CJunction *junction, int pos, int *outPoint, int *outPos);
    CRoadNode *FindLinkAfter(const CJunction *junction, int pos, int *outPoint, int *outPos);
};

#endif
