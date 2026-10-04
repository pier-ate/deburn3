// Harness driver for src/vehicle/C_vt_003B1108.cpp. Call sites shaped like the originals.
#include "common/pin.h"
#include "vehicle/vtcar.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "vehicle/playercar.h"
#include "traffic/carview.h"

char g_contactLock;                         // 0x00478A30
CWorldStream g_worldStreams[2];             // 0x007397C8
CSnapSession *g_session;                    // 0x004D5370
CRaceSetup g_crashSetup2P;                  // 0x004D4798

typedef void (CVtCar::*PFN_v)();
typedef void (CVtCar::*PFN_ci)(char, int);
PIN_METHOD(CVtCar, ResetTarget, PFN_v);
PIN_METHOD(CVtCar, Arm, PFN_ci);
PIN_METHOD(CVtCar, Reset, PFN_v);

bool (*volatile g_cb)(CMeshItem *, CVtCar *) = CollectSurfaceCallback;
CVec4 g_velOut;
void Func_10A960(CPlayerCar *car);
int g_sepSink;
CVec4 *volatile g_pt, *volatile g_dir;
const CMatrix *volatile g_m1, *volatile g_m2;
CMat3 *volatile g_mat3;
float *volatile g_overlapOut;
volatile float g_f1, g_f2, g_f3;
const CVec4 *volatile g_axis;
const CMatrix *volatile g_boxA, *volatile g_boxB;
void *volatile harness_escape[] = { &g_velOut,  &g_contactLock, &g_worldStreams, &g_session, &g_crashSetup2P };

extern "C" __declspec(dllexport) void HarnessEntry(CVtCar *car, const CMatrix *m, int n, CPlayerCar *pc, const CVec4 *p)
{
    // 0x107357: edi = car
    car->CollectSurfaces();
    // 0x106319: eax = [edi+0x204]; mov edx,edi; call
    SetCarMatrix(m, car);
    // virtual slots
    car->ResetTarget();
    car->Arm((char)n, 0);
    car->Reset();
    Func_106630(pc);
    g_velOut = pc->VelocityAt(p);
    Func_10A960(pc);
    g_sepSink += Func_107FD0(g_axis, g_boxA, g_boxB, g_overlapOut);   // 0x10869C
    g_sepSink += Func_108EF0(g_m1, g_pt, g_dir, g_boxA, g_m2, 1, g_boxB, g_m1);   // 0x113A5D
    Mat3Transpose(g_mat3);                 // 0x10920B
    ((CVehicle *)pc)->Func_109190(g_f1, g_f2, g_f3);   // 0x109CC8 / 0x1203BA
}
