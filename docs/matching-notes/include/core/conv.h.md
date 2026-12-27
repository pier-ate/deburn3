# Matching notes: include/core/conv.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Calling-convention shaping for VC 7.1 /GL + /LTCG (see docs/research/ltcg-conventions.md).

Under LTCG a function's custom convention is an output of its own register allocation: each
parameter arrives where the allocator homes it at entry. These macros change where a parameter is
homed without changing the code the function emits.

  CONV_STACK(param)   keep `param` on the stack (callee loads it from [esp+N]). Taking the address
                      into a named local makes it address-taken; the local itself is optimised away.
  CONV_STACK_THIS()   keep `this` on the stack (member functions; ret N still pops it). Dead inline
                      asm that names `this` homes it in memory; the asm itself is removed.
  CONV_STACK_ASM(p)   the same trick for any parameter (when CONV_STACK can't be used, e.g. a
                      reference parameter whose referent you don't want to pin).
  CONV_EXPOSE(local)  make a local (or param) address-exposed in THIS function only, with no code: a dead
                      `__asm lea eax, local`. Use it when the game keeps an inline ctor's dead stores
                      (overwritten later in the same block) that sibling functions drop: the original
                      exposed that local there, not through the callee (esc417/esc419: CSoundParams in
                      AmbientLoopStartSkid 0x142CD0). Not the same as CONV_STACK_ASM(local.member), which
                      asm-reads a value and changes more than the exposure.
  CONV_EXPOSE_BYTE(b) the same for a bool/char the game keeps in one byte of a stack slot with dead stores:
                      a dead `__asm mov al, b` (CONV_EXPOSE's `lea` gives the value a dword slot of its own).
                      Put it on the variable that is itself tested (f10c: 0x1CCED0 76 -> 14, 0x145F60).

  CONV_ALIGN_NEED()   the original held an 8-byte-aligned temporary (a double or CVec2) that the optimiser
                      deleted: the function still counts as needing an aligned stack, so its callers
                      pad their pushes to keep esp 8-aligned at the call (R7b in ltcg-conventions.md;
                      `python tools/alignscan.py 0x<caller> --callers` shows the pad). A deleted double
                      never adds an `and esp` of its own.
  CONV_ALIGN_OBJ()    the original held a CVec2 the optimiser deleted entirely (no slot left): a dead named
                      CVec2 counts as the function's *own* aligned object, so a not-aligned-entry function
                      realigns (`push ebp; mov ebp,esp; and esp,-8`, no local) where CONV_ALIGN_NEED (a
                      double) does not (esc34: 0x1C8C10 CRenderTarget::Create, 0x156400 main with three W
                      callees). Needs core/vec2.h at the use site.
  CONV_ALIGN16_OBJ()  the same with a dead CVec4 (16-class): the function realigns `and esp,-16`. Put it in a
                      static inline helper that CALLS NOTHING to keep the caller's `and esp,-16` without the
                      R11 / esc43 restriction on its callees (EBX-direct callee params stay in EBX); in the
                      caller's own body it re-homes them on the stack (0x86F70 C_vt_003AC06C::Show, match_m22).
                      Needs core/vec4.h at the use site.
  CONV_DECLARED(fn)   `fn` keeps its DECLARED calling convention, as if its address were taken, with no code and no
                      data: a dead `__asm mov eax, offset fn`. For a function the game calls with the plain
                      convention (this=ECX, arguments pushed) where our register allocation picks another one
                      (i9t: SDebugWallBuffer::GatherWalls 0x1AB820, this in EAX in our link; its caller 0x117870
                      matches there with it). Works from the function's own body.

None of them emits an instruction. Put them at the top of the function body.

BLOCK_BORDER(name): an assembler label without an instruction (m6c). The compiler keeps a block border there, which every
C++ form tried loses or pays for with a compare: nothing is scheduled across it, and the pops of the calls in front of it
are not merged with later ones (0x4E450, 0x1C8F70). Only for a function that matches with it; `name` once per function;
not in an inlined helper, and never the target of a goto (that switches the optimizer off for the function).

LOOP_UNROTATED(): dead asm without an operand, first statement of a loop body (m12s, 0x175190). It keeps VC7 from moving the
loop's test to the bottom, so the code in front of the loop and its copy at the end are joined late and the loop head gets no
pad. Unlike CONV_EXPOSE(x) it leaves every variable in its register.
