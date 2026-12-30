// Stand-ins for 0x10D490 / 0x10E690 (p313_vehi): CVehicle::SetVelocity (0xFFC80), CB3Game::IsCrashMode (0x17310)
// is in crashdirector.standins.cpp already.
#include "common/pin.h"
#include "core/conv.h"
#include "common/align.h"
#include "vehicle/vehiclesim.h"

static volatile int g_s313;
static int Sink313(int x) { return g_s313 += x; }
static int (*volatile g_clob313)(int) = Sink313;

// 0xFFC80: v=EAX, this=ESI.
// esc691: the REAL body (src/net/networkplayer.cpp, a call-free leaf) under CP_SETVEL_REAL; the stand-in stored
// &v into a sink and called opaque code (UpdateCrashingTraffic passes the address of a local; ptrescape g=R o=K).
#define CP_SETVEL_REAL
#ifdef CP_SETVEL_REAL
void CVehicle::SetVelocity(const CVec4 &v)
{
    char *raw = (char *)this;
    float *vel = (float *)(raw + 0xB0);
    vel[0] = v.x;
    vel[1] = v.y;
    vel[2] = v.z;
    float lenSq = v.Dot(v);
    if (lenSq < 2.3283064e-10f) {
        m_speed = 0.0f;
        *(CVec4 *)(raw + 0xC0) = *(CVec4 *)((char *)m_matrix + 0x20);
        return;
    }
    CVec4 *dir = (CVec4 *)(raw + 0xC0);
    *dir = v;
    m_speed = dir->NormaliseLength();
}
#else
void CVehicle::SetVelocity(const CVec4 &v)
{
    g_s313 = (int)&v;
    g_clob313(1);
    g_s313 = (int)this;
    g_clob313(2);
    g_s313 += (int)this;
}
#endif
