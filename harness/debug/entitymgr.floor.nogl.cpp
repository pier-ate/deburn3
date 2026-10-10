// Non-LTCG floor stand-in (0x243743 _floor: double on the stack, result in ST0); copy of render_009.floor.nogl.cpp.
#include "../common/align.h"
static void (*volatile g_flFp)();
static volatile double g_flX;
extern "C" double __cdecl floor(double x)
{
    ALIGN_NEED();
    g_flX = x;
    g_flFp();
    return g_flX;
}
