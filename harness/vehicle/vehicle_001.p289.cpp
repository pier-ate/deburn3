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
// 0x105FC0: racer in EAX, distance in XMM1, car and result block on the stack, ret 8.
void __stdcall Func_105FC0(CPlayerCar *car, CNearResult *out, CRacer *nearest, float best)
{
    CONV_STACK(car);
    CONV_STACK(out);
    g_p289 = (int)nearest;
    out->a = best;
    XmmBusy1();
    out->b = best;
    out->x = g_p289 != 0;
    out->y = g_p289 > 1;
    out->z = g_p289 > 2;
    g_p289fp();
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
