// Harness driver for src/vehicle/rigidbody.cpp. Call sites shaped like the originals.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20" /FORCE:UNRESOLVED
// (esc27: the game's inliner thresholds. c2 adjusts -inlT/-inlfcsw by whole-program size; the game link is
// T 71 / fcsw 30, a harness gets +15/+10, so 56/20 reproduces the game: TransformDirection 0x31330 out of
// line from 0x1072A0, CVec4 operator*= / Dot / operator* / operator= out of line in 0x106D00)
extern const float g_k3A69C4 = 0.1f;        // 0x003A69C4 (rdataconst.h)
#include "core/inobject.h"
#include "common/pin.h"
#include "vehicle/vtcar.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "game/raceobj.h"               // g_race.crashSetup2P
#include "vehicle/playercar.h"
#include "traffic/carview.h"

extern char g_contactLock;                         // 0x00478A30
CB3Game g_game;

typedef void (CB3CollidingBody::*PFN_v)();
typedef void (CB3CollidingBody::*PFN_ci)(char, int);
typedef void (CB3CollidingBody::*PFN_f)(float);
PIN_METHOD(CB3CollidingBody, UpdateBodyPart, PFN_f);   // virtual slot 0
#include "core/vec4init.h"
CVec4F g_carVecZero(0.0f, 0.0f, 0.0f, 0.0f);      // 0x004A3830
PIN_METHOD(CB3CollidingBody, ResetTarget, PFN_v);
PIN_METHOD(CB3CollidingBody, Arm, PFN_ci);
PIN_METHOD(CB3CollidingBody, Reset, PFN_v);
PIN_METHOD(CB3CollidingBody, SetFlagAndReset, PFN_v);   // virtual slot 3 of 0x3B1108
PIN_METHOD(CB3CollidingBody, CollideLoosePart, PFN_v);   // virtual slot 4: keeps its declared thiscall

bool (*volatile g_cb)(CMeshItem *, CB3CollidingBody *) = CollectSurfaceCallback;
CVec4 g_velOut;
void StopImmediately(CPlayerCar *car);
int g_sepSink;
CVec4 *volatile g_pt, *volatile g_dir;
const CMatrix *volatile g_m1, *volatile g_m2;
CMat3 *volatile g_mat3;
float *volatile g_overlapOut;
volatile float g_f1, g_f2, g_f3;
const CVec4 *volatile g_axis;
const CMatrix *volatile g_boxA, *volatile g_boxB;
void *volatile harness_escape[] = { &g_velOut,  &g_contactLock, &g_worldStreams, &g_session, &g_game.crashSetup2P };

struct CImpulseBody;
struct COrientedBox;
CVec4 DeepestCorner(const COrientedBox *box, const CVec4 *p);
COrientedBox *volatile g_obox;
float __stdcall ContactImpulse(CImpulseBody *car, const CVec4 *n, const CVec4 *point, const CVec4 *vel, float e, CVec4 *out);
extern "C" __declspec(dllexport) void HarnessEntry(CB3CollidingBody *car, const CMatrix *m, int n, CPlayerCar *pc, const CVec4 *p)
{
    // 0x107357: edi = car
    car->CollectSurfaces();
    // 0x106319: eax = [edi+0x204]; mov edx,edi; call
    SetCarMatrix(car, m);
    // virtual slots
    car->ResetTarget();
    car->Arm((char)n, 0);
    car->Reset();
    RemoveRollMomentum(pc);
    ProjectBox(g_boxA, g_axis, g_overlapOut, g_overlapOut + 1);   // 0x107FDx: lo/hi on the stack
    g_velOut = pc->VelocityAt(p);
    StopImmediately(pc);
    g_velOut = DeepestCorner(g_obox, g_pt);   // 0x108BFD (box=ECX, p on the stack)
    g_f1 = ContactImpulse((CImpulseBody *)pc, g_axis, g_pt, g_dir, g_f1, g_pt);   // 0x10771C / 0x10A010
    g_sepSink += IsSeparatingAxis(g_axis, g_boxA, g_boxB, g_overlapOut);   // 0x10869C
    g_sepSink += BodiesTouch(g_boxA, g_m2, 1, g_boxB, g_m1, g_m1, g_pt, g_dir);   // 0x113A5D
    Mat3Transpose(g_mat3);                 // 0x10920B
    ((CVehicle *)pc)->SetInertia(g_f1, g_f2, g_f3);   // 0x109CC8 / 0x1203BA
}

// 0x1068A0: this=ESI (callers 0x110390 / 0x110780: lea esi,[ebp+0xd3380]; loop over 0x40 slots of 0x4E0).
struct CLooseBodyPart;
void ConstructBodyPart(CLooseBodyPart *s);
#include "vehicle/contactstore.h"
const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));         // 0x003F8110
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));         // 0x003F8120
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));         // 0x003F8130
CVec4 g_vecOrigin;                      // 0x004A1F70
void *volatile harness_escape_rumble[] = { &g_contactStore, g_contactStoreTris, g_contactStoreIds };
extern "C" __declspec(dllexport) void HarnessEntry2(char *base)
{
    for (int i = 0; i < 0x40; i++)
        ConstructBodyPart((CLooseBodyPart *)(base + 0xd3380 + i * 0x4e0));
}

// 0x109BB0: this=EAX (callers 0x106CEA, 0x11A199, ...).
extern "C" __declspec(dllexport) void HarnessEntry3(CVehicle *car)
{
    car->SetRealisticMomentsOfInertia();
}

// 0x108240: called from 0x1084E0 (box=ECX, out6=EDX, hidden return slot + in on the stack).
CBoxLimits *volatile g_boxLim;
float *volatile g_out6;
const CVec4 *volatile g_in108240;
CVec4 g_res108240;
extern "C" __declspec(dllexport) void HarnessEntry4()
{
    SnapToBoxFace(g_boxLim, g_out6, &g_res108240, g_in108240);
}

// 0x109270: called from 0x1068A0 / 0x119F40 / 0x11A020 / 0x122500 with the slot pushed.
struct CLooseProp;
bool __stdcall PrepareCollidingBody(CLooseProp *s);
CLooseProp *volatile g_slot109270;
extern "C" __declspec(dllexport) void HarnessEntry5()
{
    g_sepSink += PrepareCollidingBody(g_slot109270);
}

// 0x1069C0 (callers 0x11148F, 0x1115B0 in AddBodyPart): part=EAX, car=ECX, kind pushed, obj=ESI.
struct CCarObject;
struct CMgrObj;
bool __stdcall BindMgrObj(CCarObject *car, int part, char kind, CMgrObj *obj);
extern "C" __declspec(dllexport) void HarnessEntryBind(int part, CCarObject *car, char kind, CMgrObj *obj)
{
    BindMgrObj(car, part, kind, obj);
}

// 0x106F20 (this=EAX; callers 0x12320A, 0x125A9B, 0x125B08).
#define g_crashActionDirector IN_OBJECT(g_world, 0x3c2e8, char (*)[0x10])  // 0x0064ACE8 (the random generator state a, b)
float g_breakerRandScale;               // 0x0054F46C
void *volatile harness_escape_box[] = { g_crashActionDirector, &g_breakerRandScale };
extern "C" __declspec(dllexport) void HarnessEntryBox(CCarView *v)
{
    v->StartLoosePart();
}

// 0x10A490: called from 0x113840 (HandleCarContact): carB=EDI, carA=ESI, five stack arguments, ret 0x14.
struct CB3TrafficVehicle;
float __stdcall ContactImpulseBox(CB3TrafficVehicle *carB, CCarEntity *carA, const CVec4 *point, const CVec4 *vel, const CVec4 *normal, int stamp, CVec4 *force);
CB3TrafficVehicle *volatile g_hitB;
CCarEntity *volatile g_hitA;
volatile int g_hitStamp;
// The game's site (HandleCarContact): point = res, normal = &res->normal (res+0x10), vel and force are locals.
struct CHitRes6 { CVec4 point; CVec4 normal; };
CHitRes6 *volatile g_hitRes6;
extern "C" __declspec(dllexport) void HarnessEntry6()
{
    CHitRes6 *res = g_hitRes6;
    CVec4 vel;
    vel.v = g_dir->v;
    CVec4 force;
    float strength = ContactImpulseBox(g_hitB, g_hitA, &res->point, &vel, &res->normal, g_hitStamp, &force);
    if (strength > 0.0f)
        g_pt->v = force.v;
}

// ---- p337: 0x109560 CVehicle::Integrate(float dt) (this=ECX, dt on the stack, ret 4) ----
CVec4F g_gravity4(0.0f, -20.0f, 0.0f, 0.0f);        // 0x0040A8A0 (networkcarphysics.cpp's)
// 0x003B168C (1.0f, pool): g_k3B168C[] is defined in rigidbody.consts.nogl.cpp.
static volatile int g_orthoSink;
extern int (*volatile g_clob)(int);
// 0xFF270 (this=ESI, used twice after an opaque call; esc564: a CMatrix member).
void CMatrix::Orthonormalise()
{
    CMatrix *m = this;
    g_clob(11);
    g_orthoSink += (int)m;
    ((int *)m)[0] = 1;
    g_clob(12);
    ((int *)m)[1] = 2;
}
CVehicle *volatile g_car109560;
volatile float g_dt109560;
extern "C" __declspec(dllexport) void HarnessEntry40()
{
    ((CVehicleBaseView *)g_car109560)->CVehicleBaseView::Integrate(g_dt109560);
}
// The game calls 0x109560 from five places in three units (0x106D00, 0x11A330, 0x11BE50, ...) with the standard
// thiscall (this=ECX): esc681: it is the base's own virtual slot 0 (CVehicleBaseView), no escape needed.
