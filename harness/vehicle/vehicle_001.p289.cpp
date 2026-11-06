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
bool CRaceProgress::RacerAhead(CRaceProgress *y)       // esc564: a CRaceProgress member (this = x)
{
    CRaceProgress *x = this;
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
// 0x1AD4A0 (stream, pos on the stack, ret 8; returns AL). Read-only like the game's (esc103: it only reads the
// stream and calls a point-in-box leaf; an opaque body made the callers reload globals after the call).
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    CONV_STACK(stream);
    CONV_STACK(pos);
    // esc416: CLOB_XMM1-3 + CLOB_ECX/EDX (the game's set; xmmclobber --gp FEWER-live xmm1 for 0x105BD0) changed
    // no score in the TU: not kept.
    const int *s = (const int *)stream;
    for (int i = s[3]; i < s[19]; i++)
        if (pos->x < ((const float *)s)[i + 0x5F])
            return (char)i;
    return -1;
}
