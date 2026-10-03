// Harness helpers: make a stand-in receive a float parameter in a chosen XMM register.
//
// Under LTCG, XMM0-XMM7 are all caller-saved, but every caller knows the exact XMM clobber set of
// each LTCG callee (R6). A float parameter of a custom-convention function is passed in whatever
// register the callee's own allocator gives it at entry. A float that is live across a direct call
// takes the lowest XMM register that callee (transitively) does not clobber; several such floats
// take the free registers in first-use order. See docs/research/ltcg-conventions.md, "R8 XMM
// parameter registers" (build/agent_esc3/x02-x06).
//
// Recipe: a stand-in that must take `w` in XMMn:
//     void Stand(float w) { g_sinkA = w; XmmBusy<n>(); g_sinkB = w; g_fp(); }
// XmmBusy<n>() clobbers exactly XMM0..XMM(n-1) (inline asm in its own function: inline asm in the
// stand-in itself would push the parameters to the stack). The float must be used before AND after
// the call (one use after a call only = stack, R2). Two floats live across XmmBusy<n> take
// XMMn and XMMn+1, the first-used one getting XMMn. End with an opaque call (g_fp) when the
// original calls anything, so callers see the full clobber set.
#ifndef HARNESS_XMMPARAM_H
#define HARNESS_XMMPARAM_H

static __declspec(noinline) void XmmBusy1() { __asm xorps xmm0, xmm0 }
static __declspec(noinline) void XmmBusy2() { __asm xorps xmm0, xmm0 __asm xorps xmm1, xmm1 }
static __declspec(noinline) void XmmBusy3() { __asm xorps xmm0, xmm0 __asm xorps xmm1, xmm1 __asm xorps xmm2, xmm2 }
static __declspec(noinline) void XmmBusy4()
{
    __asm xorps xmm0, xmm0 __asm xorps xmm1, xmm1 __asm xorps xmm2, xmm2 __asm xorps xmm3, xmm3
}
static __declspec(noinline) void XmmBusy5()
{
    __asm xorps xmm0, xmm0 __asm xorps xmm1, xmm1 __asm xorps xmm2, xmm2 __asm xorps xmm3, xmm3
    __asm xorps xmm4, xmm4
}
static __declspec(noinline) void XmmBusy6()
{
    __asm xorps xmm0, xmm0 __asm xorps xmm1, xmm1 __asm xorps xmm2, xmm2 __asm xorps xmm3, xmm3
    __asm xorps xmm4, xmm4 __asm xorps xmm5, xmm5
}
static __declspec(noinline) void XmmBusy7()
{
    __asm xorps xmm0, xmm0 __asm xorps xmm1, xmm1 __asm xorps xmm2, xmm2 __asm xorps xmm3, xmm3
    __asm xorps xmm4, xmm4 __asm xorps xmm5, xmm5 __asm xorps xmm6, xmm6
}

#endif
