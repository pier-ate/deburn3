// PORT-ALIAS: helper names the race code calls that only the MVP link (B3_MVP) or the original image defines.
// The port builds src/ without B3_MVP, so without these the calls link to traps.
#include "core/vec4.h"
#include "xtl.h"

// 0x13C10, the out-of-line CVec4::Length (corona.cpp defines it under B3_MVP only; camera C_vt_003AA0C4.cpp and
// corona.cpp call it).
float Vec4LengthPlain(const CVec4 &v)
{
    return v.Length();
}

// CVec4::operator- under a plain name (camera C_vt_003AA0C4.cpp: "an alias of CVec4::operator-").
CVec4 __stdcall Vec4NegPlain(const CVec4 &v)
{
    return -v;
}

// 0x1ADA40 RenderStreamCube (debug/entitymgr.cpp), which render/water.cpp calls under its MVP-section name.
class CWorldStream;
void __stdcall RenderStreamCube(CWorldStream *stream);
extern "C" void __stdcall Mvp_RenderStreamCube_1ADA40(void *stream)
{
    RenderStreamCube((CWorldStream *)stream);
}

// 0x34E4E0: D3DDevice_SetScreenSpaceOffset called out of line by render/water.cpp.
void __stdcall SetScreenSpaceOffsetCall(float x, float y)
{
    D3DDevice_SetScreenSpaceOffset(x, y);
}
