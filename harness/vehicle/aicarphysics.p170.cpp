// Stand-ins for the callees of 0x106150 / 0x105FC0 (p170_veh).
#include "core/inobject.h"
#include "common/pin.h"
#include "core/conv.h"
#include "vehicle/entitytable.h"
#include "vehicle/snapshotbuffer.h"
struct CRacerTimerRec { float timeLeft; char pad04[0x3C - 4]; };

static volatile int g_p170;
static void P170Sink() { g_p170++; }
static void (*volatile g_p170fp)() = P170Sink;

// 0x114D10: table and index on the stack, ret 8.
void __stdcall ClearCrashingBodies(CEntityTable *table, int index)
{
    CONV_STACK(table);
    CONV_STACK(index);
    g_p170 = (int)table + index;
    g_p170fp();
}
#define g_racerTimers IN_OBJECT(g_world, 0x3c418, CRacerTimerRec (*)[8])  // 0x0064AE18


// g_carMgr (0x0064B310) holds polymorphic cars: raw storage.
extern "C" char g_carMgrStorage170[0xE6C90];
char g_carMgrStorage170[0xE6C90];
#pragma comment(linker, "/alternatename:?g_carMgr@@3UCCarMgr@@A=_g_carMgrStorage170")
// 0x115FC0 CEntityTable::ResetRacerSlot: index=EAX, table on the stack, ret 4.
void CEntityTable::ResetRacerSlot(int index)
{
    g_p170 = index;
    g_p170fp();
    g_p170 += (int)this;
}
void *volatile harness_escape_p170[] = { g_racerTimers, &g_session, g_carMgrStorage170 };
