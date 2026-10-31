// Stand-ins for the contact sources Func_113960 calls (the box-box test 0x108EF0 and the hull pair 0x10A9D0),
// shaped like the game's conventions at its call sites, and the crashed-pair tuning it reads.
#include "common/align.h"
#include "core/conv.h"
#include "vehicle/collisionhull.h"
#include "vehicle/vehiclesim.h"

static void (*volatile g_bxFp)();
int g_bxS[8];

// Crashed-pair tuning (.data in the game; non-const, zero-initialised: LTCG must not fold them).
float g_crashPairRestitution;           // 0x004A1D98
float g_crashPairNormalBlend;           // 0x0041A4C0
float g_crashPairCrashDepth;            // 0x003EBE50
float g_crashPairCrashDepthRacer;       // 0x003EBE54
float g_crashPairTakedownGap;           // 0x003EBE7C

// 0x108EF0: the real body (src/auto/b3_vehicle_C_vt_003B1108.cpp), so LTCG gives it the game's convention
// (a=EAX, pt=ESI, dir=EDI, b, m, c, p4 and s1 on the stack, caller-pop). Its SAT test 0x1084E0 is the
// stand-in in surfaces.drv.cpp.
bool Func_1084E0(const CMatrix *a, const void *b, int c, const void *s1, CVec4 *pt, CVec4 *dir);
static __forceinline bool BoxSatTest(const CMatrix *a, const void *b, int c, const void *s1, CVec4 *pt, CVec4 *dir)
{
    return Func_1084E0(a, b, c, s1, pt, dir);
}
#pragma inline_depth(1)
#define BoxAddrOf(e) (&(const CVec4 &)(e))
bool Func_108EF0(const CMatrix *a, CVec4 *pt, CVec4 *dir, const void *b, const CMatrix *m, int c, const CMatrix *p4, const void *s1)
{
    const CMatrix &t = *m * *a;
    CMatrix prod;
    ((__m128 *)&prod)[0] = ((const __m128 *)&t)[0];
    ((__m128 *)&prod)[1] = ((const __m128 *)&t)[1];
    ((__m128 *)&prod)[2] = ((const __m128 *)&t)[2];
    ((__m128 *)&prod)[3] = ((const __m128 *)&t)[3];
    bool hit = BoxSatTest(&prod, b, c, s1, pt, dir);
    if (pt) {
        *(__m128 *)pt = *(const __m128 *)BoxAddrOf(TransformPoint(*p4, *pt));
    }
    if (dir) {
        *(__m128 *)dir = *(const __m128 *)BoxAddrOf(TransformDirection(*p4, *dir));
    }
    return hit;
}
#pragma inline_depth()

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
    pair->f1E4 = 0;
    pair->flag = flag;
    pair->hullA = bodyA->hull;
    pair->matrixA = *bodyA->matrix;
    pair->prevMatrixA = bodyA->prevMatrix;
    pair->hullB = bodyB->hull;
    pair->matrixB = *bodyB->matrix;
    pair->prevMatrixB = bodyB->prevMatrix;
    return GenerateContacts(pair);
}
