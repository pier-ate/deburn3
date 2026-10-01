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
//
// None of them emits an instruction. Put them at the top of the function body.
#ifndef CONV_H
#define CONV_H

#define CONV_STACK(x)      { const void *conv_pin_##x = (const void *)&(x); (void)conv_pin_##x; }
#define CONV_STACK_THIS()  if (0) { __asm mov eax, this }
#define CONV_STACK_ASM(x)  if (0) { __asm mov eax, x }

#endif
