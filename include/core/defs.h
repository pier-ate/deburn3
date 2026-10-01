// Core definitions shared by every game source file.
#ifndef CORE_DEFS_H
#define CORE_DEFS_H

// HEADER_INLINE(declaration)
//
// Marks where the out-of-line copy of a header inline function sits in the binary. VC 7.1 /Ob1
// inlines `inline` functions (including ones containing __asm) at most call sites, but a caller
// that runs out of inlining budget calls an out-of-line COMDAT copy instead. Under /LTCG that
// copy is placed in the *first module in link order that uses the function*, at the header's
// textual position (before the module's own functions), and it still gets an LTCG custom
// calling convention. See docs/research/pilot-core.md.
//
// The function is defined in the header; the annotation lives in the src/ file of the owning
// module, directly above one of these markers (it expands to nothing):
//
//     // FUNCTION: 0x00011540 ?GetX@CVec4@@
//     HEADER_INLINE(float CVec4::GetX() const)
#define HEADER_INLINE(decl)

// 64-bit hashed identifier (base-40 names; subsystems.md section 5.7): states, vehicles, sounds,
// unlockables. One typedef for what several headers declared on their own.
typedef unsigned __int64 CgsID;

#endif
