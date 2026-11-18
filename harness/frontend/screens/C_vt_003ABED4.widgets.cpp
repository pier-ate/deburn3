// Stand-ins for NextSoundtrack (0x84BA0, p203_fe): 0xC97F0 CB3HeadingComponent::Release (this=ECX, leaf-ish,
// caller-pop) and 0x84570 (screen on the stack, ret 4).
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/leafclob.h"
#include "core/vec4.h"
#include "cg1/wstring.h"

static void (*volatile g_nsFp)();
static volatile int g_nsSink[4];

void CB3HeadingComponent::Release()
{
    g_nsSink[0] = (int)this;
    g_nsFp();
    g_nsSink[1] = m_layer;
}
// The real 0xC97F0 takes this in ECX (thiscall); unpinned, LTCG gave the stand-in this=ESI and
// NextSoundtrack kept &m_w0A98 in ESI for the following SetText (esc154). The game's Release is a
// vtable slot (address taken); PIN_METHOD on a virtual takes a vcall thunk's address instead, so an
// instance is built here to emit the vtable.
void CB3HeadingComponent::Slot0(int arg) { g_nsSink[2] = arg; }
CB3HeadingComponent g_nsPinWidget;

// 0x1B2E60 WStrCat: dst=EAX, src=ECX; a leaf (the real body, partly inlined into 0x84570).
void WStrCat(UTF16 *dst, const UTF16 *src)
{
    while (*dst != 0)
        dst++;
    *dst = *src;
    while (*src != 0)
        *++dst = *++src;
}

// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits/separator on the stack, cdecl; a leaf that writes
// only through dst (the real body's loop made LTCG move dst to the stack).
// esc411 tried: value as a shift count (`<<` here, and the shared common/inttowstr_leaf.h `>>`), `value / 10`:
// all move value to the stack in this build (0x84570 17 -> 30..54); that body kept value in EDX (game ECX).
// f6c: C_vt_003AB500.stubs.cpp's shape (dst stored to a sink first, a global shifted by value, value stored)
// gives dst=EAX, value=ECX like the game (17 -> 16); the shift alone (`x >> value` into dst[0]) still sends all
// three other arguments to the stack.
int g_iwSink[4];
extern inline __declspec(noinline) UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    g_iwSink[0] = (int)dst;
    g_iwSink[1] <<= (int)value;
    g_iwSink[2] = (int)value;
    dst[0] = (UTF16)value;
    dst[1] = 0;
    g_iwSink[3] = minDigits + separator;
    // esc514: a COMDAT (inline, kept out of line) like the game's; replaces esc512's CLOB_XMM_ALL().
    return dst + 1;
}
