// Stand-ins for the callees of src/traffic/trafficwreck.cpp that live in other TUs.
#include "core/consts/randomconsts.h"
#include <string.h>
#include "common/pin.h"
#include "core/conv.h"
#include "traffic/carview.h"
#include "vehicle/vehiclesim.h"

static int g_s;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;

static int g_s2, g_s3;
static CVec4 *volatile g_esc;
// 0x1270D0: this=ESI, a=EAX, two stack arguments, ret 8.
void CCarView::HitAtBoxPoint(const CVec3 &a, const CVec3 *dir, float dist)
{
    CONV_STACK(dir); CONV_STACK(dist);
    g_s2 = (int)&a;
    g_clob(1);
    g_s3 = (int)this;
    g_clob(2);
    g_s2 = (int)this;
}

// 0x1253C0: this=ESI, one stack argument, ret 4 (real body is in carbody.cpp).
void CCarView::DetachAll(bool arg)
{
    CONV_STACK(arg);
    g_clob(1);
    g_s3 = (int)this;
    g_clob(2);
    g_s2 = (int)this;
}

// 0x48760 (render/hudboostbar.cpp): this in EAX, result on x87.
#include "core/random.h"
extern inline __declspec(noinline) float CRandom::Float()          // esc186: the real leaf body (was g_clob)
{
    return (float)Int() * krRandomIntToUnit;
}

// 0x115130: stdcall, four stack arguments.
void __stdcall DoCrashBreakerBlast(CCarMgr *mgr, CCarView *car, bool a, bool b)
{
    CONV_STACK(mgr); CONV_STACK(car); CONV_STACK(a); CONV_STACK(b);
    g_clob(1);
}

// 0x104840: car=EDX. esc464: the real COMDAT body comes from vehicle/playercar.h (trafficwreck.cpp includes it
// for CPlayerCar::VelocityAt), so no stand-in here.


// 0xFFC80 (v=EAX, this=ESI).
void CVehicle::SetVelocity(const CVec4 &v)
{
    float x = v.x;
    g_clob(1);
    m_speed = x;
    g_clob(2);
    m_contactKind = (int)this;
}

// 0x125BF0: CB3VehiclePhysics::Reset, this=ECX, caller-pop (real body is in carbody.cpp; NONMATCHING there).
#include "traffic/carbody.h"
void CB3VehiclePhysics::Reset()
{
    g_s3 = (int)this;
}
typedef void (CB3VehiclePhysics::*PFN_Reset1188)();
PIN_METHOD(CB3VehiclePhysics, Reset, PFN_Reset1188);
