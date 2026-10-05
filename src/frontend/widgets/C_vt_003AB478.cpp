// Front-end widget C_vt_003AB478 (config/tu_split.csv tu 284, 0xB8850-0xB9620, .CRT$XCU segment
// 269: headers H1 H2 H3 H5 H4 H6). Only slot 0 is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB478.h"
#include "frontend/femisc.h"
#include "render/trails.h"

// FUNCTION: 0x000b89e0
// Slot 0: advance the timer and re-lay out in mode 7, or while 0x4D4244 is 0x17.
// The I11 slot 0 argument is a float frame time (CFeWidget declares it int; merge item).
void C_vt_003AB478::Slot0(int arg)
{
    if (m_mode == 7 || g_fe_4D4244 == 0x17) {
        m_time += *(float *)&arg;
        Layout();
    }
}

// FUNCTION: 0x000b8a10 (NONMATCHING only the prologue: orig stores m_active=bl right after xor ebx,ebx before loading [this+0xc]; we hoist the load above the store; tried: plain, volatile store, char store, int zero)
// Slot 1: frees the widget's five heap blocks (four on its first layer, one on the next).
void C_vt_003AB478::Release()
{
    m_active = false;
    if (Raw<void *>(0x0C)) {
        g_feTexDict.FreeInline(Raw<void *>(0x0C), m_layer);
        Raw<void *>(0x0C) = 0;
    }
    if (Raw<void *>(0x10)) {
        g_feTexDict.FreeInline(Raw<void *>(0x10), m_layer);
        Raw<void *>(0x10) = 0;
    }
    if (Raw<void *>(0x14)) {
        g_feTexDict.FreeInline(Raw<void *>(0x14), m_layer);
        Raw<void *>(0x14) = 0;
    }
    if (Raw<void *>(0x18)) {
        g_feTexDict.FreeInline(Raw<void *>(0x18), m_layer + 1);
        Raw<void *>(0x18) = 0;
    }
    if (Raw<void *>(0x1C)) {
        g_feTexDict.FreeInline(Raw<void *>(0x1C), m_layer + 1);
        Raw<void *>(0x1C) = 0;
    }
}

// FUNCTION: 0x000b95b0 (NONMATCHING only the scheduling of `mov dl,1`: orig emits it after the 0x65 byte store, we hoist it above the 0x20 store; tried: chained bool assign, char/unsigned char stores, a local `one`)
// Registers the widget (6 layers) and clears its state; the layout is still raw offsets.
void C_vt_003AB478::Init()
{
    Register(6);
    Raw<int>(0x20) = 0;
    Raw<int>(0x4C) = 0;
    Raw<int>(0x50) = 0;
    Raw<int>(0x54) = 0;
    Raw<int>(0x58) = 0;
    Raw<bool>(0x65) = false;
    Raw<bool>(0x66) = Raw<bool>(0x67) = true;
    Raw<int>(0x24) = 0;
    Raw<int>(0x38) = 0;
    Raw<int>(0x28) = 0;
    Raw<int>(0x3C) = 0;
    Raw<int>(0x2C) = 0;
    Raw<int>(0x40) = 0;
    Raw<int>(0x30) = 0;
    Raw<int>(0x44) = 0;
    Raw<int>(0x34) = 0;
    Raw<int>(0x48) = 0;
}

extern float g_fe_56FCA4;               // 0x56FCA4

// FUNCTION: 0x000b8850 (NONMATCHING: the driver is not an aligned provider so the `push ecx` pad is missing; mode-7 arm stores 0x58 before 0x6c; the `mov ecx,[eax+0x7c]` of the mode 3/11/10/9 test is issued after the 1.0f load and before the 0x74 store in the original; store order 48,5c,4c,60,50,64,54,68,58,6c matches the other arm; tried: plain m_mode (forwarded, cmp ecx), char stores, volatile mode reads, 4 store orders)
// Resets the widget for `mode` and loads that mode's colour/size tuning (the trail definitions
// at g_trailDefs[6] and constants), then lays it out.
bool C_vt_003AB478::Setup(int mode, int arg)
{
    Raw<volatile int>(0x7C) = mode;
    Raw<char>(0x0A) = 1;
    Raw<char>(0x0B) = 0;
    m_time = 0.0f;
    Raw<int>(0x78) = arg;
    Raw<int>(0x20) = 0;
    Raw<char>(0x24) = 0;
    const float *d = (const float *)&g_trailDefs[6];
    if (Raw<volatile int>(0x7C) == 7) {
        Raw<float>(0x48) = d[5];
        Raw<float>(0x5C) = 2.5f;
        Raw<float>(0x4C) = d[6];
        Raw<float>(0x60) = 2.0f;
        Raw<float>(0x50) = d[7];
        Raw<float>(0x64) = 2.0f;
        Raw<float>(0x54) = d[8];
        Raw<float>(0x68) = -1.0f;
        Raw<float>(0x58) = d[9];
        Raw<float>(0x6C) = -1.0f;
        Raw<float>(0x74) = g_fe_56FCA4;
        Func_B8BC0();
        return true;
    }
    Raw<float>(0x48) = d[0];
    Raw<float>(0x5C) = 2.5f;
    Raw<float>(0x4C) = d[1];
    Raw<float>(0x60) = 2.0f;
    Raw<float>(0x50) = d[2];
    Raw<float>(0x64) = 2.0f;
    Raw<float>(0x54) = d[3];
    Raw<float>(0x68) = -1.0f;
    Raw<float>(0x58) = d[4];
    Raw<float>(0x6C) = -1.0f;
    Raw<float>(0x74) = 1.0f;
    int m = Raw<volatile int>(0x7C);
    if (m == 3 || m == 11 || m == 10 || m == 9) {
        Raw<float>(0x48) += 4.0f;
        Raw<float>(0x4C) += 4.0f;
        Raw<float>(0x50) += 4.0f;
    }
    Func_B8BC0();
    return true;
}

