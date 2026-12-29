// Macros that make the compiler treat a function, a variable or a block as the game's compiler run did (CONV: calling
// convention). None of them changes what the game does, only which registers, stack places and order of reads and stores the
// compiler chooses. Somebody who only reads the code can skip them; other compilers can define them all empty.
//
// Why they exist: the game was built with whole-program optimisation (/GL, /LTCG). The compiler then chooses for every
// function in which registers its parameters arrive, and that choice depends on things that leave no other trace in the
// code, such as a local variable that was optimised away. Where our source gives another choice, one of these macros
// supplies the missing trace: it takes the variable's address and throws it away, or names the variable in an assembler line
// behind `if (0)`. Nothing of it is executed, but the compiler has seen it. The rules are in docs/research/ltcg-conventions.md.
// A CONV_ macro stands at the top of the function body, or for a local right behind its declaration.
//
// Where a parameter or a local lives:
//   CONV_STACK(param)   the parameter is passed on the stack instead of in a register (its address is taken once).
//   CONV_STACK_THIS()   the same for `this`.
//   CONV_STACK_ASM(p)   the same for a parameter that CONV_STACK cannot take, e.g. a reference.
//   CONV_EXPOSE(local)  the compiler believes that the variable's address is known elsewhere, so it keeps every store to
//                       it. For a function in which the game keeps the stores of an inlined constructor although they
//                       are overwritten at once. It does not read the value, as CONV_STACK_ASM does.
//   CONV_EXPOSE_BYTE(b) the same for a bool or char, which keeps its single byte on the stack. Use it on the variable
//                       that is tested.
//   CONV_DECLARED(fn)   `fn` keeps its declared calling convention (`this` in ECX, arguments on the stack), as if its
//                       address were stored somewhere. It can stand in the body of `fn` itself.
//
// How the stack is aligned (they stand for an aligned temporary that the optimiser removed from the original):
//   CONV_ALIGN_NEED()   the callers keep the stack 8-byte aligned when they call this function.
//   CONV_ALIGN_OBJ()    the function aligns its own stack to 8 bytes (`and esp,-8`). Needs core/vec2.h.
//   CONV_ALIGN16_OBJ()  the function aligns its own stack to 16 bytes (`and esp,-16`). Needs core/vec4.h. Inside a static
//                       inline helper that calls nothing, it aligns the caller without moving the arguments which the
//                       caller's own callees expect in registers.
//
// Below: BLOCK_BORDER, LOOP_UNROTATED and MATCH_VOLATILE.
#ifndef CONV_H
#define CONV_H

#define CONV_STACK(x)      { const void *conv_pin_##x = (const void *)&(x); (void)conv_pin_##x; }
#if defined(_M_IX86)
#define CONV_STACK_THIS()  if (0) { __asm mov eax, this }
#define CONV_STACK_ASM(x)  if (0) { __asm mov eax, x }
#define CONV_EXPOSE(x)     if (0) { __asm lea eax, x }
#define CONV_EXPOSE_BYTE(x) if (0) { __asm mov al, x }
#else
#define CONV_STACK_THIS()                   // only the x86 calling convention needs these
#define CONV_STACK_ASM(x)
#define CONV_EXPOSE(x)
#define CONV_EXPOSE_BYTE(x)
#endif
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
#define CONV_DECLARED(fn)  if (0) { __asm mov eax, offset fn }
#else
#define CONV_DECLARED(fn)
#endif
// BLOCK_BORDER(name): the compiler moves no instruction across this point and does not join the stack clean-up of the calls
// before it with later ones. It is a label without an instruction. Needed where the game keeps such a border and no C++ form
// gives one. `name` once per function; not in an inlined helper; never the target of a goto (that switches the optimiser off).
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
#define BLOCK_BORDER(name) __asm { name: }
#else
#define BLOCK_BORDER(name)
#endif
// LOOP_UNROTATED(): first statement of a loop body. The loop's test stays at the top, where the compiler would otherwise move
// it to the bottom, and the loop's start is not aligned with padding. Needed where the game's loop has that shape.
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
#define LOOP_UNROTATED() if (0) { __asm nop }
#else
#define LOOP_UNROTATED()
#endif
// MATCH_VOLATILE: `volatile` that is there only for the game's code (a value read or stored more often than needed), not
// because anything else changes the variable. Only where no other form was found (docs/RULES.md); each use says why.
#ifndef MATCH_VOLATILE
#define MATCH_VOLATILE volatile
#endif
#define CONV_ALIGN_NEED()  { double conv_align_need_ = 0.0; (void)conv_align_need_; }
#define CONV_ALIGN_OBJ()   { CVec2 conv_align_obj_(0.0f, 0.0f); (void)conv_align_obj_; }
#define CONV_ALIGN16_OBJ() { CVec4 conv_align16_obj_; (void)conv_align16_obj_; }

#endif
