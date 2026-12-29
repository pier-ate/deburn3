// PC port: RenderWare's functions under the other names that the game's code calls them by. The functions themselves are
// src/renderware/, compiled as it is (tools/portbuild.py; docs/research/pc-port.md "RenderWare").
#include <port/interp.h>

typedef struct RwCamera RwCamera;
extern "C" RwCamera *RwCameraShowRaster(RwCamera *camera, void *dev, unsigned flags);   // 0x001D9420

// The engine's block (rwcore.h: rwEngineInstance), for tools/portdata.py: at its Xbox address, where the game reads its
// current camera and its memory functions under names of its own (g_glowViewBlock, g_onlineAlloc, g_onlineFree).
extern "C" unsigned char rwEngineInstance[];   // 0x007592A0

#pragma comment(linker, "/alternatename:?RwObjectRelease@@YAXH@Z=_RwCameraEndUpdate")          // 0x001D9280
#pragma comment(linker, "/alternatename:_LightDraw=_RwXbDrawIndexedPrimitive")                 // 0x001D7D10
#pragma comment(linker, "/alternatename:_RwXbDrawPrim=_RwXbDrawPrimitive")                     // 0x001D7D30
#pragma comment(linker, "/alternatename:_RwXbDrawWithState=_RwXbDrawPrimitiveUP")              // 0x001D7D50
#pragma comment(linker, "/alternatename:_RwEngineFunc_1DADC0=_RwEngineClose")                  // 0x001DADC0
#pragma comment(linker, "/alternatename:_RwEngineFunc_1DAE20=_RwEngineTerm")                   // 0x001DAE20
#pragma comment(linker, "/alternatename:_RwEngineFunc_1DD310=_RwFrameSetStaticPluginsSize")    // 0x001DD310
#pragma comment(linker, "/alternatename:_RwEngineFunc_1ED200=_RpWorldPluginAttach")            // 0x001ED200

#pragma comment(linker, "/alternatename:_GetOnlineMemHooks=_RwOsGetMemoryInterface")           // 0x001E0E00

// Functions that src/renderware/ only declares (`// EXTERN: 0x..`): the console's linker kept one function for all that have the
// same code. The same code here.
extern "C" {
// 0x001F09B0 and 0x001ED3B0: the bodies of the worlds' and the atomics' function
#pragma comment(linker, "/alternatename:__rpWriteAtomicRights=__rpWriteWorldRights")
#pragma comment(linker, "/alternatename:__rpSizeWorldRights=__rpSizeAtomicRights")
// 0x002087B0: returns the first argument
int _rwerror(int code, ...) { return code; }
void *ClumpDeInitObjectExt(void *object, int, int) { return object; }
void *WorldCopyAtomicExt(void *dst, const void *, int, int) { return dst; }
void *WorldDeInitClumpExt(void *object, int, int) { return object; }
// 0x001E8760: returns 1
int _rwPipeAttach() { return 1; }
int _rpCreatePlatformMaterialPipelines() { return 1; }
// 0x00020CD0: does nothing
void _rwPipeInitForCamera(const RwCamera *) {}
void _rwStringClose() {}
void _rwFileSystemClose() {}
void _rpDestroyPlatformMaterialPipelines() {}
}

// 0x001D9420 too: CB3Game::Update ends its frame here. A PC feature follows the Swap: an interpolated race frame draws its
// extra frames (port/render/interp.cpp; they come back here with PortInterpExtraFrame set).
void RwCameraSetup(int camera, int dev, int flags)
{
    RwCameraShowRaster((RwCamera *)camera, (void *)dev, (unsigned)flags);
    if (!PortInterpExtraFrame())
        PortInterpAfterShow(camera, dev, flags);
}
