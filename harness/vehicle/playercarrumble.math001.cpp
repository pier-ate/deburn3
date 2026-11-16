// playercarrumble extra (esc678): the REAL src/cg1/math/math_001.cpp, for WalkMesh 0x1AFF70 (four stack
// arguments, ret 0x10), which only READS the sphere it is handed. The old stand-in passed the pointer to an
// opaque call, so the caller's CVec4 q escaped (CVehicle::Func_11BC60 0x11BC60: `add eax,0x30` scheduled after
// the q.z load; subscan: alone 32, + cg1/math/math_001 21; esc673 ptrescape class).
// HARNESS-LINK: /FORCE:UNRESOLVED
// IntersectSegmentTriangle and ClipTriangleAabb stay the harness's own (case8.obj): this TU's copies are
// renamed out of the way (LNK2005 otherwise).
#define IntersectSegmentTriangle IntersectSegmentTriangle_m1_unused
#define ClipTriangleAabb ClipTriangleAabb_m1_unused
#include "../../src/cg1/math/math_001.cpp"
