// p187_veh stand-ins for crashdirector callees in other TUs.
#include "common/align.h"
#include "core/vec4.h"
#include "core/maths.h"
#include "audio/trackaudio.h"

static void (*volatile g_clob)();
// 0xFF0E0: a=EAX, b=ECX, result in XMM0 (a leaf; the real body, kept out of line).
__declspec(noinline) float ClampedDot(const CVec4 &a, const CVec4 &b)
{
    float r = ClampF(b.Dot(a), -1.0f, 1.0f);
    g_clob();   // the inline-asm body is treated as clobbering every register
    return r;
}

__declspec(noinline) float ClampedDotR(const CVec4 &b, const CVec4 &a)
{
    float r = ClampF(b.Dot(a), -1.0f, 1.0f);
    g_clob();
    return r;
}

// ---- 0x10DAC0 callees ----
#include "common/pin.h"
#include "core/conv.h"
#include "traffic/carview.h"
#include "audio/sound3d.h"
static int g_s187, g_s2_187;

// 0x125380: this=EAX, flags=ECX, b and unused on the stack, ret 8 (the real body, src/traffic/carbody.cpp).
void CCarView::FireAirRam(int flags, float b, int unused)
{
    CONV_STACK(unused);
    char *p = (char *)m_matrix;
    if ((flags & 0x60) == 0) {
        if (flags & 0x80)
            p += 0x20;
        else
            p += 0x10;
    }
    ((CSlotCar *)this)->FireAirRamWithDirection(flags, b, p);
}

// 0x125490: this=EAX, q=ECX, two stack arguments, ret 8; holds an aligned frame.
void CCarView::ApplyRamp(const CVec4 *q, CVec4 *p, const CVec4 *n)
{
    CONV_STACK(p); CONV_STACK(n);
    ALIGN_NEED();
    g_s187 = (int)this;
    g_s2_187 = (int)q;
    g_clob();
    g_s187 += (int)p + (int)n;
}
