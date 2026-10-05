// Stand-in for CRoadNetwork::FindLinkAtOrBefore (0x19E5B0, world_013, MATCHING there): a copy of the real body, so LTCG picks its convention.
#include "world/roadnet.h"
extern CRoadNode g_roadNodes[];
CRoadNode *CRoadNetwork::FindLinkAtOrBefore(const CJunction *junction, int pos, int *outPoint, int *outPos)
{
    *outPoint = -1;
    int best = -1;
    int bestPos = -1;
    for (int i = 0; i < junction->numLinks; i++) {
        int point = junction->links[LINK_POINT][i];
        int node = junction->links[LINK_NODE][i];
        int p = g_roadNodes[node].m_links->point[point];
        if (p <= pos && p > bestPos) {
            best = node;
            bestPos = p;
            *outPoint = point;
        }
    }
    *outPos = bestPos;
    if (best < 0)
        return 0;
    return &g_roadNodes[best];
}
