// Harness driver for src/traffic/carbody.cpp. Call sites shaped like the originals.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20" /FORCE:UNRESOLVED
// (esc193: the game's inliner thresholds, so TransformPoint 0x13CA0 is called out of line as in 0x125E20/0x126520.)
#include "core/inobject.h"
#include "common/pin.h"
#include "traffic/carview.h"
#include "gamemodes/carparts.h"
#include "audio/trackaudio.h"
#include "traffic/carbody.h"
#include "race/flowrecord.h"
#include "ai/airoad.h"
#include "audio/sound3d.h"
#include "world/eventdata.h"

struct CCarMgr { char pad[0xE7000]; };
volatile int g_sink;
static CVec4 *volatile g_aligned;

#include "core/vec4init.h"
CVec4F g_vecUp(0.0f, 1.0f, 0.0f, 0.0f); // 0x0040A8C0
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20 (standins.cpp)
void *volatile harness_escape[] = { &g_carMgr, &g_trackAudio, g_flowRecords, &g_vecUp, &g_worldTime };

// Round M8: the physics set-up helpers.
struct CVehicle;
#include "vehicle/contactstore.h"
CContactStore g_contactStore;               // 0x005A3AA0
#include "core/vec4init.h"
CVec4F g_carVecZero(0.0f, 0.0f, 0.0f, 0.0f); // 0x004A3830
void *volatile harness_escape_m8[] = { &g_contactStore, g_contactStoreTris, g_contactStoreIds, &g_carVecZero };
int __stdcall ResetPartRecord(CInertiaView *rec);
void SetPartInertia(CInertiaView *rec, const float *box);
float __stdcall PartContactImpulse(CInertiaView *part, const CVec4 *n, const CVec4 *point, const CVec4 *v, float e,
                                   CVec4 *out);
void ConstructVehiclePhysics(CVehicle *car);
bool PrepareVehiclePhysics(CVehicle *car);
static volatile float g_fsink;

// 0x126D40 (the only caller of 0x1220F0) holds CVec4 locals, which limits its callees to two register
// params (R11): v goes on the stack.
static __declspec(noinline) void CallPartContactImpulse(CInertiaView *rec, CVec4 *a, CVec4 *b, CVec4 *c)
{
    CVec4 imp;
    g_fsink = PartContactImpulse(rec, a, b, c, 0.1f, &imp);
    g_aligned = &imp;
}

// ConstructVehiclePhysics has four game sites, all car = ESI, no constants: three in 0x110280's per-car loop
// (lea esi,[edi-0x116A]) and 0x117733 (mov esi,eax). A second driver site (esc156).
static __declspec(noinline) void Reset122500Loop(char *base)
{
    for (int i = 0; i < 5; i++)
        ConstructVehiclePhysics((CVehicle *)(base + i * 0x1A00));
}

extern "C" __declspec(dllexport) void HarnessEntryM8(CVehicle *car, CInertiaView *rec, const float *box, CVec4 *a,
                                                     CVec4 *b, CVec4 *c, CVec4 *out)
{
    ResetPartRecord(rec);                               // 0x122A17: push ebx
    SetPartInertia(rec, box);                           // 0x122A4A: eax = rec, ecx = box
    CallPartContactImpulse(rec, a, b, c);               // 0x126E6B: eax = part, ecx = n
    ConstructVehiclePhysics(car);                                   // 0x1102B9: esi = car
    Reset122500Loop((char *)b);
    PrepareVehiclePhysics(car);                                   // 0x1106DA: esi = car, result ignored
}

// 0x122270 PartIntegrate: caller 0x126864 (rec pushed, dt=XMM2, ret 4). esc465: its only game caller is
// UpdateHingedPart (harness-built below), so no second call site from the driver (LTCG specialises a single-site
// callee: the driver's direct call kept it caller-pop with dt in XMM3).

#include "vehicle/vehiclesim.h"
// 0x126D40 (this=ESI, part on the stack, ret 4); caller 0x122D00's contact loop (src/vehicle/playercarphysics.cpp).
extern "C" __declspec(dllexport) void HarnessEntry126D40(CVehicle *car, int part)
{
    car->CollideHingedPartWithWorld(part);
}

// 0x11A90A (this=ESI, two pointers on the stack, ret 8): binds the car to its definition and damage state (p561).
extern "C" __declspec(dllexport) void HarnessEntry122830(CVehicle *car, char *in)
{
    car->BindModel(in + 0x10, in + 0x90);
}

void UpdateCrashSteering(CVehicle *car);
// 0x123257 (CVehicle::CrashStep): mov esi,edi; call 0x125E20.
extern "C" __declspec(dllexport) void HarnessEntryWheels(CVehicle *car)
{
    UpdateCrashSteering(car);
}

typedef void (CB3VehiclePhysics::*PFN_Arm)(char, int);
typedef void (CB3VehiclePhysics::*PFN_Reset)();
PIN_METHOD(CB3VehiclePhysics, Arm, PFN_Arm);
PIN_METHOD(CB3VehiclePhysics, Reset, PFN_Reset);

extern "C" __declspec(dllexport) void HarnessEntry(CCarView *car, CInertiaView *body, CCarEntity *ent, CVec4 *a, CVec4 *b, CVec4 *c,
                                                   int flags, float f, int part, CB3VehiclePhysics *vt, CInertiaView *inertia,
                                                   CWheelRec *wheel, float fa, float fb, float fc)
{
    CVec4 al; g_aligned = &al;
    CMatrix m0 = MakeMatrix(*a, *b, *c);                // 0x126C33
    g_aligned = &m0.row[0];
    body->AddTorqueAt(*a, *b);                          // 0x126EDA: eax = body, edx = point
    car->FireAirRam(flags, f, 0);                      // 0x10CFE2
    DetachPart(ent, part);                              // 0x12314F: esi = part
    car->ReleasePayload();                                 // 0x1121AF: edi = car
    g_sink = car->IsTouchingHorizontalSurface(flags != 0);              // 0x12335B: esi = car
    g_sink = IsTouchingLevelSurface(car, true, 30.0f);             // 0x105AB1: push 30.0; push 1; push esi
    vt->Arm((char)part, flags);                         // 0x11FD34: ecx = obj
    car->DetachAll(true);                             // 0x11561A: push 1
    car->DetachAll(false);                            // 0x120860
    inertia->Init(fa, fb, fc);                          // 0x122085: eax = this, xmm0/xmm1, c on the stack
    wheel->Reset();                                     // 0x122893: edx = wheel
    vt->Reset();                                        // 0x11FED1: ecx = obj
}

// 0x17D0F0 (the caller of 0x125790) holds CVec4 locals, so the target stays on the stack (R7d).
static __declspec(noinline) void CallEnvChannelApply(bool flag, CB3CrashRamp *ch, CSlotCar *sc, void *target)
{
    CVec4 d; g_aligned = &d;
    if (flag)
        ApplyCrashRamp(true, ch, sc, target);
    else
        ApplyCrashRamp(false, ch, sc, target);
}

// p566: 0x126520 (car, part, dt on the stack, ret 0xC), promoted out of B3_MVP; reached from a vtable in the game.
extern "C" __declspec(dllexport) void HarnessEntryP566(CVehicle *car, int part, float dt)
{
    UpdateHingedPart(car, part, dt);
}
PIN_FUNC(UpdateHingedPart);                  // esc465: vtable-reached, all-stack in the game (ours took car in EAX)

// p422_traffic: 0x125490 (caller 0x10DAC0: eax = car, ecx = q, p and n pushed) and 0x125790 (caller 0x17D1B4).
extern "C" __declspec(dllexport) void HarnessEntryP422(CCarView *car, CVec4 *q, CVec4 *p, CVec4 *n, CB3CrashRamp *ch,
                                                       CSlotCar *sc, void *target, int flag)
{
    car->ApplyRamp(q, p, n);
    CallEnvChannelApply(flag != 0, ch, sc, target);
}
