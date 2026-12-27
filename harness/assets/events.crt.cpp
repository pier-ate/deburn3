// CRT stand-ins and 64-bit helpers (_aulldiv / _aullrem / _allmul are non-LTCG CRT code).
#include "assets/crtstr.h"
extern "C" __declspec(naked) void _aulldiv()
{
    __asm {
        mov eax, [esp + 4]
        mov edx, [esp + 8]
        ret 16
    }
}
extern "C" __declspec(naked) void _aullrem()
{
    __asm {
        mov eax, [esp + 4]
        mov edx, [esp + 12]
        ret 16
    }
}
