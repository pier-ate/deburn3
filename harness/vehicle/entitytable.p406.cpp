// p406_vehi: stand-ins for the callees of 0x111CD0 that no other file in the surfaces harness provides.
#include "core/inobject.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "core/defs.h"
#include "game/b3game.h"
#include "traffic/carview.h"
#include "vehicle/entitycontacts.h"
#include "vehicle/crashdirector.h"
#include "physics/carphyscallees.h"
#include "fx/fxtypes.h"

static int g_p406s;
static int p406Sink(int x) { return g_p406s += x; }
static int (*volatile g_p406clob)(int) = p406Sink;
static volatile int g_p406t;
static int (*volatile g_p406replay)(void *mode);

#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[254])  // 0x00647B70
CB3Game g_game;                            // 0x004A71A0
void *volatile harness_escape_p406[] = { &g_game, g_trafficCarIds };

// 0x17310 (this=EAX, ret AL).
bool CB3Game::IsCrashMode()
{
    CStageBase *cur = current;
    if (!cur)
        return false;
    CB3StageLogic *m = cur->mode;
    if (!m)
        return false;
    if (g_p406replay(m) == 6)
        return true;
    if (g_p406replay(m) == 3)
        return true;
    return false;
}

// 0x10C550 (x=EAX, caller-pop, leaf). An out-of-line copy of an inline helper (COMDAT, esc225): the game's callers
// (0x113960) keep nothing in ECX/EDX across the call, as for a standard clobber set; a plain function lets LTCG
// keep them live.
inline __declspec(noinline) bool CrashKindIsLow(const unsigned char *kind)
{
    return *kind == 2 || *kind == 0 || *kind == 1;
}

// 0x12FA40: damage=EAX, c=ECX, eleven-dword stack tail, ret 0x2C; aligned frame.
static CgsID g_p406id;
void __stdcall ImpactVehicleDeform(SCarDamage *damage, int c, SCarPartFx *block, CCarView *car, SCarDefinition *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool one2)
{
    CONV_STACK(block); CONV_STACK(car); CONV_STACK(def); CONV_STACK(owner); CONV_STACK(two);
    CONV_STACK(one); CONV_STACK(pos); CONV_STACK(dir); CONV_STACK(dist); CONV_STACK(one2);
    g_p406s <<= c;
    g_p406id = (CgsID)damage;
    g_p406clob(0);
}

// (0x1121F0 is the real body since p570; 0x112E70 since p565.)
// 0x10E690: rng=ESI (used after an opaque call), hit on the stack, aligned frame.
void __stdcall HandleCrashingVehicleVehicleCollision(CRandom *rng, CSlotContact *hit)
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
void CBreakerState::ShareContact(char *car, float a, float b, char *other)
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
    c->CollideAndRespond(world);
}
// A call of CrashKindIsLow here, so its out-of-line copy is emitted (an unreferenced inline function is not):
// kind in EAX, as at 0x113960's sites.
extern "C" __declspec(dllexport) void HarnessEntry32(const unsigned char *kind)
{
    g_p406t = CrashKindIsLow(kind);
}
