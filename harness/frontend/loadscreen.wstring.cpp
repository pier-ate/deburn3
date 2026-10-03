// WStrFormat (0x1B2FF0, arg4 in EBX) and CTexDict::Find (0x2DDF0): the real bodies;
// _stricmp is the CRT's (non-LTCG).
#include "../../src/cg1/string/string_001.cpp"
#include "track/texdict.h"

extern "C" __declspec(naked) int __cdecl _stricmp(const char *a, const char *b)
{
    __asm
    {
        mov     ecx, [esp + 4]
        mov     edx, [esp + 8]
    again:
        mov     al, [ecx]
        cmp     al, [edx]
        jne     done
        inc     ecx
        inc     edx
        test    al, al
        jne     again
    done:
        sbb     eax, eax
        ret
    }
}

#include "../../src/track/track_006.cpp"
