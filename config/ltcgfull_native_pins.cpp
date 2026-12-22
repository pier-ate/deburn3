// (w5d) Native references to d3d8ltcg.lib functions whose C++ decoration config/ltcgfull_native_refs.txt cannot
// declare from C. tools/ltcgfull.py compiles this file WITHOUT /GL (a native object, like RenderWare's) and links it
// next to the CIL libraries, so the referenced functions keep their declared convention exactly as in the game.
//
// D3D::MakeRequestedSpace 0x3518E0 (`?MakeRequestedSpace@D3D@@YGPCKKK@Z`): the game calls it stdcall (both sizes
// pushed, ret 8) from 107 sites although only CIL code calls it; whole-program LTCG gave it the first size in EAX
// (every inline D3DDevice_Begin / SetVertexData expansion then differs: RenderBloom 0x3E520 1211 -> 969).
// The return type must be `volatile unsigned long *` (decoration `PCK`), else the reference names another symbol.
//
// `vector constructor iterator' 0x11000 (??_H): the game's native code calls it (0x24E206 and on), so it keeps
// stdcall (pointer, size, count, constructor pushed, ret 0x10). Without a native caller LTCG passes count and pointer
// in registers or expands it (h8b: 0x4AE40 153 -> 31, 0x33130 142 -> 25 with this). The compiler generates the
// reference itself, from a local array of a class with a constructor, as in harness/render/render_006.vctor.nogl.cpp.
#pragma inline_depth(0)
struct SVctorPin { int a; SVctorPin() { a = 0; } };
void *volatile b3_ltcgfull_vctor_sink;
void b3_ltcgfull_vctor_pin()
{
    SVctorPin p[3];
    b3_ltcgfull_vctor_sink = p;
}
#pragma inline_depth()

namespace D3D {
volatile unsigned long *__stdcall MakeRequestedSpace(unsigned long, unsigned long);
}

extern void *const b3_ltcgfull_native_pins[];   // `const` has internal linkage in C++ without the extern
void *const b3_ltcgfull_native_pins[] = {
    (void *)&D3D::MakeRequestedSpace,
};
