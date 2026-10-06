// Stand-ins for 0xE1CA0 (p366_fron): FindVehicleIndex (0x157720), FindTrackIndex (0x158640), GetEventMember (0x158050)
// and the vehicle id table (const data in the game: raw storage keeps the loads).
#include "assets/vehicledb.h"
#include "assets/events.h"
#include "camera/tracktables.h"
#include "common/pin.h"
extern "C" CgsID g_vehicleIdsStorage[32];
CgsID g_vehicleIdsStorage[32] = { 1, 2 };
#pragma comment(linker, "/alternatename:?g_vehicleIds@@3QB_KB=_g_vehicleIdsStorage")
static volatile CgsID g_e1Sink[64];
int FindVehicleIndex(CgsID id)
{
    for (int i = 0; i < (int)g_e1Sink[0]; i++)
        if (g_e1Sink[i] == id)
            return i;
    return -1;
}
PIN_FUNC(FindVehicleIndex);
int FindTrackIndex(CgsID id)
{
    for (int i = 0; i < 8; i++) {
        if (g_e1Sink[8 + i] == id)
            return i;
    }
    return -1;
}
PIN_FUNC(FindTrackIndex);
CgsID GetEventMember(int event, int n)
{
    CgsID entry = g_events[event];
    return (kNumEventGroups > entry) ? g_eventGroups[entry][n] : entry;
}
