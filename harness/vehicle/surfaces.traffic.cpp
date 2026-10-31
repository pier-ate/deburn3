// Stand-ins for the callees and data of Func_112E70 (car vs traffic contact), shaped like the game's
// conventions at its call sites.
#include "core/conv.h"
#include "vehicle/carentity.h"
#include "gamemodes/modes007.h"

static void (*volatile g_tFp)();
static volatile int g_tS[8];

float g_carTrafficCrashMph;             // 0x003EBE44
float g_carTrafficCrashMphRep;          // 0x003EBE48
float g_carTrafficImpulseScale;         // 0x003EBE6C
void *g_raceMode4D5370;
// 0x0064ACE8 the crash record table: g_64ACE8, defined (and escaped) in surfaces.drv.cpp.
void *volatile g_tEscape[] = { &g_carTrafficCrashMph, &g_carTrafficCrashMphRep, &g_carTrafficImpulseScale,
                               &g_raceMode4D5370 };

// 0x1205E0: this=EAX, impulse=EDI, point on the stack, ret 4.
void CCarEntity::ApplyImpulseCapped(const CVec4 &impulse, const CVec4 &point)
{
    CONV_STACK(point);
    g_tS[0] = (int)this;
    g_tFp();
    g_tS[1] = (int)&impulse + (int)&point;
}

// 0x10DCA0: zeroB=EDI, zeroA=ESI, three stack arguments, ret 0xC.
void __stdcall Func_10DCA0(void *table, CSlotCar *car, int slot, int zeroB, int zeroA)
{
    CONV_STACK(table); CONV_STACK(car); CONV_STACK(slot);
    g_tS[4] = (int)table + (int)car + slot;
    g_tFp();
    g_tS[2] = zeroA;
    g_tS[3] = zeroB;
    g_tFp();
    g_tS[3] += zeroA;
    g_tS[2] += zeroB;
}
