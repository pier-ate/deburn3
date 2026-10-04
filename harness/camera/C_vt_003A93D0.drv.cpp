// Harness driver for src/camera/C_vt_003A93D0.cpp.
#include "camera/C_vt_003A93D0.h"
#include "core/conv.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include "camera/cameratuning.h"
#include "camera/C_vt_003A93BC.h"
#include "common/pin.h"
#include "race/flowrecord.h"

static void (*volatile g_fp)();
volatile float g_fsink;
volatile int g_sink;
float g_camSlopeMin = 25.0f;
float g_camSlopeMax = 90.0f;

void __stdcall NormaliseLook(CMatrix *m) { CONV_STACK(m); g_fsink = m->row[0].x; g_fp(); }
void *volatile g_escape;

// 0x15A790: this in EDI, an aligned frame.
void CCamRig::Refresh()
{
    CVec4 v;
    int a = g_sink;
    int b = 0;
    v.x = m_80.x;
    g_escape = &v;
    g_fp();
    g_sink = a; g_sink = a + 1; g_sink = a + 2; g_sink = a - 1;
    m_80.y = v.x;
    m_90.x = v.y;
}

// 0x15A970: this in EDI, the float on the stack (ret 4), an aligned frame.
void CCamRig::Prepare(float f)
{
    CONV_STACK(f);
    CVec4 v;
    int a = g_sink;
    int b = 0;
    v.x = f;
    g_escape = &v;
    g_fp();
    g_sink = a; g_sink = a + 1; g_sink = a + 2; g_sink = a - 1;
    m_80.y = v.x;
    m_90.x = v.y;
}

// 0x162A30 Place: p in ESI, the other three on the stack (caller-pop); the result in AL; an 8-aligned frame.
bool Place(CCamPath *p, int a, float s, int b)
{
    CONV_STACK(a); CONV_STACK(s); CONV_STACK(b);
    ALIGN_NEED();
    g_sink = a + b;
    g_fsink = s;
    g_fp();
    g_sink = *(int *)p;
    g_fsink = p->m_pose.pos.x;
    g_sink = ((int *)p)[1];
    return g_sink != 0;
}

void C_vt_003A93D0::V01() { g_sink = 1; }
void C_vt_003A93D0::V03() { g_sink = 3; }
void C_vt_003A93D0::V04() { g_sink = 4; }
C_vt_003A93D0 g_vt;
// The vtable 0x3A93BC is kept alive by an instance (a pointer to a virtual is a thunk); the other slots are stubs.
void C_vt_003A93BC::V00() { g_sink = 10; }
void C_vt_003A93BC::V01() { g_sink = 11; }
void C_vt_003A93BC::V02() { g_sink = 12; }
void C_vt_003A93BC::Update(CCamOut *, float) { g_sink = 14; }
C_vt_003A93BC g_vt93BC;

CCamRig g_rig;

extern "C" __declspec(dllexport) void HarnessEntry(CCamRig *r, CCamOut *o, float a, float b)
{
    g_fsink = SlopeAngle(a, b);         // 0x15acb3
    r->UpdateLookPoint();               // 0x15a80a
    r->Export(o);                       // 0x15b571
    g_sink = ((C_vt_003A93D0 *)r)->Fill(o);     // virtual slot 2
}


// 0x15B170 Apply: snapshot in ECX, dst in EAX.
extern "C" __declspec(dllexport) void HarnessEntryApply(CFlowSnapshot *s, void *dst)
{
    s->Apply(dst);
}
