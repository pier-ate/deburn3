// xapilib and CRT helpers used by src/cg1/timer/timer.cpp, compiled without /GL: in the game they are native
// library code, so LTCG must not see which registers or memory they touch.
#include <xtl.h>

LARGE_INTEGER g_qpc;

BOOL WINAPI QueryPerformanceFrequency(LARGE_INTEGER *f)
{
    f->QuadPart = 733333333;
    return TRUE;
}

BOOL WINAPI QueryPerformanceCounter(LARGE_INTEGER *c)
{
    *c = g_qpc;
    return TRUE;
}
