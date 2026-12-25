// Stand-ins and globals for CB3TrafficSystem::Update 0x1A20F0 (TrafficUpdate_1A20F0 in src/world/trafficmodels.cpp;
// harness-visible since esc43). Conventions from config/symbols.csv / the headers; Update itself is NONMATCHING.
#include "core/inobject.h"
#include "world/trafficnode.h"
#include "world/trafficlight.h"
#include "world/trafficjunction.h"
#include "traffic/trafficcar.h"
#include "vehicle/entitytable.h"
#include "app/racetask.h"
#include "core/matrix.h"
#include "core/conv.h"

static void (*volatile g_upFp)();
static volatile int g_upSink;
static volatile float g_upFSink;
static void (*volatile g_upVec)(CVec4 *);
static void *volatile g_upOther;

#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20
#define g_hudCarCount IN_OBJECT(g_world, 0x12359c, int *)  // 0x00731F9C
#define g_trafficFrozenView IN_OBJECT(g_game, 0x28bf0, CQuatPos *)  // 0x004CFD90
CB3World g_world;                 // 0x0060EA00 (only its address is used)
void *volatile harness_escape_update[] = { &g_worldTime, &g_hudCarCount, &g_trafficFrozenView, g_entitySlots, &g_world };

// 0x19F1C0 CTrafficCar::Advance is real source in src/world/trafficmodels.cpp since esc60 (stand-in removed).

// 0x1A6B40: this=EAX, racers and count on the stack (ret 8).
void CB3TrafficVehicle::Update(CTrafficRacer *racers, int count)
{
    // k3x: aligned like the game's and shaped like its first loops, which gives its convention without a pin. It only READS
    // racers: a stand-in that stores the pointer, or pins it (CONV_STACK, CONV_STACK_ASM), lets `view` escape in 0x1A20F0,
    // whose stores then hold back the vtable load. The second value of `f` keeps `this` in EAX (else ESI).
    unsigned char *f = (unsigned char *)this;
    if (count == 77)
        f = (unsigned char *)g_upOther;
    f[0xC8] = 0xD;
    for (int i = 0; i < count; i++) {
        const char *r = (const char *)&racers[i];
        if (!r[0x68])
            continue;
        CVec4 d;
        d = *(const CVec4 *)(r + 0x50);
        g_upFSink = d.x;
        if (f[0x174] & 2)
            f[0x17B] |= 1 << i;
        else
            f[0x17B] &= ~(1 << i);
    }
    for (int j = 0; j < count; j++) {
        CVec4 d;
        d = *(const CVec4 *)&racers[j];
        g_upVec(&d);
        g_upFSink = d.y;
        f[0x17C + j] = (unsigned char)j;
    }
}

// 0x1A8640: this=EDI (a later local q takes ESI, so `this` arrives directly in EDI: recipe 5).
static int *volatile g_upQ;
void CB3TrafficVehicle::UpdateTrailerPosition()
{
    int a = g_upSink;
    g_upFp();
    g_upSink = a; g_upSink = (int)this;
    g_upFp();
    g_upSink = a + 1; g_upSink = a + 2;
    g_upSink = (int)this;
}

// 0x19B890: this=EDI, flag and now on the stack (ret 8).
void CTrafficJunction::Update(bool flag, float now)
{
    CONV_STACK(flag);
    CONV_STACK(now);
    int a = g_upSink;
    g_upFp();
    g_upSink = a; g_upSink = (int)this;
    g_upFp();
    g_upSink = a + flag; g_upSink = a + 2;
    g_upSink = (int)this;
    g_upFSink = now;
}

// 0x19E6D0: this=ESI, now on the stack (ret 4).
void CTrafficLight::Update(float now)
{
    CONV_STACK(now);
    g_upSink = *(int *)this;
    g_upFp();
    g_upSink = ((int *)this)[1];
    g_upFSink = now;
}

// 0x13E50 (src/app/app_001.cpp): this=EAX, return slot pushed (ret 4).
CMatrix CQuatPos::ToMatrix() const
{
    CMatrix m;
    g_upSink = (int)this;
    g_upFp();
    m.row[0] = rot;
    m.row[1] = pos;
    m.row[2] = rot;
    m.row[3] = pos;
    return m;
}
