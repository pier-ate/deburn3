// Stand-ins for the crash-summary step Func_17AF50 (0x17AF50) and FxTrackAir (0x17B980), round M5.
#include "core/conv.h"
#include "fx/fxtypes.h"

static void (*volatile g_m5fp)();
static volatile int g_m5i;
static volatile float g_m5f;

float g_frameTime;                      // 0x0060EA1C
void *volatile harness_escape_m5[] = { &g_frameTime };

struct CCarView;

// 0x125D70: three stack arguments, ret 0xC.
bool __stdcall Func_125D70(CCarView *car, bool flag, float limit)
{
    CONV_STACK(car);
    CONV_STACK(flag);
    CONV_STACK(limit);
    g_m5i = (int)car + flag;
    g_m5f = limit;
    g_m5fp();
    return g_m5i != 0;
}

// 0x17BBC0 (fx=ECX)
void Func_17BBC0(char *fx)
{
    g_m5i <<= (int)fx;
    g_m5fp();
}

// 0x17B690 (fx=ECX). Its only callee is NewRecord (0x17ADD0, this=ECX), so callers know ECX survives:
// no opaque call here (Func_17AF50 calls FlushItems/UpdateBoost after it without reloading ECX).
void Fx17B690(char *fx)
{
    g_m5i <<= (int)fx;
    if (g_m5i) {
        CFxRecord *r = ((CFxSlot *)fx)->NewRecord();
        r->a = 0;
        r->b = 0x1A;
    }
}

// 0x17B0A0 (fx=ESI): fx used after the opaque calls keeps a callee-saved home.
void Fx17B0A0(char *fx)
{
    g_m5fp();
    *(int *)(fx + 0x1EC) = g_m5i;
    g_m5fp();
    *(int *)(fx + 0x1E8) = g_m5i;
}
