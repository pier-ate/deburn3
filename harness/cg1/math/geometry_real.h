// Shared harness extra (esc677): the REAL src/cg1/math/geometry.cpp, for BuildFrustumPlanes 0x1AF280, so its
// callers see the callee the whole-program link gives them (cam=ECX, a 16-aligned EBP frame, both CVec2
// arguments only read). The old per-driver stand-ins (a pinned __fastcall sink + g_fp() + four float stores)
// changed the caller's schedule around the call: Func_166DA0 0x166DA0 scored 31 against the stand-in and 2
// against this body (= its ltcgfull score, esc675 rule 1).
// Include it from an extra case file `harness/<dir>/<tu>.geometry.cpp` and remove the driver's own
// BuildFrustumPlanes definition (LNK2005 names it).
#ifndef HARNESS_CG1_MATH_GEOMETRY_REAL_H
#define HARNESS_CG1_MATH_GEOMETRY_REAL_H

#include "../../../src/cg1/math/geometry.cpp"

#endif
