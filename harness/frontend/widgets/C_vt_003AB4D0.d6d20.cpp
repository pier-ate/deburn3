// Stand-ins for src/frontend/widgets/C_vt_003AB4D0.cpp 0xD6D20 (p506_fe): IsInRegion (entry=EAX, region on the
// stack, caller-pop), the vehicle database pointer, g_feFade, and the const tables the entry builder reads
// (raw storage keeps the loads).
#include "frontend/C_vt_003AB4D0.h"
#include "frontend/screenmgr.h"
#include "assets/vehicledb.h"
#include "camera/tracktables.h"
#include "common/pin.h"
#include "core/conv.h"

CVehicleDb *g_vehicleDb;                // 0x004D1FE8
CFeFade g_feFade;                       // 0x00557880
void *volatile g_d6d20Esc[] = { &g_vehicleDb, &g_feFade };

static void (*volatile g_d6Clob)();
static volatile int g_d6Sink[4];
// 0x157940: entry in EAX (used first), region on the stack.
char IsInRegion(int entry, int region)
{
    CONV_STACK(region);
    g_d6Sink[0] = entry;
    g_d6Sink[1] = region;
    g_d6Clob();
    return (char)g_d6Sink[2];
}

extern "C" unsigned __int64 g_specialEventsStorage[16];
unsigned __int64 g_specialEventsStorage[16] = { 3, 4 };
#pragma comment(linker, "/alternatename:?g_specialEvents@@3QB_KB=_g_specialEventsStorage")
extern "C" int g_eventTextsStorage[3 * 80];
int g_eventTextsStorage[3 * 80] = { 5, 6 };
#pragma comment(linker, "/alternatename:?g_eventTexts@@3QBUCEventText@@B=_g_eventTextsStorage")
void *volatile g_d6d20EscTables[] = { g_specialEventsStorage, g_eventTextsStorage };
