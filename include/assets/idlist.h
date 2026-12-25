// The vehicle and track lists (pveh/vlist.bin at 0x004D2000, Tracks/tlist.bin at 0x004D3000;
// loaded by 0x15F10, subsystems.md section 7). Each is a table of up to 256 base-40 asset IDs
// (CgsID) with one flag word per entry. Field names are placeholders.
//
// The path builders and the region query never touch the list itself: they are members whose
// `this` LTCG dropped (they keep the member's callee-pop `ret 8`).
#ifndef ASSETS_IDLIST_H
#define ASSETS_IDLIST_H

#include "core/inobject.h"
#include "core/defs.h"                  // CgsID

enum
{
    kIdListMax = 256,
};

// Vehicle classes, from the first four characters of a vehicle ID (0x157300).
enum EVehicleClass
{
    VCLASS_COMP, VCLASS_MSCL, VCLASS_CUPE, VCLASS_SPRT, VCLASS_SUPR,
    VCLASS_HSPC, VCLASS_HEVY, VCLASS_TRAF, VCLASS_TSPC, VCLASS_NONE,
};

// Track region, from the first character of a track ID (0x157630).
enum ETrackRegion
{
    REGION_US, REGION_EU, REGION_AS, REGION_NONE,
};

struct CIdList
{
    int   f000;
    int   count;                        // +0x004
    int   enabled[kIdListMax];          // +0x008 nonzero = available (unlocked?)
    CgsID ids[kIdListMax];              // +0x408

    // assets_006
    bool  Contains(CgsID id);                           // 0x001571C0 (this=EAX, ret 8)
    void  GetVehiclePath(char *out, CgsID id);          // 0x00157210 (out=EAX, ret 8)
    // vehiclelist
    int   IndexOf(CgsID id);                            // 0x001572C0 (this=ECX, ret 8), 0 if absent
    CgsID GetNthOfClass(int cls, int n);                // 0x00157440 (all on the stack, ret 0xC)
    int   CountOfClass(int cls);                        // 0x001574A0 (this=EBX, ret 4)
    void  GetTrackPath(char *out, CgsID id);            // 0x001574F0 (out=EAX, ret 8)
    // assets_007
    bool  IsEnabled(CgsID id);                          // 0x001575A0 (this=ESI, ret 8)
    int   Find(CgsID id);                               // 0x001575F0 (this=ECX, ret 8), -1 if absent
    int   GetRegion(CgsID id);                          // 0x00157630 (ret 8)
};

int GetVehicleClass(CgsID id);                          // 0x00157300 (cdecl)

#define g_vehicleList IN_OBJECT(g_game, 0x2ae60, CIdList *)  // 0x004D2000
// The track list 0x004D3000 is the member g_game.trackList (game/raceobj.h, esc131).

#endif
