// Vehicle and track list queries (config/tu_split.csv tu 424, 0x1572C0-0x1575A0).
#include <string.h>
#include "assets/idlist.h"
#include "cg1/cgsid.h"

// FUNCTION: 0x001572c0
int CIdList::IndexOf(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return i;
    }
    return 0;
}

// FUNCTION: 0x00157300
// The vehicle class is the first four characters of the vehicle's ID.
int GetVehicleClass(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    // b3x: 0x157321..0x157425 call 0x244BB1 = _strnicmp (the harness masks it; strncmp is 0x2439B0)
    if (_strnicmp(name, "COMP", 4) == 0)
        return VCLASS_COMP;
    if (_strnicmp(name, "MSCL", 4) == 0)
        return VCLASS_MSCL;
    if (_strnicmp(name, "CUPE", 4) == 0)
        return VCLASS_CUPE;
    if (_strnicmp(name, "SPRT", 4) == 0)
        return VCLASS_SPRT;
    if (_strnicmp(name, "SUPR", 4) == 0)
        return VCLASS_SUPR;
    if (_strnicmp(name, "HSPC", 4) == 0)
        return VCLASS_HSPC;
    if (_strnicmp(name, "HEVY", 4) == 0)
        return VCLASS_HEVY;
    if (_strnicmp(name, "TRAF", 4) == 0)
        return VCLASS_TRAF;
    if (_strnicmp(name, "TSPC", 4) == 0)
        return VCLASS_TSPC;
    return VCLASS_NONE;
}

// FUNCTION: 0x00157440
// The n-th (0-based) vehicle of a class, or 0.
CgsID CIdList::GetNthOfClass(int cls, int n)
{
    for (int i = 0; i < count; i++) {
        CgsID id = ids[i];
        if (GetVehicleClass(id) == cls) {
            if (n == 0)
                return id;
            n--;
        }
    }
    return 0;
}

// FUNCTION: 0x001574a0
int CIdList::CountOfClass(int cls)
{
    int n = 0;
    for (int i = 0; i < count; i++) {
        CgsID id = ids[i];
        if (GetVehicleClass(id) == cls)
            n++;
    }
    return n;
}

// FUNCTION: 0x001574f0
// "tracks/" + region + "/" + track + "_" + variant + "/", from an ID like "US_C1_V1".
void CIdList::GetTrackPath(char *out, CgsID id)
{
    char name[16];
    strcpy(out, "tracks/");
    CgsIDToString(id, name);
    strncat(out, name, 2);
    strcat(out, "/");
    strncat(out, name + 3, 2);
    strcat(out, "_");
    strncat(out, name + 6, 2);
    strcat(out, "/");
}
