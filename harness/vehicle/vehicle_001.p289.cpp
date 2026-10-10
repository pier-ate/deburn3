// p289_vehi stand-in for 0x105FC0 (callee of 0x105BD0).
#include "common/pin.h"
#include "common/xmmparam.h"
#include "core/conv.h"
#include "vehicle/playercar.h"
#include "game/racers.h"
#include "vehicle/vehiclesim.h"

struct CNearResult { float a; float b; bool x; bool y; bool z; };
static volatile int g_p289;
static void (*volatile g_p289fp)();
// 0x105FC0 is real (src/vehicle/vehicle_001.cpp); its .data ranges and RacerAhead live here.
float g_nearRangeBehindA = 19600.0f;    // 0x005A39E0
float g_nearRangeBehindB = 15625.0f;    // 0x005A39FC
// 0x1942F0 (score.cpp): x=EDI, y=ESI. The game's body (a leaf using EAX/ECX/EDX and XMM0 only) with raw offsets:
// the caller keeps the distance in XMM1 across it, so the stand-in must not call out.
static int g_raSplits;
static bool g_raPointToPoint;
bool RacerAhead(CRaceProgress *x, CRaceProgress *y)
{
    const char *a = (const char *)x, *b = (const char *)y;
    int half = g_raSplits / 2;
    int d = *(const int *)(a + 0x34C) - *(const int *)(b + 0x34C);
    if (d == 0) {
        if (*(const float *)(a + 0x348) > *(const float *)(b + 0x348))
            return true;
        if (!(*(const float *)(b + 0x348) > *(const float *)(a + 0x348)))
            return *(*(const signed char *const *)(a + 0xC8) + 0x19BC) > *(*(const signed char *const *)(b + 0xC8) + 0x19BC);
        return false;
    }
    if (g_raPointToPoint)
        return d > 0;
    if (d > 0)
        return d < half;
    return d >= -half;
}
void __stdcall Func_105FC0(CPlayerCar *car, CNearResult *out, CRacer *nearest, float best);
// A second call site for 0x105FC0 (its only game caller 0x105BD0 would otherwise inline it): result block and car
// on the stack, racer in EAX, distance in XMM1.
void CallNear105FC0(CPlayerCar *car, CRacer *nearest, float best)
{
    CNearResult out;
    Func_105FC0(car, &out, nearest, best);
    g_p289 = out.x + out.y + out.z + (int)out.a + (int)out.b;
}

CWorldStream g_worldStreams[2];         // 0x007397C8
// 0x1AD4A0 (stream, pos on the stack, ret 8; returns AL).
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    CONV_STACK(stream);
    CONV_STACK(pos);
    g_p289 = (int)stream + (int)pos;
    g_p289fp();
    return (char)g_p289;
}
