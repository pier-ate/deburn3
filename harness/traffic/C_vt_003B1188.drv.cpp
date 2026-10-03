// Harness driver for src/traffic/C_vt_003B1188.cpp. Call sites shaped like the originals.
#include "common/pin.h"
#include "traffic/carview.h"
#include "gamemodes/carparts.h"
#include "audio/trackaudio.h"

struct CCarMgr { char pad[0xE7000]; };
CCarMgr g_carMgr;                       // 0x0064B310
CTrackAudio g_trackAudio;               // 0x0040F270
volatile int g_sink;
static CVec4 *volatile g_aligned;

void *volatile harness_escape[] = { &g_carMgr, &g_trackAudio };

extern "C" __declspec(dllexport) void HarnessEntry(CCarView *car, CBodyView *body, CCarEntity *ent, CVec4 *a, CVec4 *b, CVec4 *c,
                                                   int flags, float f, int part)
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
}
