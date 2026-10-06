// p406_vehi: stand-ins for the callees of 0x111CD0 that no other file in the surfaces harness provides.
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "core/defs.h"
#include "game/raceobj.h"
#include "traffic/carview.h"
#include "vehicle/surfaces.h"
#include "vehicle/crashprops.h"
#include "physics/carphyscallees.h"
#include "fx/fxtypes.h"

static int g_p406s;
static int p406Sink(int x) { return g_p406s += x; }
static int (*volatile g_p406clob)(int) = p406Sink;
static volatile int g_p406t;
static int (*volatile g_p406replay)(void *mode);

CgsID g_trafficCarIds[254];                 // 0x00647B70
CRaceObj g_race;                            // 0x004A71A0
void *volatile harness_escape_p406[] = { &g_race, g_trafficCarIds };

// 0x17310 (this=EAX, ret AL).
bool CRaceObj::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CGameMode *m = cur->mode;
    if (!m)
        return false;
    if (g_p406replay(m) == 6)
        return true;
    if (g_p406replay(m) == 3)
        return true;
    return false;
}

// 0x10C550 (x=EAX, caller-pop, leaf).
bool CrashKindIsLow(const unsigned char *kind)
{
    return *kind == 2 || *kind == 0 || *kind == 1;
}

// 0x12FA40: damage=EAX, c=ECX, eleven-dword stack tail, ret 0x2C; aligned frame.
static CgsID g_p406id;
void __stdcall SpawnDebrisPiece(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, int one2)
{
    CONV_STACK(block); CONV_STACK(car); CONV_STACK(def); CONV_STACK(owner); CONV_STACK(two);
    CONV_STACK(one); CONV_STACK(pos); CONV_STACK(dir); CONV_STACK(dist); CONV_STACK(one2);
    ALIGN_NEED();
    g_p406s <<= c;
    g_p406id = (CgsID)damage;
    g_p406clob(0);
}

// 0x112E70 / 0x1121F0 (stack arguments, aligned frames).
void __stdcall Func_112E70(void *world, CSlotContact *pair)
{
    CONV_STACK(world);
    CONV_STACK(pair);
    ALIGN_NEED();
    g_p406s += (int)world + (int)pair;
    g_p406clob(0);
}
void __stdcall Func_1121F0(CSlotContact *pair)
{
    CONV_STACK(pair);
    ALIGN_NEED();
    g_p406s += (int)pair;
    g_p406clob(0);
}
// 0x10E690: rng=ESI (used after an opaque call), hit on the stack, aligned frame.
void __stdcall Func_10E690(CRandom *rng, SCrashHit *hit)
{
    CONV_STACK(hit);
    ALIGN_NEED();
    g_p406clob(0);
    g_p406t = ((int *)rng)[0];
    g_p406t = ((int *)rng)[1];
    ((int *)rng)[2] = g_p406s;
    g_p406t = (int)hit;
}
// 0x17DD20: this=EAX, car=ECX, the floats and the other car on the stack, ret 0xC.
void CBreakerState::Func_17DD20(char *car, float a, float b, char *other)
{
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(other);
    g_p406s <<= (int)car;
    g_p406t = (int)this;
    g_p406clob(0);
}
extern "C" __declspec(dllexport) void HarnessEntry31(CSlotContact *c, void *world)
{
    c->Func_111CD0(world);
}
