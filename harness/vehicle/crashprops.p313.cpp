// Stand-ins for 0x10D490 / 0x10E690 (p313_vehi): CVehicle::SetVelocity (0xFFC80), CRaceObj::IsShowingReplay (0x17310)
// is in crashprops.standins.cpp already.
#include "common/pin.h"
#include "core/conv.h"
#include "common/align.h"
#include "vehicle/vehiclesim.h"

static volatile int g_s313;
static int Sink313(int x) { return g_s313 += x; }
static int (*volatile g_clob313)(int) = Sink313;

// 0xFFC80: v=EAX, this=ESI.
void CVehicle::SetVelocity(const CVec4 &v)
{
    g_s313 = (int)&v;
    g_clob313(1);
    g_s313 = (int)this;
    g_clob313(2);
    g_s313 += (int)this;
}
