// Stand-ins for the callees and data of VehicleTrafficResponse (car vs traffic contact), shaped like the game's
// conventions at its call sites.
#include "core/inobject.h"
#include "core/conv.h"
#include "vehicle/carentity.h"
#include "gamemodes/offlinemodes.h"

static void (*volatile g_tFp)();
static volatile int g_tS[8];

extern float g_carTrafficCrashMph;             // 0x003EBE44
extern float g_carTrafficCrashMphRep;          // 0x003EBE48
extern float g_carTrafficImpulseScale;         // 0x003EBE6C
#define g_currentTask IN_OBJECT(g_game, 0x2e1d0, void **)  // 0x004D5370
// 0x0064ACE8 the crash record table: g_crashActionDirector, defined (and escaped) in entitytable.drv.cpp.
void *volatile g_tEscape[] = { &g_currentTask };   // esc284: CrashMph/CrashMphRep/ImpulseScale unescaped (game W0 A0)

// 0x1205E0: this=EAX, impulse=EDI, point on the stack, ret 4: the real body, entitytable.impulse.cpp (w49r; the
// g_tFp stand-in before it took the impulse in ECX: esc356 / w48a).

// 0x10DCA0: contactPair=EDI, crashInfo=ESI, three stack arguments, ret 0xC.
void __stdcall StartCrashOfRaceCar(CB3CrashActionDirector *table, CSlotCar *car, int slot, const CSlotContact *pair, const CRaceResult *info)
{
    int contactPair = (int)pair, crashInfo = (int)info;
    CONV_STACK(table); CONV_STACK(car); CONV_STACK(slot);
    g_tS[4] = (int)table + (int)car + slot;
    g_tFp();
    g_tS[2] = crashInfo;
    g_tS[3] = contactPair;
    g_tFp();
    g_tS[3] += crashInfo;
    g_tS[2] += contactPair;
}
