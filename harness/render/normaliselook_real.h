// esc186: the real body of InvertRigid 0x40AE0 (MATCH in src/render/viewrender.cpp; keep in step).
// The game's 0x40AE0 is a leaf (inline asm, no calls): an opaque g_fp() stand-in told its callers it may
// write every global (standinaudit --leaf LEAF-OPAQUE).
#pragma once
#include "core/matrix.h"

// esc519: `extern inline` as in src (a COMDAT: callers spill XMM across it).
extern inline void __stdcall InvertRigid(CMatrix *m)
{
    CMatrix t = *m;
    __asm {
        mov     esi, m
        lea     edi, t
        mov     eax, [edi + 0x10]
        mov     ecx, [edi + 0x20]
        mov     [esi + 4], eax
        mov     [esi + 8], ecx
        mov     eax, [edi + 4]
        mov     ecx, [edi + 0x24]
        mov     [esi + 0x10], eax
        mov     [esi + 0x18], ecx
        mov     eax, [edi + 8]
        mov     ecx, [edi + 0x18]
        mov     [esi + 0x20], eax
        mov     [esi + 0x24], ecx
        movss   xmm0, [esi + 0x30]
        movss   xmm1, [esi + 0x34]
        movss   xmm2, [esi + 0x38]
        shufps  xmm0, xmm0, 0
        shufps  xmm1, xmm1, 0
        shufps  xmm2, xmm2, 0
        mulps   xmm0, [esi]
        mulps   xmm1, [esi + 0x10]
        mulps   xmm2, [esi + 0x20]
        addps   xmm0, xmm1
        addps   xmm0, xmm2
        movaps  [esi + 0x30], xmm0
    }
    m->row[3] = -m->row[3];
#ifdef NORMALISELOOK_XMM_CLOBBER
    __asm { xorps xmm3, xmm3 }
    __asm { xorps xmm4, xmm4 }
    __asm { xorps xmm5, xmm5 }
    __asm { xorps xmm6, xmm6 }
    __asm { xorps xmm7, xmm7 }
#endif
}
