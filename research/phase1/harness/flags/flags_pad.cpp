// Flags case: controller helpers using fabs (x87 fabs intrinsic inside /arch:SSE code).
// 0x19FB0 IsNearZero(float in XMM0) -> bool (callers test al)
// 0x20DB0 CPad::Axis (this in ECX) -> float in XMM0, records activity time, clamps to 1
// 0x20CE0 CPad::AnyButton (this in EAX) -> bool; loop with fild/fabs/fucomip
// TARGET 0x00019fb0 ?IsNearZero@@
// TARGET 0x00020db0 ?AxisA0@CPad@@
// TARGET 0x00020ce0 ?AnyButton@CPad@@

// NOINL is empty normally. The flag matrix defines it as __declspec(noinline) for /Ob2 runs,
// so that the targets survive as functions.
#ifndef NOINL
#define NOINL
#endif
#include <math.h>

// The game's float abs is an inline-asm helper, not the fabs intrinsic: the operand is
// spilled, `fld/fabs/fstp` run on the slot, and the result is reloaded into SSE. Two uses
// are never CSE'd (asm is opaque), see 0x11FB0.
inline float Abs(float x)
{
    __asm fld x
    __asm fabs
    __asm fstp x
    return x;
}

const float kButtonThreshold = 0.15f;

struct CPadDev
{
    char  pad0[8];
    bool  connected;            // +0x08
    char  pad1[0x44 - 9];
    float button[28];           // +0x44; button[23] (+0xA0) is an analogue axis

    // Two inline layers matter: with a single combined predicate the threshold and the
    // button value swap XMM0/XMM1 (see flags_btn_try notes in flags-investigation.md).
    float Get(int i) const { if (i >= 0 && i < 28) return button[i]; return 0.0f; }
    int   Down(int i) const { return Get(i) > kButtonThreshold; }
};

struct CPad
{
    int      unk0;
    CPadDev *dev;               // +0x04
    char     pad[0x184 - 8];
    float    lastActive;        // +0x184

    int   Down(int i) const { return dev->Down(i); }
    float AxisA0();
    bool  AnyButton();
};

float g_time;                   // 0x4AE200
CPad  g_pads[4];
volatile int g_sink;
float g_f[4];

NOINL bool IsNearZero(float v)
{
    if (Abs(v) <= 1.52587890625e-05f)
        return true;
    return false;
}

NOINL float CPad::AxisA0()
{
    float v = 0.0f;
    if (dev->connected)
        v = dev->button[23];
    if (Abs(v) > 0.15f)
        lastActive = g_time;
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

NOINL bool CPad::AnyButton()
{
    if (dev->connected) {
        for (int i = 0; i < 28; i++)
            if (fabsf((float)Down(i)) != 0.0f)   // intrinsic fabs here, not Abs()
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
