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
        // esc496: the CRT's _stricmp is outside LTCG, so its callers keep no XMM value across it (esc494)
        xorps   xmm0, xmm0
        xorps   xmm1, xmm1
        xorps   xmm2, xmm2
        xorps   xmm3, xmm3
        xorps   xmm4, xmm4
        xorps   xmm5, xmm5
        xorps   xmm6, xmm6
        xorps   xmm7, xmm7
        ret
    }
}

#include "../../src/track/track_006.cpp"
