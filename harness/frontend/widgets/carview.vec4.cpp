// CMatrix::Rotation (0x11900) and CMatrix::GetQuat (0x11B10): called out of line by 0xC07E0. The
// game's Rotation calls the out-of-line Normalise (0x11640), so its return slot stays on the stack
// and the axis arrives in EAX: no inlining while the header bodies are compiled.
#pragma inline_depth(0)
#include "../../../src/core/vec4.cpp"
