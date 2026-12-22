// (h9b) The D3D functions come from the real d3d8ltcg.lib (HARNESS-LINK in skids.drv.cpp).
// As in the full program, where RenderWare's native code calls these and writes the dirty flags
// (config/ltcgfull_native_refs.txt): they keep their declared conventions.
#include <xtl.h>

namespace D3D {
volatile DWORD *WINAPI MakeRequestedSpace(DWORD minimum, DWORD requested);
}
extern "C" DWORD D3D__DirtyFlags;
void *volatile g_keepD3D[] = {
    (void *)&D3D__DirtyFlags, (void *)&D3D::MakeRequestedSpace, (void *)D3DDevice_SetTransform,
    (void *)D3DDevice_SetVertexShader, (void *)D3DDevice_SetPixelShader, (void *)D3DDevice_SetTexture,
};
