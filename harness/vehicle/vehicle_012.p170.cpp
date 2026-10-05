// Stand-ins and data for CHudCar::DrawTag 0x18EF10 (p170_veh).
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "core/vec4.h"
#include "camera/cartables.h"
#include "frontend/fetext.h"
#include "core/textbank.h"

static volatile int g_p170;
static void P170Sink() { g_p170++; }
static void (*volatile g_p170fp)() = P170Sink;

float g_hudTagHeight;                   // 0x00494E70
unsigned short g_hudTagName[64];        // 0x00494E78
int g_hudCarText[NUM_CARS] = { 1 };     // 0x003A00C8
int g_hudTrafficText[NUM_TRAFFIC_IDS] = { 1 };  // 0x003A0970
CgsID g_trafficCarIds[8];               // 0x00647B70
CTextBank *g_textBank;                  // 0x004D532C
const CgsID g_carIds[NUM_CARS] = { 1 };         // 0x0039FC90
const CgsID g_trafficIds[NUM_TRAFFIC_IDS] = { 1 };      // 0x003A06F0
void *volatile harness_escape_p170[] = { &g_hudTagHeight, g_hudTagName, g_hudCarText, g_hudTrafficText, g_trafficCarIds, &g_textBank };

// 0x63F50 FormatMoney: out=EAX, value=EDX.
void __fastcall FmSink170(int a, int b) { g_p170 += a + b; }
PIN_FUNC(FmSink170);
static UTF16 *volatile g_fmOut;
void FormatMoney(UTF16 *out, int value)
{
    g_fmOut = out;
    FmSink170(0, value);
    g_p170fp();
}
// 0x158A60 / 0x158AD0: pure searches (LTCG sees they write nothing).
int FindCarIndex(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++)
        if (g_carIds[i] == id)
            return i;
    return -1;
}
int FindTrafficIndex(CgsID id)
{
    for (int i = 0; i < NUM_TRAFFIC_IDS; i++)
        if (g_trafficIds[i] == id)
            return i;
    return -1;
}
// 0x18F060: position in EDX (first use as a __fastcall sink's 2nd argument), nine stack arguments, ret 0x24,
// aligned frame.
void __fastcall DrawTagSink(int a, int b) { g_p170 += a + b; }
PIN_FUNC(DrawTagSink);
void __stdcall DrawTagSprite(CVec4 *pos, void *tags, unsigned short *text, int a, int b, int c,
                             float scale, int money, int one, float flagScale)
{
    CONV_STACK(tags); CONV_STACK(text); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    CONV_STACK(scale); CONV_STACK(money); CONV_STACK(one); CONV_STACK(flagScale);
    ALIGN_NEED();
    DrawTagSink(0, (int)pos);
    g_p170 = (int)tags + (int)text + a + b + c + money + one;
    g_p170fp();
}
