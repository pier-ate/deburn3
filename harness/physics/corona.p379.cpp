// p379_phys stand-ins: 0x3B350 CSkidTrail::AddPoint (trail in EDI, type in EDX, four stack dwords, ret 0x10).
#include "physics/corona.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp379)();
static volatile int g_s379;
static void *volatile g_esc379[2];
static __declspec(noinline) void __fastcall FSink379(int a, int b) { g_s379 = a + b; }
void (__fastcall *volatile g_pinFSink379)(int, int) = &FSink379;
void CSkidTrail::AddPoint(CSkidMgr *mgr, int type, const CVec4 &pos, const CVec4 &normal, const CMatrix *mat)
{
    CONV_STACK(mgr); CONV_STACK_ASM(pos); CONV_STACK_ASM(normal); CONV_STACK(mat);
    FSink379(g_s379, type);
    g_esc379[0] = (void *)&pos;
    g_esc379[1] = (void *)&normal;
    int n = g_s379;
    g_fp379();
    skid = (CSkid *)n;
    time = (float)n;
    g_s379 = n;
}
