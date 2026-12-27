// Stack-alignment mode helpers for harness drivers and stand-ins (esc5; docs/research/ltcg-conventions.md R7b).
//
// VC 7.1 /LTCG decides per function whether its entry esp is known to be 8-aligned ("aligned entry", AE). Base =
// entry esp + 4 + incoming stack-argument bytes; an aligned function keeps esp 8-aligned before pushing the outgoing
// arguments of the calls it aligns.
//   - W: a function holding an 8-aligned object: a CVec2 (any __declspec(align(8)) type) local or temporary, or a
//     double, even one the optimiser deletes. __int64, structs of __int64, __m128/CVec4 (16-class, separate) don't.
//   - NEED: W, or *directly* calling a W function (depth 1; indirect calls and non-LTCG callees don't count).
//   - An AE function keeps esp aligned at its calls to NEED callees: dead `push ecx`/`pop ecx`, a non-tail final
//     call, a register parameter re-homed on the stack (R7a). A callee is AE if at least one such aligned call
//     reaches it.
//   - Providers: a function that is not AE (HarnessEntry, a virtual/callback, or one whose callers don't align for
//     it) realigns with `and esp,-8` and then aligns for its callees when it counts >= 4 W objects among itself and
//     its distinct direct callees (callees that are only NEED don't count). With fewer, a not-AE W function with a
//     live aligned local realigns for itself only; its callees get no AE from it.
//   - not AE + live aligned local => `and esp,-8`; AE + aligned local => EBP frame or `sub esp,0xc`, no `and`.
//     A double never realigns on its own.
// The original's view: python tools/alignscan.py 0x<va> --hint (also in ctxpack's "alignment" line).
#ifndef HARNESS_COMMON_ALIGN_H
#define HARNESS_COMMON_ALIGN_H

#include "core/vec2.h"

// Makes the enclosing stand-in W (an eliminated double: no code). Put it in the stand-in of every callee the target
// keeps aligned for in the original (the target pads), and in the callees that make a provider reach four.
#define ALIGN_NEED() do { double align_need_ = 0.0; (void)align_need_; } while (0)

static CVec2 *volatile g_alignSink;
static volatile int g_alignTick;

// Four distinct W leaves. Calling them from HarnessEntry (or a noinline driver helper) makes it a provider, so the
// NEED targets it calls directly get an aligned entry (ALIGN_PROVIDER(); then call the targets).
static __declspec(noinline) void AlignNeedLeaf0() { CVec2 v(0.0f, 1.0f); g_alignSink = &v; g_alignTick = 0; }
static __declspec(noinline) void AlignNeedLeaf1() { CVec2 v(1.0f, 2.0f); g_alignSink = &v; g_alignTick = 1; }
static __declspec(noinline) void AlignNeedLeaf2() { CVec2 v(2.0f, 3.0f); g_alignSink = &v; g_alignTick = 2; }
static __declspec(noinline) void AlignNeedLeaf3() { CVec2 v(3.0f, 4.0f); g_alignSink = &v; g_alignTick = 3; }
#define ALIGN_PROVIDER() (AlignNeedLeaf0(), AlignNeedLeaf1(), AlignNeedLeaf2(), AlignNeedLeaf3())

// Calls `stmt` (globals only) from a helper reached only through a function pointer: the callees in `stmt` get
// no aligned entry from it. Use it for a target that has `and esp,-8` in the original (it must not be AE) when the
// direct caller would otherwise be a provider (keep HarnessEntry itself free of ALIGN_PROVIDER in that TU).
// It only works from a caller that is not aligned itself: inside a HarnessEntry with a CVec2/CVec4 local the
// address-take is an aligned edge (R7c) and the helper becomes AE anyway (esc29, CB3OnlineBuddiesMenuPageStorage).
#define ALIGN_UNTRUSTED_CALL(stmt) \
    do { struct AlignUntrusted_ { static void Call() { stmt; } }; \
         static void (*volatile align_call_)() = &AlignUntrusted_::Call; align_call_(); } while (0)

// R7c (esc7): taking a function's address in code works like a call edge for stack alignment. If the function
// that takes the address is in aligned mode (AE), the address-taken function gets an aligned entry for *its own*
// stack-argument size (it stays cdecl: arguments on the stack) and pads its calls (`push ecx` ... `pop ecx`).
// An address taken only in data (vtables, static initialisers like `void (*g_keep[])() = {...}`) or in a
// not-AE function gives no aligned entry (the original's virtuals realign with `and esp,-8` instead).
// ALIGN_TAKE(stmt) runs `stmt` (e.g. `g_cbSink = &Callback;`) in a NEED helper called from a provider, so the
// helper is AE. Use it in HarnessEntry (or any driver function) instead of a static array of pointers.
static void *volatile g_alignTaken;
#define ALIGN_TAKE(stmt)     do { struct AlignTake_ {              static __declspec(noinline) void Take() { stmt; AlignNeedLeaf0(); }              static __declspec(noinline) void Provide() { ALIGN_PROVIDER(); Take(); } };          AlignTake_::Provide(); } while (0)

#endif
