// Track list queries (config/tu_split.csv tu 425, 0x1575A0-0x157680).
#include "assets/idlist.h"
#include "cg1/cgsid.h"

// FUNCTION: 0x001575a0
// IDs that are not in the list count as enabled.
bool CIdList::IsEnabled(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return enabled[i] != 0;
    }
    return true;
}

// FUNCTION: 0x001575f0
int CIdList::Find(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return i;
    }
    return -1;
}

// FUNCTION: 0x00157630
// The region is the first letter of a track ID: "AS...", "EU...", "US...".
int CIdList::GetRegion(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    switch (name[0]) {
    case 'A':
        return REGION_AS;
    case 'E':
        return REGION_EU;
    case 'U':
        return REGION_US;
    }
    return REGION_NONE;
}
