// Opaque stand-ins for the d3d8ltcg.lib calls InitCubeProbe (0x40B90) makes, so the TU links
// next to the d3d.standins.cpp set. 0x40B90 itself only compares against the real library
// (scratch: build/agent_p205_rend/water.drv.cpp links d3d8ltcg.lib; see the report p205_rend).
#include <xtl.h>

static void (*volatile g_cubeHook)();
static volatile DWORD g_cubeSink;

D3DTexture *WINAPI D3DDevice_CreateTexture2(DWORD Width, DWORD Height, DWORD Depth, DWORD Levels,
                                            DWORD Usage, D3DFORMAT Format, D3DRESOURCETYPE D3DType)
{
    g_cubeSink = Width + Height + Depth + Levels + Usage + Format + D3DType;
    g_cubeHook();
    return (D3DTexture *)g_cubeSink;
}
D3DSurface *WINAPI D3DDevice_CreateSurface2(DWORD Width, DWORD Height, DWORD Usage, D3DFORMAT Format)
{
    g_cubeSink = Width + Height + Usage + Format;
    g_cubeHook();
    return (D3DSurface *)g_cubeSink;
}
D3DSurface *WINAPI D3DCubeTexture_GetCubeMapSurface2(D3DCubeTexture *pThis, D3DCUBEMAP_FACES FaceType, UINT Level)
{
    g_cubeSink = (DWORD)pThis + FaceType + Level;
    g_cubeHook();
    return (D3DSurface *)g_cubeSink;
}
void WINAPI D3DSurface_LockRect(D3DSurface *pThis, D3DLOCKED_RECT *pLockedRect, CONST RECT *pRect, DWORD Flags)
{
    g_cubeSink = (DWORD)pThis + (DWORD)pRect + Flags;
    g_cubeHook();
    pLockedRect->pBits = (void *)g_cubeSink;
    pLockedRect->Pitch = 0x200;
}
