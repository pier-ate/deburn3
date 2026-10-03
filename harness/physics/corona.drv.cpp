// Harness driver for src/physics/corona.cpp: call sites shaped like the originals.
#include "physics/corona.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
CViewCamera *g_currentView;                 // 0x004D6520
CCoronaFx g_fx;                             // 0x005A9A00
CGraphicsManager g_graphicsManager;         // 0x004D6170
bool g_hudHidden;                           // 0x0073BACA
void *volatile harness_escape[] = {&g_fx, &g_currentView, &g_graphicsManager, &g_hudHidden};
volatile int g_s1, g_s2, g_s3;
typedef void (CCoronaFx::*PFN_1871E0)(SFxCar *);
PFN_1871E0 volatile harness_pin_1871E0 = &CCoronaFx::Func_1871E0;

// 0x17E490: eax = return slot, edx = placement. Same shape as the original (a quaternion's axis).
CVec4 PlacementDirection(const CQuatPos &qp)
{
    CVec4 q = qp.rot * 1.0f;
    CVec4 r;
    r.x = q.w * q.y + q.z * q.x;
    r.y = q.y * q.z - q.w * q.x;
    r.z = 1.0f - q.x * q.x - q.y * q.y;
    r.w = q.w;
    return r;
}

// 0x187C70: this=EDI, p=ESI, b=EBX.
void FxSub187C70(CCoronaFx *fx, void *p, unsigned char b)
{
    g_fp();
    ((volatile unsigned char *)p)[0] = b;
    ((volatile unsigned char *)p)[1] = b;
    fx->m_poolArg = 1;
    g_fp();
    ((volatile unsigned char *)p)[2] = b;
    fx->m_poolArg = 2;
}
// 0x1871E0: this=ECX, car on the stack, ret 4.
void CCoronaFx::Func_1871E0(SFxCar *car)
{
    CONV_STACK(car);
    g_s2 = m_poolArg;
    g_fp();
    g_s2 = (int)car;
}
// 0x3C2A0, 0x3C790: no arguments.
void BeginShapeParticleDraw() { g_s3 = 1; g_fp(); }
void EndShapeParticleDraw() { g_s3 = 2; g_fp(); }
// 0x3C390: pool in EDI, arg on the stack, caller-pop.
void DrawShapePool(CShapeParticlePool *pool, int arg)
{
    CONV_STACK(arg);
    int a = g_s1;
    g_fp();
    g_s3 = (int)pool->vb + arg + a;
    g_fp();
    g_s3 += pool->maxParticles + a;
}
// 0x3B2B0: this on the stack, ret 4.
void CSkidMgr::Render() { CONV_STACK_THIS(); g_s3 = buffer; g_fp(); g_s3 = m_21638; }
// 0x44E70: this=EBX.
void CScrapeMgr::Render()
{
    int a = g_s1, b = g_s2;
    g_fp();
    g_s3 = m_8B14 + a + b;
    g_fp();
    g_s3 += m_8B14 + a + b;
}

extern "C" __declspec(dllexport) void HarnessEntry(SFxTimer *t, SFxCar *car, int view)
{
    ArmTimer(t);                // 0x16847e: mov eax,0x5a9a00 (a record inside g_fx)
    g_fx.ClearLists();          // 0x1ae4a4
    g_fx.ResetAnchor();         // 0x1ae474
    g_fx.Func_17F730(car);      // 0x18df94: push esi; mov eax,0x5a9a00
    g_fx.Render(view);          // 0x1ae4c4: push ebx; mov esi,0x5a9a00
}
