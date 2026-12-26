// world_r511. Part of world_013.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/oldnames.h"
#include "world/roadnet.h"
#include "world/trafficlight.h"

// The file's own constants, in the game's order (row 511 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants511(float r) { return r * krFadeShare; }

// FUNCTION: 0x0019e5b0
// Caller 0x1A353E.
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

// FUNCTION: 0x0019e640
// Callers 0x1A3551, 0x1A35EE, 0x1A6023, 0x1A6920.
CRoadNode *CRoadNetwork::FindLinkAfter(const CJunction *junction, int pos, int *outPoint, int *outPos)
{
    *outPoint = -1;
    int best = -1;
    int bestPos = 16000;
    for (int i = 0; i < junction->numLinks; i++) {
        int point = junction->links[LINK_POINT][i];
        int node = junction->links[LINK_NODE][i];
        int p = g_roadNodes[node].m_links->point[point];
        if (p > pos && p < bestPos) {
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
