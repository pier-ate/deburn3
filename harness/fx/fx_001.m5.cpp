// Stand-ins for the crash-summary step Func_17AF50 (0x17AF50) and FxTrackAir (0x17B980), round M5.
// Fx17B690 (0x17B690) and Fx17B0A0 (0x17B0A0) are real bodies in src/fx/fx_001.cpp since round M12.
#include "core/inobject.h"
#include "core/conv.h"
#include "fx/fxtypes.h"

static void (*volatile g_m5fp)();
static volatile int g_m5i;
static volatile float g_m5f;

#define g_frameTime IN_OBJECT(g_world, 0x1c, float *)  // 0x0060EA1C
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
