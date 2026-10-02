// Vehicle data table set-up and vehicle list queries (config/tu_split.csv tu 423,
// 0x157190-0x1572C0).
#include <string.h>
#include "assets/idlist.h"
#include "cg1/cgsid.h"

// Five sub-tables carved out of one vehicle data block (0x157190, called on owner+0x220 at
// 0x12EB61). Placeholder names.
struct CVehicleTables
{
    char *t0;                           // +0x00 -> +0x01C
    char *t1;                           // +0x04 -> +0x0A0
    char *t2;                           // +0x08 -> +0x320
    char *t3;                           // +0x0C -> +0x480
    char *t4;                           // +0x10 -> +0x4F8
    char  data[0x4F8 - 0x14];

    void Init();
};

// FUNCTION: 0x00157190
void CVehicleTables::Init()
{
    t1 = &data[0xA0 - 0x14];
    t0 = &data[0x1C - 0x14];
    t2 = &data[0x320 - 0x14];
    t3 = &data[0x480 - 0x14];
    t4 = &data[0x4F8 - 0x14];
}

// FUNCTION: 0x001571c0
bool CIdList::Contains(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return true;
    }
    return false;
}

// FUNCTION: 0x00157210
// "pveh/" + the class (first four characters) + "/" + the rest of the name.
void CIdList::GetVehiclePath(char *out, CgsID id)
{
    char name[16];
    strcpy(out, "pveh/");
    CgsIDToString(id, name);
    for (int i = 4; i < CGSID_MAX_CHARS; i++) {
        if (name[i] == ' ') {
            name[i] = 0;
            break;
        }
    }
    strncat(out, name, 4);
    strcat(out, "/");
    strcat(out, name + 4);
}
