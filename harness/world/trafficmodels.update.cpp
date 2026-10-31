// Stand-ins and globals for CB3TrafficSystem::Update 0x1A20F0 (TrafficUpdate_1A20F0 in src/world/trafficmodels.cpp;
// harness-visible since esc43). Conventions from config/symbols.csv / the headers; Update itself is NONMATCHING.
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

float g_worldTime;                      // 0x0060EA20
int g_hudCarCount;                      // 0x00731F9C
CQuatPos g_trafficFrozenView;           // 0x004CFD90
CEntitySlot g_entitySlots[8];           // 0x0064B380
CB3World g_world;                 // 0x0060EA00 (only its address is used)
void *volatile harness_escape_update[] = { &g_worldTime, &g_hudCarCount, &g_trafficFrozenView, g_entitySlots, &g_world };

// 0x19F1C0 CTrafficCar::Advance is real source in src/world/trafficmodels.cpp since esc60 (stand-in removed).

// 0x1A6B40: this=EAX, racers and count on the stack (ret 8).
void CB3TrafficVehicle::Update(CTrafficRacer *racers, int count)
{
    CONV_STACK(racers);
    CONV_STACK(count);
    g_upSink = (int)this;
    g_upFp();
    g_upSink = (int)racers + count;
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
