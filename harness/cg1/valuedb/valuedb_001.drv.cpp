// Harness driver for src/cg1/valuedb/valuedb_001.cpp.
#include "cg1/cgsid.h"

// CRT 64-bit unsigned divide-with-remainder helper: quotient in EDX:EAX, remainder in EBX:ECX.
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

// CRT 64-bit multiply (the harness's own stub has a decorated name the compiler never asks for).
extern "C" __declspec(naked) void _allmul()
{
    __asm {
        mov eax, [esp + 4]
        mul dword ptr [esp + 12]
        ret 16
    }
}

struct SIdEntry { CgsID id; int value; int pad; };
SIdEntry g_ids[16];
int g_sink;
char g_names[4][16];

// 0x1C9D0: name a sound bank from an ID, then look the rebuilt ID up.
extern "C" __declspec(dllexport) int HarnessEntry(int n, const char *text)
{
    char buf[16];
    CgsIDToString(g_ids[n].id, buf);
    buf[0] = buf[6];
    CgsID id = CgsIDFromString(buf);
    for (int i = 0; i < 16; i++)
        if (g_ids[i].id == id)
            return i;
    CgsIDToTrimmedString(g_ids[n].id, g_names[0]);
    CgsIDToTrimmedString(g_ids[1].id, g_names[n]);
    return (int)CgsIDFromString(text);
}
