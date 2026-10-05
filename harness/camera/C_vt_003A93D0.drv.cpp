// Harness driver for src/camera/C_vt_003A93D0.cpp.
#include "camera/C_vt_003A93D0.h"
#include "core/conv.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include "camera/cameratuning.h"
#include "camera/C_vt_003A93BC.h"
#include "common/pin.h"
#include "race/flowrecord.h"
#include "core/vec4.h"
#include "assets/vehicledb.h"

static void (*volatile g_fp)();
volatile float g_fsink;
volatile int g_sink;
float g_camSlopeMin = 25.0f;
float g_camSlopeMax = 90.0f;

void __stdcall NormaliseLook(CMatrix *m) { CONV_STACK(m); g_fsink = m->row[0].x; g_fp(); }
void *volatile g_escape;

// 0x162D70: s in EAX, out on the stack (caller-pop); an 8-aligned frame.
void SubjectEye(CShotSubject *s, CVec4 *out)
{
    CONV_STACK(out);
    ALIGN_NEED();
    g_sink = (int)s;
    g_fp();
    out->x = g_fsink; out->y = g_fsink; out->z = g_fsink;
}
CgsID g_tourEvent;                      // 0x00463C30
float g_camDropMax = 25.0f;             // 0x003F7134
float g_camDropMaxTour = 45.0f;         // 0x003F7138
int FindVehicleIndex(CgsID id) { g_sink = (int)id; g_sink = (int)(id >> 32); g_fp(); return g_sink; }   // 0x157720 (cdecl)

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


// ---- 0x159D60 Start's callees ----
const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));         // 0x003F8110
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));         // 0x003F8120
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));         // 0x003F8130
CVec4 g_vecOrigin;                                          // 0x004A1F70
CFlowRecord g_flowRecords[3];                               // 0x00737710
volatile int g_sink2, g_sink3;
// 0x162EF0: this in ESI (forwarded to Emit), s in EAX; an 8-aligned frame.
void CCamCtl::Select(CShotSubject *s)
{
    ALIGN_NEED();
    g_sink = (int)s;
    g_fp();
    g_sink2 = *(int *)this;
    g_sink3 = ((int *)this)[1];
}
// 0x1633F0: o in EAX, ctx in ESI, hidden return slot on the stack, caller-pop; an 8-aligned frame.
unsigned KeyUpdate(CKeyObj *o, unsigned arg, CKeyCtx *ctx)
{
    CONV_STACK(arg);
    ALIGN_NEED();
    g_sink = (int)o;
    g_fp();
    g_sink2 = *(int *)ctx;
    g_sink3 = ((int *)ctx)[1];
    return arg;
}
// 0x1630D0: pos in EAX, stream in ECX, hidden return slot on the stack, caller-pop.
CVec4 SnapToGround(const CVec4 *pos, int stream)
{
    ALIGN_NEED();
    g_sink = stream;
    g_fp();
    CVec4 r;
    r.v = pos->v;
    return r;
}
// 0x15A030: this in EDI, one stack arg (ret 4); an 8-aligned frame.
void CCamRig::Resume(int a)
{
    CONV_STACK(a);
    ALIGN_NEED();
    g_sink = a;
    g_fp();
    g_sink2 = *(int *)this;
    g_sink3 = ((int *)this)[1];
}

void C_vt_003A93D0::V01() { g_sink = 1; }
void C_vt_003A93D0::V03() { g_sink = 3; }
// 0x15B320: camera in EAX, dt in XMM5 (caller-pop).
void CamReseed(C_vt_003A93D0 *cam, float dt)
{
    g_sink = (int)cam;
    g_fsink = dt;
    XmmBusy5();
    g_fsink = dt;
    g_fp();
}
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
    r->Refresh();
    g_sink = ((C_vt_003A93D0 *)r)->Fill(o);     // virtual slot 2
    r->Start((CRigOwner *)o, g_sink, &r->m_a0, g_sink + 1, a, g_sink + 2, g_sink + 3, g_sink != 0);   // 0x16572e
}


// 0x15B170 Apply: snapshot in ECX, dst in EAX.
extern "C" __declspec(dllexport) void HarnessEntryApply(CFlowSnapshot *s, void *dst)
{
    s->Apply(dst);
}

// 0x159E80 FlowShotSetup: ECX = mode, EDX = pos, XMM0 = fov, 13 dwords on the stack (ret 0x34).
struct CFlowEntry; struct CFlowShotCtl;
void __fastcall FlowShotSetup(int mode, const CVec4 *pos, float fov, CMatrix *out, int six, CFlowEntry *e,
                              float a, float b, float c, float d, CFlowShotCtl *ctl, CMatrix *look,
                              int x74, int idx, bool one1, bool one2);
extern "C" __declspec(dllexport) void HarnessEntryShot(CCamRig *r, CVec4 *pos, CMatrix *ctl, CMatrix *look, float f)
{
    FlowShotSetup(1, pos, 180.0f, (CMatrix *)r, 6, (CFlowEntry *)g_flowRecords, 3.5f, 7.0f, 60.0f, 3.0f,
                  (CFlowShotCtl *)ctl, look, g_sink, g_sink2, true, true);
}
