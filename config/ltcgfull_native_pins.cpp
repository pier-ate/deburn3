// (w5d) Native references to d3d8ltcg.lib functions whose C++ decoration config/ltcgfull_native_refs.txt cannot
// declare from C. tools/ltcgfull.py compiles this file WITHOUT /GL (a native object, like RenderWare's) and links it
// next to the CIL libraries, so the referenced functions keep their declared convention exactly as in the game.
//
// D3D::MakeRequestedSpace 0x3518E0 (`?MakeRequestedSpace@D3D@@YGPCKKK@Z`): the game calls it stdcall (both sizes
// pushed, ret 8) from 107 sites although only CIL code calls it; whole-program LTCG gave it the first size in EAX
// (every inline D3DDevice_Begin / SetVertexData expansion then differs: RenderBloom 0x3E520 1211 -> 969).
// The return type must be `volatile unsigned long *` (decoration `PCK`), else the reference names another symbol.
namespace D3D {
volatile unsigned long *__stdcall MakeRequestedSpace(unsigned long, unsigned long);
}

extern void *const b3_ltcgfull_native_pins[];   // `const` has internal linkage in C++ without the extern
void *const b3_ltcgfull_native_pins[] = {
    (void *)&D3D::MakeRequestedSpace,
};
