// p349_vehi stand-ins: callees of 0x105340 in other TUs.
#include "common/pin.h"
#include "core/conv.h"
#include "core/vec4.h"
#include "core/maths.h"
#include "audio/trackaudio.h"
#include "score/boostbar.h"
#include "game/racers.h"

static void (*volatile g_clob349)();
static int g_s349;
extern float g_41A4AC;                         // 0x0041A4AC (.data, 0.5)
extern float g_5A39EC;                         // 0x005A39EC (.data, 0.0)
extern float g_5A3A10;                         // 0x005A3A10 (.data, 0.0)
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_5A3A10, g_5A39EC
void *volatile harness_escape_p349[] = { 0  };

// 0xFF0E0: a=EAX, b=ECX, result in XMM0 (a leaf; the real body, kept out of line).
// esc441: the game caller re-loads 0/1/-1 after this call: the real 0xFF0E0 behaves as an out-of-line COMDAT
// (R8, esc174), so callers assume the full clobber set. `inline __declspec(noinline)` here is unresolved (no
// use in this unit emits it), so an opaque call after reading both params (keeps a=EAX, b=ECX; before the
// reads it put them on the stack: 308).
__declspec(noinline) float ClampedDotR(const CVec4 &b, const CVec4 &a)
{
    float d = b.Dot(a);
    g_clob349();
    return ClampF(d, -1.0f, 1.0f);
}
// 0x198190: this=EAX, one stack argument, ret 4; a leaf that touches only EAX, ECX, XMM0 and XMM1.
bool CRaceProgress::TimeSinceMarkA(float margin)
{
    CONV_STACK(margin);
    char *racer = *(char **)((char *)this + 0xC8);
    if (0.0f > *(float *)(racer + 0x1598))
        return false;
    if (*(float *)(racer + 0x10DC) > margin + *(float *)(racer + 0x1598))
        return false;
    return true;
}
// 0x17A5B0: car=EAX, this=ESI (used twice after the call), caller pops.
bool CBoostBar::TryStart(CCarEntity *car)
{
    g_s349 = (int)car;
    g_clob349();
    g_s349 += (int)this;
    ((int *)this)[1] = g_s349;
    return g_s349 != 0;
}
