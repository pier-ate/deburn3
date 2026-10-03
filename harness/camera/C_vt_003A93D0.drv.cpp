// Harness driver for src/camera/C_vt_003A93D0.cpp.
#include "camera/C_vt_003A93D0.h"
#include "core/conv.h"

static void (*volatile g_fp)();
volatile float g_fsink;
volatile int g_sink;
float g_camSlopeMin = 25.0f;
float g_camSlopeMax = 90.0f;

void __stdcall NormaliseLook(CMatrix *m) { CONV_STACK(m); g_fsink = m->row[0].x; g_fp(); }
float g_solveK = 0.5f;
void Solve(const CVec4 *dir, float f, CVec4 *out, float g)
{
    CONV_STACK(out);
    CONV_STACK(g);
    float a = f * 0.0174532925f;
    float w = dir->w;
    out->x = a;
    out->w = w;
    g_fp();
    out->y = a + g;
}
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

CCamRig g_rig;

extern "C" __declspec(dllexport) void HarnessEntry(CCamRig *r, CCamOut *o, float a, float b)
{
    g_fsink = SlopeAngle(a, b);         // 0x15acb3
    r->UpdateLookPoint();               // 0x15a80a
    r->Export(o);                       // 0x15b571
}
