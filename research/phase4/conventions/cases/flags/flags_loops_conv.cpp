// Flags case: small loops.
// 0x17750 CInput::ActivePadsConnected(): this in EDX (always the global at 0x4AE20C);
//         `char` loop counter (inc cl / cmp cl,2) and `char` indices read with movsx.
// 0x4E300 CMeshPart::SetHidden(bool): this in EDI, bool on the stack, ret 4; EBP is used as
//         an ordinary register (frame pointer omitted, /Oy); the loop bounds are re-read every
//         iteration because the stores may alias them.
//         NOT MATCHED: LTCG passes the bool in EBX and `this` in EDX here, while the original
//         takes the bool on the stack and `this` in EDI (see flags-investigation.md).
// TARGET 0x00017750 ?ActivePadsConnected@CInput@@
// TARGET 0x0004e300 ?SetHidden@CMeshPart@@

// NOINL is empty normally. The flag matrix defines it as __declspec(noinline) for /Ob2 runs,
// so that the targets survive as functions.
#ifndef NOINL
#define NOINL
#endif

struct CPadDev { char pad[0x11c]; int port; };
struct CPad { int unk0; CPadDev *dev; char pad[0x188 - 8]; };

struct CInput
{
    char pad0[0x518];
    CPad pads[4];                      // +0x518 (0x4AE724)
    char pad1[0xb39 - 0x518 - 4 * 0x188];
    char padIndex[2];                  // +0xB39
    bool active[2];                    // +0xB3B
    bool ActivePadsConnected();
};

NOINL bool CInput::ActivePadsConnected()
{
    for (char i = 0; i < 2; i++) {
        if (active[i] && pads[padIndex[i]].dev->port == -1)
            return false;
    }
    return true;
}

struct CItem { unsigned flags; int pad[3]; };
struct CElem { char pad[0x2c]; CItem *items; char pad2[0x70 - 0x30]; };
struct CModel { char pad[0x14]; CElem elems[8]; };
struct CMeshPart
{
    int     unk0;
    CModel *model;                     // +0x04
    char    pad[0x10 - 8];
    short   first;                     // +0x10
    short   count;                     // +0x12
    char    pad2[0x1c - 0x14];
    char    elem;                      // +0x1C
    void SetHidden(bool hide);
};

#include "../../conv.h"
NOINL void CMeshPart::SetHidden(bool hide)
{
    CONV_STACK(hide);
    CElem *e = &model->elems[elem];
    for (int i = first; i < first + count; i++) {
        if (hide)
            e->items[i].flags &= ~1u;
        else
            e->items[i].flags |= 1u;
    }
}

CInput g_input;                        // 0x4AE20C
CMeshPart g_parts[4];
volatile int g_sink;

// Callers modelled on 0x4E1EC / 0x4EF8B / 0x50FD2: the bool lives in BL across an SSE
// computation and is pushed. Several distinct caller functions are needed; with a single
// caller LTCG passes the bool in a register.
float g_f[8];
NOINL void UpdateA(CMeshPart *p, bool hide)
{
    float a = g_f[0], b = g_f[1];
    if (a != b || hide)
        p->SetHidden(hide);
    if (hide)
        g_f[2] = b - a;
}
NOINL void UpdateB(CMeshPart *p, bool hide)
{
    float a = g_f[3], b = g_f[4];
    if (a != 0.0f || hide)
        p->SetHidden(hide);
    if (hide)
        g_f[5] = b - a;
}
NOINL void UpdateC(CMeshPart *p, bool hide)
{
    p->SetHidden(hide);
    if (hide)
        g_f[6] = 1.0f - g_f[7];
}

extern "C" __declspec(dllexport) void HarnessEntry(int i, bool b)
{
    if (!g_input.ActivePadsConnected()) g_sink = 1;
    if (i == 5 && g_input.ActivePadsConnected()) g_sink = 2;
    UpdateA(&g_parts[i], b);
    UpdateB(&g_parts[1], i == 3);
    UpdateC(&g_parts[2], !b);
}
