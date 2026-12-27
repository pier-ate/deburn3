// CgsIDToString (0x1AECC0, buf=EDI): a copy of the cg1 valuedb/cgsid body (esc551: replaces the p314
// stand-in, which took buf in ECX; 0x13EA20 keeps the name buffer in EDI across the call like the game).
// (not harness/assets/crtstr.h: p314 already defines strncat; the two 64-bit helpers are copied here)
#include "cg1/cgsid.h"

extern "C" __declspec(naked) void _aulldvrm()
{
    __asm {
        mov eax, [esp + 4]
        mov edx, [esp + 8]
        mov ecx, eax
        xor ebx, ebx
        ret 16
    }
}
extern "C" __declspec(naked) void _allmul()
{
    __asm {
        mov eax, [esp + 4]
        mul dword ptr [esp + 12]
        ret 16
    }
}

void CgsIDToString(CgsID id, char *buf)
{
    for (int i = CGSID_MAX_CHARS - 1; i >= 0; i--) {
        char c;
        char digit = id % 40;
        if (digit == 39)
            c = '_';
        else if (digit >= 13)
            c = digit + 'A' - 13;
        else if (digit >= 3)
            c = digit + '0' - 3;
        else if (digit == 2)
            c = '/';
        else if (digit == 1)
            c = '-';
        else if (digit == 0)
            c = ' ';
        else
            c = 0;
        buf[i] = c;
        id /= 40;
    }
    buf[CGSID_MAX_CHARS] = 0;
}
