// The road network of the traffic: the road node next to a place on a road, before or after it.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krFadeShare = 0.8f;                                         // no reader found

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "world/roadnet.h"
#include "world/trafficlight.h"

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants511(float r) { return r * krFadeShare; }

// FUNCTION: 0x0019e5b0
// The last road node at or before the path point `pos`, with its link (outPoint) and place (outPos); 0 if there is none.
// Caller 0x1A353E.
CRoadNode *CRoadNetwork::FindLinkAtOrBefore(const CJunction *junction, int pos, int *outPoint, int *outPos)
{
    *outPoint = -1;
    int best = -1;
    int bestPos = -1;
    for (int i = 0; i < junction->numLinks; i++) {
        int point = junction->links[LINK_POINT][i];
        int node = junction->links[LINK_NODE][i];
        int place = g_roadNodes[node].m_links->point[point];
        if (place <= pos && place > bestPos) {
            best = node;
            bestPos = place;
            *outPoint = point;
        }
    }
    *outPos = bestPos;
    if (best < 0)
        return 0;
    return &g_roadNodes[best];
}

// FUNCTION: 0x0019e640
// The first road node after the path point `pos`, as above.
// Callers 0x1A3551, 0x1A35EE, 0x1A6023, 0x1A6920.
CRoadNode *CRoadNetwork::FindLinkAfter(const CJunction *junction, int pos, int *outPoint, int *outPos)
{
    *outPoint = -1;
    int best = -1;
    int bestPos = 16000;
    for (int i = 0; i < junction->numLinks; i++) {
        int point = junction->links[LINK_POINT][i];
        int node = junction->links[LINK_NODE][i];
        int place = g_roadNodes[node].m_links->point[point];
        if (place > pos && place < bestPos) {
            best = node;
            bestPos = place;
            *outPoint = point;
        }
    }
    *outPos = bestPos;
    if (best < 0)
        return 0;
    return &g_roadNodes[best];
}
