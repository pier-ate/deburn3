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

// CLOB_XMMn() / CLOB_ECX() / CLOB_EDX(): single-register clobbers, to give a stand-in EXACTLY the caller-saved
// set the game's callee writes (tools/xmmclobber.py game_set). esc346: LTCG tracks the precise XMM/GP set every
// LTCG-visible callee writes (80 game callees have XMM values kept live across their calls, all outside the
// callee's write set), so a stand-in writing fewer registers lets the caller keep a float in one the game cannot
// (VelocityAt 0x1066A0 writes XMM0-4; a stand-in writing XMM0-2 let 0x113960 keep XMM3 across it).
#if defined(_M_IX86)
#define CLOB_XMM0() __asm { xorps xmm0, xmm0 }
#define CLOB_XMM1() __asm { xorps xmm1, xmm1 }
#define CLOB_XMM2() __asm { xorps xmm2, xmm2 }
#define CLOB_XMM3() __asm { xorps xmm3, xmm3 }
#define CLOB_XMM4() __asm { xorps xmm4, xmm4 }
#define CLOB_XMM5() __asm { xorps xmm5, xmm5 }
#define CLOB_XMM6() __asm { xorps xmm6, xmm6 }
#define CLOB_XMM7() __asm { xorps xmm7, xmm7 }
#define CLOB_ECX() __asm { xor ecx, ecx }
#define CLOB_EDX() __asm { xor edx, edx }
// CLOB_EAX(): esc505/esc507: a float-returning leaf whose game body writes EAX (it returns in ST0/XMM, so the
// compiler would otherwise assume EAX survives the call); put it in the stand-in body.
#define CLOB_EAX() __asm { xor eax, eax }
// CLOB_XMM_ALL(): esc512: XMM0-7 only (no GP register). For the callees whose callers in the game keep no XMM value
// across the call although the body uses no XMM (IntToWStr 0x1B2EF0, Utf8ToUnicode 0x1B2C60); see
// CG1_STR_CLOBBER() in src/cg1/string/string_001.cpp and unicode.cpp.
#define CLOB_XMM_ALL() CLOB_XMM0() CLOB_XMM1() CLOB_XMM2() CLOB_XMM3() CLOB_XMM4() CLOB_XMM5() CLOB_XMM6() CLOB_XMM7()
#else
#define CLOB_XMM_ALL()
#define CLOB_EAX()
#define CLOB_XMM0()
#define CLOB_XMM1()
#define CLOB_XMM2()
#define CLOB_XMM3()
#define CLOB_XMM4()
#define CLOB_XMM5()
#define CLOB_XMM6()
#define CLOB_XMM7()
#define CLOB_ECX()
#define CLOB_EDX()
#endif
