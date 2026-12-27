// Get(v.x) is v.x: a float read through a function, the counterpart of CVec4::GetX() .. GetW() (core/vec4.h) for CVec2
// components and plain float members. The compiler keeps the written order of a sum or product of such results, which some
// of the game's code needs. In a header of its own: one more inline function in core/vec2.h or core/maths.h can change the
// code of files that never use it.
#ifndef CORE_BYVAL_H
#define CORE_BYVAL_H

static __forceinline float Get(const float &f) { return f; }

#endif
