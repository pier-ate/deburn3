// Harness helpers for stand-in callees.
//
// Under LTCG a function whose address is taken keeps its *declared* (standard) calling
// convention: thiscall = this in ECX + stack args, cdecl/stdcall = all args on the stack.
// Use this when the game calls a callee with standard conventions (e.g. `this` pushed on the
// stack, or `push arg; mov ecx, obj; call`) but a plain stand-in would get a custom register
// convention. Verified in research/phase4/pin_convention.cpp.
//
// Pinned stand-ins should also clobber EAX/ECX/EDX like a real call would (e.g. through an
// indirect call); otherwise LTCG may keep caller values live in EDX across the call (wave1-net.md).
//
//   PIN_FUNC(MyFreeFunction);                                  // free / static functions
//   typedef void (CObj::*PFN_CObj_SetState)(int);             // member functions need a typedef'd
//   PIN_METHOD(CObj, SetState, PFN_CObj_SetState);              // member-pointer type
#ifndef HARNESS_PIN_H
#define HARNESS_PIN_H

#define PIN_FUNC(f) void *volatile harness_pin_##f = (void *)&f
#define PIN_METHOD(cls, m, type) type volatile harness_pin_##cls##_##m = &cls::m

#endif
