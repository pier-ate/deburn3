// Stand-ins for CTaskLink::StartRace (0x17450): the entity manager entry points, the tables the
// car-slot loops read and the objects they write.
#include "core/inobject.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "app/racetask.h"
#include "debug/entitymgr.h"
#include "camera/cartables.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "world/worldenv.h"
#include "common/conv.h"
#include "common/leafclob.h"

static void (*volatile g_fp)();
static volatile int g_sinkStart, g_sinkA, g_sinkB, g_sinkC;

#define g_gameData IN_OBJECT(g_world, 0x1265c0, CB3GameData *)  // 0x00734FC0
const CgsID g_carIds[NUM_CARS] = { 0x5B55839B95EB4000ui64, 0x5B55839B96125000ui64 };
const int g_vehicleCategory[ONL_NUM_VEHICLE_CLASSES] = { 1 };

// 0x1AACB0: mgr=EAX, numOpponents=ECX, numB=EDX, numA on the stack, ret 4.
void __stdcall EntityMgr_StartRace(CB3World *mgr, int numB, int numOpponents, int numA)
{
    CONV_STACK(numA);
    g_sinkA = (int)mgr;
    g_sinkB = numOpponents;
    g_sinkC = numB;
    LEAF_CLOBBER();     // esc186: a leaf in the game (was g_fp())
    g_sinkStart = numA;
}

// 0x1AAE30: this and the id on the stack, ret 0xC.
void __stdcall EntityMgr_SetTrack(CB3World *mgr, CgsID track)
{
    CONV_STACK(mgr);
    CONV_STACK(track);
    g_fp();
    g_sinkStart = (int)mgr + (int)track;
}

void *volatile g_startEscape[] = { &g_raceState, &g_gameData };
