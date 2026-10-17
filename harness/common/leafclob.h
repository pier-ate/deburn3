// LEAF_CLOBBER(): the stand-in form for a callee that is a LEAF in the game (no calls; standinaudit --leaf
// LEAF-OPAQUE rows). It clobbers the full caller-saved set (ECX, EDX, XMM0-7; EAX is the return / a param)
// without an opaque call, so LTCG does not assume the callee writes every global (esc184: Show 0xC4AC0
// re-reads kCentreB after MeasurePromptText) while callers still do not keep values in those registers
// across it (esc186: ECX/EDX alone cost 0x4FA10 20->80, a real Utf8ToUnicode body without XMM clobbers
// 0x5A640 6->40). Use it inside the stand-in in place of the g_fp()/clobber call.
#pragma once
#if defined(_M_IX86)
#define LEAF_CLOBBER() \
    __asm { xorps xmm0, xmm0 } __asm { xorps xmm1, xmm1 } __asm { xorps xmm2, xmm2 } __asm { xorps xmm3, xmm3 } \
    __asm { xorps xmm4, xmm4 } __asm { xorps xmm5, xmm5 } __asm { xorps xmm6, xmm6 } __asm { xorps xmm7, xmm7 } \
    __asm { xor ecx, ecx } __asm { xor edx, edx }
#else
#define LEAF_CLOBBER()
#endif
