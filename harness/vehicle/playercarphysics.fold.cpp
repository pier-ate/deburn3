// esc333: callees of 0x123000 (the crashed-car wreck step) that were undefined under /FORCE:UNRESOLVED and so
// shared one address (tools/foldaudit.py FOLD/CALL/unres). All call out in the game: opaque bodies.
#define OWN_g_nearRampKinds            // (b6x) config/inobject_keep.txt
#define OWN_g_fe_5A3759
#define OWN_g_hudShowIcon
#define OWN_g_onlineCoOpCrash
#define OWN_g_onlineCompCrash
#include "traffic/carview.h"
#include "gamemodes/carparts.h"
#include "audio/trackaudio.h"
#include "vehicle/vehiclesim.h"
#include "core/conv.h"

static void (*volatile g_pfOp)();
static volatile int g_pfSink[8];

void CCarView::StartLoosePart() { g_pfSink[0] = (int)this; g_pfOp(); }                         // 0x106F20 (EAX)
CCarView *__stdcall AddBodyPart(CCarMgr *mgr, CCarView *car, int a, int b)                   // 0x111340 (4 stack, ret 0x10)
{
    CONV_STACK(mgr); CONV_STACK(car); CONV_STACK(a); CONV_STACK(b);   // esc356: game all on the stack
    g_pfSink[1] = (int)mgr + (int)car + a + b;
    g_pfOp();
    return (CCarView *)g_pfSink[2];
}
// 0x125A50: car on the stack (ret 4), part=ESI (esc356: part read after a call).
void __stdcall DetachPart(CCarEntity *car, int part) { CONV_STACK(car); g_pfSink[3] = (int)car; g_pfOp(); g_pfSink[3] += part; g_pfOp(); g_pfSink[5] = part; }
void UpdateCrashSteering(CVehicle *car) { g_pfOp(); g_pfSink[4] = (int)car; g_pfOp(); g_pfSink[4] += (int)car; }   // 0x125E20 (ESI; esc356)
void CTrackAudio::AddCarAlarm(CCarEntity *car)                                              // 0x151EC0 (this, car on the stack)
{
    CONV_STACK_THIS();
    CONV_STACK(car);
    g_pfSink[5] = (int)this + (int)car;
    g_pfOp();
}
