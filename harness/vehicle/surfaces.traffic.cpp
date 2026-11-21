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
void *volatile g_tEscape[] = { &g_raceMode4D5370 };   // esc284: CrashMph/CrashMphRep/ImpulseScale unescaped (game W0 A0)

// 0x1205E0: this=EAX, impulse=EDI, point on the stack, ret 4.
void CCarEntity::ApplyImpulseCapped(const CVec4 &impulse, const CVec4 &point)
{
    CONV_STACK(point);
    // esc356 tried: a local across two calls (esc77) gives the game's impulse=EDI, ret 4 (SAME), but
    // 0x1121F0 1632 -> 1686, 0x112E70 400 -> 411. Kept the old body (impulse on the stack).
    // w48a: impulse kept across two calls (esc356's form): ret 4 like the game (before: impulse on the stack, ret 8;
    // 0x1121F0 757 -> 747); impulse still arrives in ECX (the game's EDI needs a second callee-saved long-lived
    // value after it: a local `mark` read before the call did not move it)
    g_tS[0] = (int)this;
    g_tFp();
    g_tS[1] = (int)&impulse;
    g_tFp();
    g_tS[5] = (int)&impulse + (int)&point;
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
