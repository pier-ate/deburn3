// Harness driver for src/traffic/C_vt_003B1188.cpp. Call sites shaped like the originals.
#include "common/pin.h"
#include "traffic/carview.h"
#include "gamemodes/carparts.h"
#include "audio/trackaudio.h"
#include "traffic/c_vt_003b1188.h"
#include "race/flowrecord.h"
#include "ai/airoad.h"

struct CCarMgr { char pad[0xE7000]; };
CCarMgr g_carMgr;                       // 0x0064B310
CTrackAudio g_trackAudio;               // 0x0040F270
volatile int g_sink;
static CVec4 *volatile g_aligned;

CFlowRecord g_flowRecords[2];           // 0x00737710
CVec4 g_vecUp;                          // 0x0040A8C0
void *volatile harness_escape[] = { &g_carMgr, &g_trackAudio, g_flowRecords, &g_vecUp };

typedef void (C_vt_003B1188::*PFN_Arm)(char, int);
typedef void (C_vt_003B1188::*PFN_Reset)();
PIN_METHOD(C_vt_003B1188, Arm, PFN_Arm);
PIN_METHOD(C_vt_003B1188, Reset, PFN_Reset);

extern "C" __declspec(dllexport) void HarnessEntry(CCarView *car, CBodyView *body, CCarEntity *ent, CVec4 *a, CVec4 *b, CVec4 *c,
                                                   int flags, float f, int part, C_vt_003B1188 *vt, CInertiaView *inertia,
                                                   CWheelRec *wheel, float fa, float fb, float fc)
{
    CVec4 al; g_aligned = &al;
    CMatrix m0 = MakeMatrix(*a, *b, *c);                // 0x126C33
    CMatrix m1 = MakeBasis(*a, *b);                     // 0x126C0D
    g_aligned = &m0.row[0];
    g_aligned = &m1.row[0];
    body->AddTorqueAt(*a, *b);                          // 0x126EDA: eax = body, edx = point
    car->Func_125380(flags, f, 0);                      // 0x10CFE2
    DetachPart(ent, part);                              // 0x12314F: esi = part
    car->Func_125AC0();                                 // 0x1121AF: edi = car
    g_sink = car->Func_125CF0(flags != 0);              // 0x12335B: esi = car
    g_sink = Func_125D70(car, true, 30.0f);             // 0x105AB1: push 30.0; push 1; push esi
    vt->Arm((char)part, flags);                         // 0x11FD34: ecx = obj
    car->Func_1253C0(true);                             // 0x11561A: push 1
    car->Func_1253C0(false);                            // 0x120860
    inertia->Init(fa, fb, fc);                          // 0x122085: eax = this, xmm0/xmm1, c on the stack
    wheel->Reset();                                     // 0x122893: edx = wheel
    vt->Reset();                                        // 0x11FED1: ecx = obj
}
