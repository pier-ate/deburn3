// The vehicle and track lists (pveh/vlist.bin at 0x004D2000, Tracks/tlist.bin at 0x004D3000;
// loaded by CB3Game::LoadStep 0x15F10). Each is a table of up to 128 base-40 asset IDs (CgsID) with two flags per entry, which
// mean something else in each list. The files have 107 vehicles and 36 tracks.
//
// The path builders and the region query never touch the list itself but must stay members.
#ifndef ASSETS_IDLIST_H
#define ASSETS_IDLIST_H

#include "core/inobject.h"
#include "core/defs.h"                  // CgsID

enum
{
    kIdListMax = 128,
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

// A list of vehicles or tracks.
struct CIdList
{
    int   f000;                         // probably the version of the file: 6 vehicles, 4 tracks; no reader found
    int   count;                        // +0x004
    int   flags[kIdListMax];            // +0x008 vehicles: not 0 = the player can be offered it (whether he has won it is
                                        // g_calculatedData.m_carUnlocked). Tracks: not 0 = it runs from a start to an end, without laps
                                        // (the world's m_pointToPoint); the online menus then fix the number of laps at 1
    int   flags2[kIdListMax];           // +0x208 tracks: not 0 = the cars drive on the right (all of the USA and Europe, none of
                                        // Asia); vehicles: no reader found
    CgsID ids[kIdListMax];              // +0x408; more columns of the file follow (g_vehicleCrashValues is the one at +0xA08)

    // The functions of the vehicle list and the track list (assets/vehiclelist.cpp).
    bool  Contains(CgsID id);                           // 0x001571C0 (this=EAX, ret 8)
    void  GetVehiclePath(char *out, CgsID id);          // 0x00157210 (out=EAX, ret 8)
    int   IndexOf(CgsID id);                            // 0x001572C0 (this=ECX, ret 8), 0 if absent
    CgsID GetNthOfClass(int cls, int n);                // 0x00157440 (all on the stack, ret 0xC)
    int   CountOfClass(int cls);                        // 0x001574A0 (this=EBX, ret 4)
    void  GetTrackPath(char *out, CgsID id);            // 0x001574F0 (out=EAX, ret 8)
    bool  IsFlagged(CgsID id);                          // 0x001575A0 (this=ESI, ret 8), true if absent
    int   Find(CgsID id);                               // 0x001575F0 (this=ECX, ret 8), -1 if absent
    int   GetRegion(CgsID id);                          // 0x00157630 (ret 8)
};

int GetVehicleClass(CgsID id);                          // 0x00157300 (cdecl)

#define g_vehicleList IN_OBJECT(g_game, 0x2ae60, CIdList *)  // 0x004D2000
// The track list 0x004D3000 is the member g_game.trackList (game/b3game.h).

#endif
