// p525_mix: stand-ins and data for the callees of 0x115130 DoCrashBreakerBlast that no other file in the surfaces harness provides.
#include "core/inobject.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "core/defs.h"
#include "core/vec4.h"
#include "traffic/carview.h"
#include "audio/sound3d.h"
#include "vehicle/entitycontacts.h"
#include "vehicle/crashdirector.h"
#include "camera/cartables.h"
#include "vehicle/vehiclesim.h"
#include "physics/cardamage.h"

static int g_p525s;
static int p525Sink(int x) { return g_p525s += x; }
static int (*volatile g_p525clob)(int) = p525Sink;
static volatile int g_p525rt;
static float RtF(float x) { return x + (float)g_p525rt; }
static int RtI(int x) { return x + g_p525rt; }

// Tuning values the game reads from .data (dynamic initialisers so LTCG cannot fold them).
extern float g_blastRangeNarrow;           // 0x003EBE84
extern float g_blastRangeWide;           // 0x003EBE88
extern float g_blastForceNarrow;            // 0x003EBE8C
extern float g_blastForceWide;            // 0x003EBE90
extern int g_blastDirs;                 // 0x003EBE94
extern float g_blastDebrisScale;      // 0x003EBE98
extern float g_blastSpinScale;        // 0x003EBE9C
struct SBlastTune { float force; float range; };
SBlastTune g_blastTable[8];                 // 0x005A8D18
#include "core/vec4init.h"
static volatile float s_kPartAxisX[4]; extern const CVec4F kPartAxisX(s_kPartAxisX[0], s_kPartAxisX[1], s_kPartAxisX[2], s_kPartAxisX[3]);  // 0x0040ADE0
static volatile float s_kPartAxisY[4]; extern const CVec4F kPartAxisY(s_kPartAxisY[0], s_kPartAxisY[1], s_kPartAxisY[2], s_kPartAxisY[3]);  // 0x0040ADF0
float g_breakerRandScale = RtF(2.3283064e-10f);   // 0x0054F46C
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20
void *volatile harness_escape_p525[] = { (void *)&kPartAxisX, (void *)&kPartAxisY, &g_worldTime, &g_breakerRandScale, g_blastTable };

// 0x158A60 FindCarIndex: the real body (src/camera/cartables.cpp). It only reads, so 0x115130 keeps the racer's id over
// it (h16v: the old stand-in stored a global, and the caller then read the id again).
extern const CgsID g_carIds[NUM_CARS] = {
#include "../../src/camera/carids.inc"
};
int FindCarIndex(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}

// 0x127180: this=EAX, caller-pop, aligned frame.
void CCarView::HitAllSides()
{
    ALIGN_NEED();
    g_p525s = (int)this;
    g_p525clob(2);
}

// 0x1253C0: this=ESI, one stack argument, ret 4.
void CCarView::DetachAll(bool arg)
{
    CONV_STACK(arg);
    g_p525clob(3);
    g_p525s = (int)this;
    g_p525clob(4);
    g_p525s += (int)this + arg;
}

// 0x125100: this=ESI, three stack arguments, ret 0xC, aligned frame.
void CSlotCar::FireAirRamWithDirection(int a, float b, void *c)
{
    CONV_STACK(a); CONV_STACK(b);                      // s2x: c is only read, as in the real body; a pinned address made the caller's
    ALIGN_NEED();                                       // vector escape, and two references more change its slot order (link 109, here 159)
    g_p525clob(5);
    g_p525s = (int)this;
    g_p525clob(6);
    g_p525s += (int)this + *(int *)c;
}

// 0x10E610: target=ECX, car=EDX, caller-pop. The real body (src/vehicle/crashdirector.cpp): a leaf that touches only
// EAX, ECX, EDX and XMM0.
void IgniteVehicle(const CPartVec3 *target, CVehicle *car)
{
    SCarDamage *s = car->m_damage;
    int *t = (int *)s->explosionPos;
    t[0] = ((const int *)target)[0];
    t[1] = ((const int *)target)[1];
    t[2] = ((const int *)target)[2];
    float time = g_worldTime;
    s->pending |= 0x18;
    s->explosionTime = time;
    car->m_damage->pointMask |= 0xF0;
    s->pending &= 0xF9;
    if (2 != s->level) {
        s->level = 2;
        s->pending |= 1;
    }
}
