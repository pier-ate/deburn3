// Real callees of src/frontend/render/render_007.cpp, built from their own sources so LTCG
// gives them the game's conventions: the vehicle list (0x157440), CgsID text (0x1AED30),
// CTexDict::Find (0x2DDF0) and TransformPoints (0x48090).
#include "assets/crtstr.h"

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

#include "../../../src/assets/vehiclelist.cpp"
#include "../../../src/cg1/valuedb/valuedb_001.cpp"
#include "../../../src/track/track_006.cpp"
#include "../../../src/render/render_024.cpp"
