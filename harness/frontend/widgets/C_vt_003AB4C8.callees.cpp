// esc487: the real bodies of SetItem 0xEF600's register-convention callees, which were opaque cdecl calls under
// /FORCE:UNRESOLVED (an opaque call clobbers every XMM, so x could not stay in XMM5 across them and went to the
// stack): CFeSpriteDef::SetupText 0xF9C00 (render_010), WStrCopy 0x1B2DF0 / IntToWStr 0x1B2EF0 (string_001),
// CTexDict::Find 0x2DDF0 (track_006; _stricmp is the CRT's, non-LTCG).
#include "../../../src/frontend/render/render_010.cpp"
#include "common/leafclob.h"
#define CG1_STR_CLOBBER() CLOB_XMM_ALL()   // esc512: IntToWStr's callers keep no XMM value across it
#include "../../../src/cg1/string/string_001.cpp"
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

#include "../../../src/track/track_006.cpp"

float g_fe_408A40[2] = { 48.0f, 24.0f };    // 0x00408A40 the on/off value box (was unresolved)
