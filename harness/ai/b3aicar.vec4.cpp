// Out-of-line CVec4/CMatrix copies (Normalise 0x11640, Rotation 0x11900) and TransformPoint 0x13CA0 as real
// callees of Func_170B30 (the game calls them out of line).
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
#include "../../src/app/mathcopies.cpp"

// A second Rotation caller with a variable axis (as in the game's other users): the callee's convention is
// chosen from all callers.
static CMatrix g_rotOut;
extern "C" __declspec(dllexport) void HarnessRotUser(const CVec4 *a, float f) { g_rotOut = CMatrix::Rotation(*a, f); }
