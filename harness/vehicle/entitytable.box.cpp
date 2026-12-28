// Stand-ins for the contact sources BodyBodyResponse calls (the box-box test 0x108EF0 and the hull pair 0x10A9D0),
// shaped like the game's conventions at its call sites, and the crashed-pair tuning it reads.
#include "common/align.h"
#include "core/conv.h"
#include "vehicle/collisionhull.h"
#include "vehicle/vehiclesim.h"

static void (*volatile g_bxFp)();
int g_bxS[8];

// Crashed-pair tuning (.data in the game; non-const, zero-initialised: LTCG must not fold them).
extern float g_crashPairRestitution;           // 0x004A1D98
extern float g_crashPairNormalBlend;           // 0x0041A4C0
extern float g_crashPairCrashDepth;            // 0x003EBE50
extern float g_crashPairCrashDepthRacer;       // 0x003EBE54
extern float g_crashPairTakedownGap;           // 0x003EBE7C

// 0x108EF0 and its SAT test 0x1084E0: the real bodies (entitytable.bind.cpp).

// 0x10ABC0 GenerateContacts: pair=EAX, aligned frame, hit flag in AL.
bool GenerateContacts(CCollisionPair *pair)
{
    ALIGN_NEED();
    g_bxS[4] = (int)pair;
    g_bxFp();
    return g_bxS[5] != 0;
}

// 0x10A9D0 SetupPair: the real body (src/auto/b3_vehicle_vehicle_004.cpp): pair and flag on the stack
// (caller-pop), bodyA=EDX, bodyB=ECX.
bool SetupPair(CCollisionPair *pair, bool flag, CCollisionBody *bodyA, CCollisionBody *bodyB)
{
    CONV_STACK(pair); CONV_STACK(flag);
    CONV_ALIGN16_OBJ();
    pair->touching = 0;
    pair->flag = flag;
    pair->hullA = bodyA->hull;
    pair->matrixA = *bodyA->matrix;
    pair->invMatrixA = bodyA->invMatrix;
    pair->hullB = bodyB->hull;
    pair->matrixB = *bodyB->matrix;
    pair->invMatrixB = bodyB->invMatrix;
    return GenerateContacts(pair);
}
