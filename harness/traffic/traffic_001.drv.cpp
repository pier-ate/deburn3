// Harness driver for src/traffic/traffic_001.cpp. Call sites shaped like the originals.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "common/pin.h"
#include "traffic/carview.h"
#include "traffic/c_vt_003b1188.h"

struct CCarMgr { char pad[0xE7000]; };
CCarMgr g_carMgr;                       // 0x0064B310
volatile int g_sink;
static CVec4 *volatile g_aligned;

float g_frameTime;                      // 0x0060EA1C
float g_breakerRandScale = 1.0f / 4294967296.0f;     // 0x0054F46C
float g_engineIdleTune[2] = { 16.0f, 0.1f };         // 0x0041A4F8
volatile float g_fsink;

// esc459: g_frameTime escapes (written by the main loop): Step 0x121560 reloads it after each member store.
float g_towBreakDistSq;                 // 0x005A8094 (esc464: PoolCarUpdate's tow link; tuning, .data)
void *volatile harness_escape[] = { &g_carMgr, &g_frameTime, &g_towBreakDistSq };

typedef void (CCarView::*PFN_120800)(int);
PIN_METHOD(CCarView, Func_120800, PFN_120800);

// The vtable 0x3B11EC is kept alive by an instance; slots 0 and 2 are stubs.
void C_vt_003B11EC::V00() { g_sink = 100; }
void C_vt_003B11EC::V02() { g_sink = 102; }
C_vt_003B11EC g_vt11EC;

// The engine step is reached from unaligned callers (0x11BE50, 0x11ECF0): no aligned frame in HarnessEntry (R7d).
static __declspec(noinline) void CallStep(CCarView *car, CCarView *other, int arg, float rpm)
{
    g_fsink = ((CGearbox *)((char *)car + 0x1448))->Step(rpm, other->m_speed, arg & 4, arg == 0);   // 0x11F3D2: this=ESI, boost=EDI
}

static __declspec(noinline) void AlignedPart(CCarView *car, CCarView *other, int arg, float rpm);

void __fastcall PoolCarUpdate(CCarView *self, int, float dt);      // 0x120F30 (slot 0 of C_vt_003B11EC; p561)
// esc464: a vtable slot in the game, so its address is taken and the declared convention (ECX) holds; with the
// tow link drafted (aligned frame) the unpinned copy took this in EAX.
PIN_FUNC(PoolCarUpdate);

extern "C" __declspec(dllexport) void HarnessEntry(CCarView *car, CCarView *other, int arg, float rpm)
{
    PoolCarUpdate(car, 0, rpm);
    CallStep(car, other, arg, rpm);
    AlignedPart(car, other, arg, rpm);
}

static __declspec(noinline) void AlignedPart(CCarView *car, CCarView *other, int arg, float rpm)
{
    CVec4 al; g_aligned = &al;
    car->Func_120800(arg);                              // 0x119E84: mov ecx,edi; push ebx
    car->m_242C = 1;                                    // 0x120F98: mov edx,esi
    ResetForces(car);
    g_sink = car->m_242C;
    car->ReleaseTowed();                                // 0x10ED1E: mov eax,ebx
    ((CGearbox *)((char *)car + 0x1448))->Select(0.0f, 0.0f, car->m_speed, rpm);    // 0x105B88: xmm2 = speed
    ((CGearbox *)((char *)car + 0x1448))->Init(car);                      // 0x11A92D: push esi; eax = esi+0x1448
    FixSideVelocity(other, car);                       // 0x12133E: eax = edi, ecx = esi
    DampRowVelocity1(other, car);                       // 0x1212f9: eax = edi, ecx = esi
    DampRowVelocity2(other, car);                       // 0x121345
    CopySnapshot((CCarSnapshot *)((char *)other + 0x70), (CCarSnapshot *)((char *)car + 0x1360));   // 0x120BCB
}
