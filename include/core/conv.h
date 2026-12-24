// Calling-convention shaping for VC 7.1 /GL + /LTCG (see docs/research/ltcg-conventions.md).
//
// Under LTCG a function's custom convention is an output of its own register allocation: each
// parameter arrives where the allocator homes it at entry. These macros change where a parameter is
// homed without changing the code the function emits.
//
//   CONV_STACK(param)   keep `param` on the stack (callee loads it from [esp+N]). Taking the address
//                       into a named local makes it address-taken; the local itself is optimised away.
//   CONV_STACK_THIS()   keep `this` on the stack (member functions; ret N still pops it). Dead inline
//                       asm that names `this` homes it in memory; the asm itself is removed.
//   CONV_STACK_ASM(p)   the same trick for any parameter (when CONV_STACK can't be used, e.g. a
//                       reference parameter whose referent you don't want to pin).
//   CONV_EXPOSE(local)  make a local (or param) address-exposed in THIS function only, with no code: a dead
//                       `__asm lea eax, local`. Use it when the game keeps an inline ctor's dead stores
//                       (overwritten later in the same block) that sibling functions drop: the original
//                       exposed that local there, not through the callee (esc417/esc419: CSoundParams in
//                       AmbientLoopStartSkid 0x142CD0). Not the same as CONV_STACK_ASM(local.member), which
//                       asm-reads a value and changes more than the exposure.
//   CONV_EXPOSE_BYTE(b) the same for a bool/char the game keeps in one byte of a stack slot with dead stores:
//                       a dead `__asm mov al, b` (CONV_EXPOSE's `lea` gives the value a dword slot of its own).
//                       Put it on the variable that is itself tested (f10c: 0x1CCED0 76 -> 14, 0x145F60).
//
//   CONV_ALIGN_NEED()   the original held an 8-byte-aligned temporary (a double or CVec2) that the optimiser
//                       deleted: the function still counts as needing an aligned stack, so its callers
//                       pad their pushes to keep esp 8-aligned at the call (R7b in ltcg-conventions.md;
//                       `python tools/alignscan.py 0x<caller> --callers` shows the pad). A deleted double
//                       never adds an `and esp` of its own.
//   CONV_ALIGN_OBJ()    the original held a CVec2 the optimiser deleted entirely (no slot left): a dead named
//                       CVec2 counts as the function's *own* aligned object, so a not-aligned-entry function
//                       realigns (`push ebp; mov ebp,esp; and esp,-8`, no local) where CONV_ALIGN_NEED (a
//                       double) does not (esc34: 0x1C8C10 CRenderTarget::Create, 0x156400 main with three W
//                       callees). Needs core/vec2.h at the use site.
//   CONV_ALIGN16_OBJ()  the same with a dead CVec4 (16-class): the function realigns `and esp,-16`. Put it in a
//                       static inline helper that CALLS NOTHING to keep the caller's `and esp,-16` without the
//                       R11 / esc43 restriction on its callees (EBX-direct callee params stay in EBX); in the
//                       caller's own body it re-homes them on the stack (0x86F70 C_vt_003AC06C::Show, match_m22).
//                       Needs core/vec4.h at the use site.
//   CONV_DECLARED(fn)   `fn` keeps its DECLARED calling convention, as if its address were taken, with no code and no
//                       data: a dead `__asm mov eax, offset fn`. For a function the game calls with the plain
//                       convention (this=ECX, arguments pushed) where our register allocation picks another one
//                       (i9t: SDebugWallBuffer::GatherWalls 0x1AB820, this in EAX in our link; its caller 0x117870
//                       matches there with it). Works from the function's own body.
//
// None of them emits an instruction. Put them at the top of the function body.
#ifndef CONV_H
#define CONV_H

#define CONV_STACK(x)      { const void *conv_pin_##x = (const void *)&(x); (void)conv_pin_##x; }
#if defined(_M_IX86)
#define CONV_STACK_THIS()  if (0) { __asm mov eax, this }
#define CONV_STACK_ASM(x)  if (0) { __asm mov eax, x }
#define CONV_EXPOSE(x)     if (0) { __asm lea eax, x }
#define CONV_EXPOSE_BYTE(x) if (0) { __asm mov al, x }
#else
#define CONV_STACK_THIS()                   // dead asm only shapes the x86 LTCG convention
#define CONV_STACK_ASM(x)
#define CONV_EXPOSE(x)
#define CONV_EXPOSE_BYTE(x)
#endif
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
#define CONV_DECLARED(fn)  if (0) { __asm mov eax, offset fn }
#else
#define CONV_DECLARED(fn)
#endif
// BLOCK_BORDER(name): an assembler label without an instruction (m6c). The compiler keeps a block border there, which every
// C++ form tried loses or pays for with a compare: nothing is scheduled across it, and the pops of the calls in front of it
// are not merged with later ones (0x4E450, 0x1C8F70). Only for a function that matches with it; `name` once per function;
// not in an inlined helper, and never the target of a goto (that switches the optimizer off for the function).
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
#define BLOCK_BORDER(name) __asm { name: }
#else
#define BLOCK_BORDER(name)
#endif
// LOOP_UNROTATED(): dead asm without an operand, first statement of a loop body (m12s, 0x175190). It keeps VC7 from moving the
// loop's test to the bottom, so the code in front of the loop and its copy at the end are joined late and the loop head gets no
// pad. Unlike CONV_EXPOSE(x) it leaves every variable in its register.
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
#define LOOP_UNROTATED() if (0) { __asm nop }
#else
#define LOOP_UNROTATED()
#endif
// MATCH_VOLATILE: `volatile` used only where it is the only form found that reproduces the game's code
// (docs/RULES.md POLICY 2026-10-17: a documented exception like hand asm; each use carries a comment saying
// why / which forms were tried). A PC build may define it empty.
#ifndef MATCH_VOLATILE
#define MATCH_VOLATILE volatile
#endif
#define CONV_ALIGN_NEED()  { double conv_align_need_ = 0.0; (void)conv_align_need_; }
#define CONV_ALIGN_OBJ()   { CVec2 conv_align_obj_(0.0f, 0.0f); (void)conv_align_obj_; }
#define CONV_ALIGN16_OBJ() { CVec4 conv_align16_obj_; (void)conv_align16_obj_; }

#endif
