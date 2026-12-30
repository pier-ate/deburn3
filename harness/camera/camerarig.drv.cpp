// Harness driver for src/camera/camerarig.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include "camera/camerarig.h"
#include "core/conv.h"
extern const float g_k384208 = 1.5258789e-05f;  // 0x00384208 (rdataconst.h)
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
#include "common/xmmparam.h"
#include "common/align.h"
#include "camera/cameratuning.h"
#include "camera/pathcamera.h"
#include "common/pin.h"
#include "race/flowrecord.h"
#include "core/vec4.h"
#include "assets/progressiondata.h"

static void (*volatile g_fp)();
volatile float g_fsink;
volatile int g_sink;
extern float g_camFovMin;
extern float g_camFovMax;
extern float g_camDeadZoneUpA;  extern float g_camShownWidthA;  extern float g_camDeadZoneSideA;       // 0x3F7110..18
extern float g_camDeadZoneUpB;  extern float g_camShownWidthB;  extern float g_camDeadZoneSideB;       // 0x3F711C..24
extern float g_camFovBlend;                                               // 0x3F7130

void __stdcall InvertRigid(CMatrix *m) { CONV_STACK(m); g_fsink = m->row[0].x; g_fp(); }
void *volatile g_escape;

// 0x162D70: s in EAX, out on the stack (caller-pop); an 8-aligned frame.
void SubjectEye(CCarEntity *s, CVec4 *out)
{
    CONV_STACK(out);
    ALIGN_NEED();
    g_sink = (int)s;
    g_fp();
    out->x = g_fsink; out->y = g_fsink; out->z = g_fsink;
}
extern float g_camDropMax;             // 0x003F7134
extern float g_camDropMaxTour;         // 0x003F7138
// esc372: the matched read-only loop (src/assets/assets_008.cpp) was neutral for 0x15A790 (12); kept this form.
int FindCrashEventIndex(CgsID id) { g_sink = (int)id; g_sink = (int)(id >> 32); g_fp(); return g_sink; }   // 0x157720 (cdecl)

// 0xFF270 CMatrix::Orthonormalise (this=ESI; both uses after opaque calls; esc564: a member).
void CMatrix::Orthonormalise()
{
    CMatrix *m = this;
    g_fp();
    m->row[0].x = 1.0f;
    g_fp();
    m->row[1].y = 1.0f;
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
volatile int g_sink2, g_sink3;
// 0x162EF0: this in ESI (forwarded to Emit), s in EAX; an 8-aligned frame.
void CCamCtl::Select(CCarEntity *s)
{
    ALIGN_NEED();
    g_sink = (int)s;
    g_fp();
    g_sink2 = *(int *)this;
    g_sink3 = ((int *)this)[1];
}
// 0x1633F0: o in EAX, ctx in ESI, hidden return slot on the stack, caller-pop; an 8-aligned frame.
unsigned NearestPointOnRoad(CRacer *o, unsigned arg, CWorldPos *ctx)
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
    CVec4 r;
    r.v = pos->v;
    g_sink <<= stream;
    ALIGN_NEED();
    int a = g_sink2, b = g_sink3, c = g_sink;
    g_fp();
    g_sink2 = a; g_sink3 = b; g_sink = c;
    g_fp();
    g_sink2 = a; g_sink3 = b; g_sink = c;
    return r;
}
extern float g_camDampTime;
CB3BehaviourCluster g_vt;
// The vtable 0x3A93BC is kept alive by an instance (a pointer to a virtual is a thunk); the other slots are stubs.
bool CB3BehaviourAftermath::Prepare(CCamOut *) { g_sink = 12; return true; }
void CB3BehaviourAftermath::Update(CCamOut *, float) { g_sink = 14; }
CB3BehaviourAftermath g_vt93BC;

CCamRig g_rig;

#include "core/vec4init.h"
CVec4F g_camUp(0.0f, 1.0f, 0.0f, 0.0f); // 0x00414AE0
// 0xBFBE0: from in EAX, to in ECX, the return slot and up on the stack (caller-pop); keeps EDX.
static void *volatile g_lookEscape;
CMatrix CamLookAt(const CMatrix *from, const CVec4 *to, const CVec4 *up)
{
    CMatrix m;
    ALIGN_NEED();
    m.row[3].x = from->row[3].x;
    m.row[0].x = to->x;
    g_lookEscape = (void *)up;
    g_fp();
    return m;
}

extern "C" __declspec(dllexport) void HarnessEntry(CCamRig *r, CCamOut *o, float a, float b)
{
    g_fsink = FovToShow(a, b);         // 0x15acb3
    r->PlaceByAngle();               // 0x15a80a
    r->Export(o);                       // 0x15b571
    r->Refresh();
    r->Resume(a);                       // 0x15a01b / 0x159e72
    g_sink = ((CB3BehaviourCluster *)r)->Prepare(o);     // virtual slot 2
    r->Start(g_sink, (CRigOwner *)o, &r->m_offset, g_sink + 1, a, g_sink + 2, g_sink + 3, g_sink != 0);   // 0x16572e
}


// 0x15B170 FlowSnapCopy: dst in EAX, snapshot in ECX.
extern "C" __declspec(dllexport) void HarnessEntryApply(CB3ClusterRig *s, void *dst)
{
    FlowSnapCopy(dst, s);
}

// 0x159E80 FlowShotSetup: ECX = mode, EDX = pos, XMM0 = fov, 13 dwords on the stack (ret 0x34).
struct CB3ChildBody; struct CFlowShotCtl;
void __fastcall FlowShotSetup(int mode, const CVec4 *pos, float fov, CMatrix *out, int six, CB3ChildBody *e,
                              float a, float b, float c, float d, CFlowShotCtl *ctl, CMatrix *look,
                              int x74, int idx, bool one1, bool one2);
extern "C" __declspec(dllexport) void HarnessEntryShot(CCamRig *r, CVec4 *pos, CMatrix *ctl, CMatrix *look, float f)
{
    FlowShotSetup(1, pos, 180.0f, (CMatrix *)r, 6, (CB3ChildBody *)g_flowRecords, 3.5f, 7.0f, 60.0f, 3.0f,
                  (CFlowShotCtl *)ctl, look, g_sink, g_sink2, true, true);
}
