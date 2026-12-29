// Stand-ins for the callees of 0x10F370 (p255_veh) that live in other TUs.
#include "core/inobject.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "vehicle/playercar.h"
#include "audio/sound3d.h"

struct CEntityTable;
struct CRacerTimer { float timeLeft; char pad04[0x3C - 0x04]; };
static volatile int g_s0;
static void S0Sink() { g_s0++; }
static void (*volatile g_s0fp)() = S0Sink;

// 0x114D10: table and index on the stack, ret 8.
void __stdcall ClearCrashingBodies(CEntityTable *table, int index)
{
    CONV_STACK(table);
    CONV_STACK(index);
    g_s0 = (int)table + index;
    g_s0fp();
}
#define g_racerTimers IN_OBJECT(g_world, 0x3c418, CRacerTimer (*)[8])  // 0x0064AE18
#define g_crashActionDirector IN_OBJECT(g_world, 0x3c2e8, char (*)[0x100])  // 0x0064ACE8
// g_carMgr (0x0064B310) holds polymorphic cars: raw storage.
extern "C" char g_carMgrStorage0[0xE6C90];
char g_carMgrStorage0[0xE6C90];
#pragma comment(linker, "/alternatename:?g_carMgr@@3UCCarMgr@@A=_g_carMgrStorage0")
void *volatile harness_escape_slot0[] = { g_racerTimers, g_crashActionDirector, g_carMgrStorage0 };

// 0x10DD20 (this=EBX, crashInfo=EAX, slot=ECX, table and contactPair on the stack, ret 8): esc15 recipe.
static int g_rdArr[8];
static volatile int g_rdN;
static int g_sk1, g_sk2;
void CSlotCar::StartRaceCarCrashing(CB3CrashActionDirector *table, const CSlotContact *pair, int slot, const CRaceResult *info)
{
    CONV_STACK(table); CONV_STACK(pair);
    int contactPair = (int)pair, crashInfo = (int)info;
    g_sk1 = crashInfo;
    g_sk2 = slot;
    g_s0fp();
    g_sk1 = *(int *)this;
    int *p = g_rdArr;
    for (int n = g_rdN; n; n--, p++) { g_s0fp(); *p = n; }
    g_sk1 = ((int *)this)[1] + contactPair;
    g_sk2 = ((int *)this)[2] + (int)table;
}

// 0x11F890: a, b on the stack, this=EDI, ret 8, aligned frame.
static int g_s1;
bool CVehicle::ResetOnTrack(bool a, int b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    int t = g_s1;
    g_s0fp();
    ((int *)this)[0] = t;
    ((int *)this)[1] = t + 1;
    g_s1 = a + b + t;
    g_s1 = t;
    return t != 0;
}

// 0x1204C0: this=EAX, t=XMM0, aligned frame.
static float g_t1204;
void CVehicle::SetForwardSpeed(float t)
{
    ALIGN_NEED();
    g_s1 = (int)this;
    g_t1204 = t;
    g_s0fp();                           // the game's 0x1204C0 calls out (0xFFC80): not a leaf (esc189)
}

// 0x11FC10: this=EAX.
void CVehicle::Refresh()
{
    g_s1 = (int)this;
    g_s0fp();
}

// 0x11BE50: this=ECX, one stack argument, ret 4.
void CCarSlot9Base::StepPhysics(int arg)
{
    CONV_STACK(arg);
    g_s1 <<= (int)this;
    g_s0fp();
    g_s1 += arg;
}
