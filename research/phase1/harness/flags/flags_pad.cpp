// Flags case: controller helpers using fabs (x87 fabs intrinsic inside /arch:SSE code).
// 0x19FB0 IsNearZero(float in XMM0) -> bool (callers test al)
// 0x20DB0 CPad::Axis (this in ECX) -> float in XMM0, records activity time, clamps to 1
// 0x20CE0 CPad::AnyButton (this in EAX) -> bool; loop with fild/fabs/fucomip
// TARGET 0x00019fb0 ?IsNearZero@@
// TARGET 0x00020db0 ?AxisA0@CPad@@
// TARGET 0x00020ce0 ?AnyButton@CPad@@
#include <math.h>

struct CPadDev
{
    char  pad0[8];
    bool  connected;            // +0x08
    char  pad1[0x44 - 9];
    float button[28];           // +0x44; button[23] (+0xA0) is an analogue axis
};

struct CPad
{
    int      unk0;
    CPadDev *dev;               // +0x04
    char     pad[0x184 - 8];
    float    lastActive;        // +0x184

    float ButtonValue(int i) const
    { return (i >= 0 && i < 28 && dev->button[i] > 0.15f) ? 1.0f : 0.0f; }
    float AxisA0();
    bool  AnyButton();
};

float g_time;                   // 0x4AE200
CPad  g_pads[4];
volatile int g_sink;
float g_f[4];

bool IsNearZero(float v)
{
    if (fabsf(v) <= 1.52587890625e-05f)
        return true;
    return false;
}

float CPad::AxisA0()
{
    float v = dev->connected ? dev->button[23] : 0.0f;
    if (fabsf(v) > 0.15f)
        lastActive = g_time;
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

bool CPad::AnyButton()
{
    if (dev->connected) {
        for (int i = 0; i < 28; i++)
            if (fabsf(ButtonValue(i)) != 0.0f)
                return true;
    }
    return false;
}

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (!IsNearZero(g_f[0])) g_sink = 1;
    if (!IsNearZero(g_f[1] * g_f[2])) g_sink = 2;
    g_f[3] = g_pads[i].AxisA0();
    if (g_pads[0].AnyButton()) g_pads[0].lastActive = g_time;
    if (g_pads[i].AnyButton()) g_pads[1].lastActive = g_time;
}
