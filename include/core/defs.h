// Core definitions shared by every game source file.
#ifndef CORE_DEFS_H
#define CORE_DEFS_H

// HEADER_INLINE(declaration)
//
// Marks where the separate copy of an inline function of a header sits in the game. Most places expand
// such a function; a few big callers call a copy instead, which the linker puts in front of the functions
// of the first file that uses it (ltcg-matching.md "Header inline functions").
//
// The function is defined in the header; its address stands in that src/ file, directly above one of
// these markers (it expands to nothing):
//
//     // FUNCTION: 0x00011540 ?GetX@CVec4@@
//     HEADER_INLINE(float CVec4::GetX() const)
#define HEADER_INLINE(decl)

// 64-bit identifier: a short name packed as a base-40 number (docs/research/subsystems.md section 5.7).
// Used for states, vehicles, sounds and unlockables.
typedef unsigned __int64 CgsID;

#endif
