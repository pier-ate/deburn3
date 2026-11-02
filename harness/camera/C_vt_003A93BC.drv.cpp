// Harness driver for src/camera/C_vt_003A93BC.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include "camera/C_vt_003A93BC.h"
#include "common/align.h"
#include "common/xmmparam.h"
#include "core/conv.h"

static void (*volatile g_fp)();
volatile int g_sink, g_sink2;
volatile float g_fsink, g_fsink2;
void *volatile g_escape;
float g_camScanSpeed0 = 30.0f;
float g_camScanSpeedMid = 12.0f;
float g_camScanSpeedHigh = 7.5f;
CVec4 g_camUp;
int g_replayCameraBase;

void C_vt_003A93BC::V00() { g_sink = 0; }
void C_vt_003A93BC::V01() { g_sink = 1; }
void C_vt_003A93BC::V03(int) { g_sink = 3; }

// 0x1637C0: path in EAX, point in EDX (caller-pop).
void AddPoint(CCamPathObj *path, const CVec4 *p)
{
    // The shift needs CL before p is read, so p can't be homed in ECX (the game passes it in EDX).
    g_fsink2 = p->x;
    g_sink <<= g_sink2;
    g_fsink = path->m_960 + p->y;
    path->m_964 = (int)g_fsink2;
}

// 0x163870: path in EAX.
void CCamPathObj::BuildTangents()
{
    g_fsink = m_960;
    g_fp();
}

// 0x165140: path in EDX, rec/lo/hi on the stack (ret 0xC).
struct CFlowPathV; struct CFlowRecordV;
void __fastcall FlowProjectCars(int, CFlowPathV *path, CFlowRecordV *rec, float *lo, float *hi)
{
    CONV_STACK(rec);
    CONV_STACK(lo);
    CONV_STACK(hi);
    g_fsink = ((CCamPathObj *)path)->m_960;
    *lo = g_fsink;
    *hi = g_fsink2;
    g_sink = *(volatile int *)rec;
    g_fp();
}
// esc362: pinning it (a real __fastcall, path=EDX as in the game) cost 0x159750 181 -> 184: left unpinned.

// 0xBFB50: dir=EAX, up=ECX, return slot in EBX.
CMatrix LookBasis(const CVec4 &dir, const CVec4 &up)
{
    CMatrix m;
    ALIGN_NEED();
    m.row[0].x = dir.x;
    m.row[1].x = up.x;
    g_fp();
    return m;
}

// Clobbers EAX, ECX and EDX (the real FlowScanEntries calls BreakerAddHit).
static __declspec(noinline) void IntBusy() { g_sink = (g_sink / g_sink2) << g_sink2; }

// 0x1653A0: rec in EDI, t0 in XMM0, dt in XMM1, the count in EAX.
int FlowScanEntries(CFlowRecord *rec, float t0, float dt)
{
    g_fsink = t0 + dt;
    int k = g_sink;
    XmmBusy1();
    g_fsink2 = dt;
    XmmBusy7();
    IntBusy();
    g_sink = *(volatile int *)rec;
    g_sink = k;
    g_sink2 = *((volatile int *)rec + 1) + k;
    g_sink2 = k + 1;
    return g_sink;
}

// Uses all eight XMM registers (the real PosAt's spline maths does; the caller spills around it).
__m128 g_xmmBusy[8];
static __declspec(noinline) void XmmBusy7Hi()
{
    __m128 a = g_xmmBusy[0], b = g_xmmBusy[1], c = g_xmmBusy[2], d = g_xmmBusy[3];
    __m128 e = g_xmmBusy[4], f = g_xmmBusy[5], g = g_xmmBusy[6], h = g_xmmBusy[7];
    g_xmmBusy[0] = _mm_mul_ps(_mm_add_ps(_mm_mul_ps(a, b), _mm_mul_ps(c, d)),
                              _mm_add_ps(_mm_mul_ps(e, f), _mm_mul_ps(g, h)));
    g_xmmBusy[1] = _mm_sub_ps(_mm_add_ps(a, c), _mm_add_ps(e, g));
    g_xmmBusy[2] = _mm_sub_ps(_mm_add_ps(b, d), _mm_add_ps(f, h));
}

// 0x163C90: this in EDX, the return slot in EAX, t on the stack (ret 4); an 8-aligned frame.
CVec4 CCamPathObj::PosAt(float t)
{
    CONV_STACK(t);
    CVec4 r;
    ALIGN_NEED();
    for (int i = g_sink2; i; i--)       // the key walk: the counter takes ECX, this EDX
        g_fsink = m_960 * t;
    r.x = g_fsink;
    XmmBusy7Hi();
    r.y = (float)g_sink;
    return r;
}

// 0xBFBE0: from in EAX, to in ECX, the return slot and up on the stack (caller-pop); keeps EDX.
CMatrix CamLookAt(const CMatrix *from, const CVec4 *to, const CVec4 *up)
{
    CMatrix m;
    ALIGN_NEED();
    m.row[3].x = from->row[3].x;
    m.row[0].x = to->x;
    g_escape = (void *)up;
    g_fp();
    return m;
}

C_vt_003A93BC g_cam;

extern "C" __declspec(dllexport) void HarnessEntry(C_vt_003A93BC *c, CCamOut *o, float dt)
{
    c->Update(o, dt);
    g_sink = c->V02(o);
}
