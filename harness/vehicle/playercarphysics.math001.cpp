// playercarphysics extra (esc678): the REAL src/cg1/math/intersection.cpp, for WalkMesh 0x1AFF70 (four stack
// arguments, ret 0x10), which only READS the sphere it is handed. The old stand-in passed the pointer to an
// opaque call, so the caller's CVec4 q escaped (CVehicle::CacheWorldTriangles 0x11BC60: `add eax,0x30` scheduled after
// the q.z load; subscan: alone 32, + cg1/math/intersection 21; esc673 ptrescape class).
// HARNESS-LINK: /FORCE:UNRESOLVED
// ClipTriangleAabb stays the harness's own (case8.obj): this TU's copy is renamed out of the way (LNK2005
// otherwise). esc691: IntersectSegmentTriangle 0x1B2230 is the real one too (PCR_SEGTRI_REAL in
// playercarphysics.standins.cpp disables the stand-in, which stored seg / v0 into sinks: ptrescape g=T o=K).
#define ClipTriangleAabb ClipTriangleAabb_m1_unused
#define OWN_g_nearRampKinds            // (b6x) config/inobject_keep.txt
#define OWN_g_fe_5A3759
#define OWN_g_hudShowIcon
#define OWN_g_onlineCoOpCrash
#define OWN_g_onlineCompCrash
#include "../../src/cg1/math/intersection.cpp"
