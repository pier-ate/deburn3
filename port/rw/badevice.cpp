// PC port: RenderWare src/badevice.c -- engine start-up and shutdown.
//
//   RwEngineInit   memory, strings, files, plugin registries, the core modules (as engine plugins)  -> INITED
//   RwEngineOpen   the device: register its function table, open it with the video mode            -> OPENED
//   RwEngineStart  the device starts (D3D device), then every engine plugin's open function         -> STARTED
//   RwEngineStop / RwEngineClose / RwEngineTerm undo them in reverse.
//
// The game's declarations (src/render/graphicsmgr.cpp) give some of these other names, and one wrong one: its
// "RwEngineOpen" is the Xbox driver's default-video-mode query (0x001DD490, driver/xbox/xbdevice.cpp) and the real
// RwEngineOpen (0x001DB150) is its "RwEngineFunc_1DB150". The game-named entry points at the end of this file
// forward to the RenderWare ones.
#include "rwport.h"

// The engine instance block: RwGlobals, then the module globals. The game reads fields of it under its own names
// (g_glowViewBlock = curCamera, g_onlineAlloc / g_onlineFree = memoryFuncs.rwmalloc / rwfree).
extern "C" RwUInt8 RwEngineBlock[0x4000];   // RW 0x007592A0
RwGlobals *RwEngineInstance = (RwGlobals *)RwEngineBlock;

extern RwInt32 s_deviceOpenCount;   // RW 0x0041AACC

// RW 0x001DAC30
RwInt32 _rwDeviceOpenCount() { return s_deviceOpenCount; }

// RW 0x001DAC40 RwEngineRegisterPlugin
extern "C" RwInt32 RwEngineRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor initCB,
                                          RwPluginObjectDestructor termCB)
{
    return _rwPluginRegistryAddPlugin(&engineTKList, size, pluginID, initCB, termCB, 0);
}

// The core modules (each file's open / close).
void *_rwErrorOpen(void *, RwInt32, RwInt32);
void *_rwErrorClose(void *, RwInt32, RwInt32);
void *_rwVectorOpen(void *, RwInt32, RwInt32);
void *_rwVectorClose(void *, RwInt32, RwInt32);
void *_rwStringModuleOpen(void *, RwInt32, RwInt32);
void *_rwStringModuleClose(void *, RwInt32, RwInt32);
void *_rwMatrixOpen(void *, RwInt32, RwInt32);
void *_rwMatrixClose(void *, RwInt32, RwInt32);
void *_rwFrameOpen(void *, RwInt32, RwInt32);
void *_rwFrameClose(void *, RwInt32, RwInt32);
void *_rwStreamModuleOpen(void *, RwInt32, RwInt32);
void *_rwStreamModuleClose(void *, RwInt32, RwInt32);
void *_rwCameraOpen(void *, RwInt32, RwInt32);
void *_rwCameraClose(void *, RwInt32, RwInt32);
void *_rwImageOpen(void *, RwInt32, RwInt32);
void *_rwImageClose(void *, RwInt32, RwInt32);
void *_rwRasterOpen(void *, RwInt32, RwInt32);
void *_rwRasterClose(void *, RwInt32, RwInt32);
void *_rwTextureOpen(void *, RwInt32, RwInt32);
void *_rwTextureClose(void *, RwInt32, RwInt32);
void *_rwPipeOpen(void *, RwInt32, RwInt32);
void *_rwPipeClose(void *, RwInt32, RwInt32);
void *_rwModule412Open(void *, RwInt32, RwInt32);
void *_rwModule412Close(void *, RwInt32, RwInt32);
void *_rwIm3DOpen(void *, RwInt32, RwInt32);
void *_rwIm3DClose(void *, RwInt32, RwInt32);
void *_rwResourcesOpen(void *, RwInt32, RwInt32);
void *_rwResourcesClose(void *, RwInt32, RwInt32);
RwBool _rwXbRasterPluginAttach();   // driver/xbox/xbraster.cpp
void _rwMemorySelectFreeListFunctions(RwBool useFreeLists);
RwBool _rwImageSetGamma(RwReal gamma);

// RW 0x001DAE60: attach the core modules to the engine (order = open order in RwEngineStart)
static RwBool AttachCoreModules()
{
    RwInt32 r = 0;
    r |= _rwPluginRegistryAddPlugin(&engineTKList, 8, 0x40F, _rwErrorOpen, _rwErrorClose, 0);
    r |= _rwPluginRegistryAddPlugin(&engineTKList, 0x18, 0x401, _rwVectorOpen, _rwVectorClose, 0);
    r |= _rwPluginRegistryAddPlugin(&engineTKList, 0, 0x40D, _rwStringModuleOpen, _rwStringModuleClose, 0);
    r |= _rwPluginRegistryAddPlugin(&engineTKList, 0x18, 0x402, _rwMatrixOpen, _rwMatrixClose, 0);
    r |= _rwPluginRegistryAddPlugin(&engineTKList, 4, 0x403, _rwFrameOpen, _rwFrameClose, 0);
    r |= _rwPluginRegistryAddPlugin(&engineTKList, 4, 0x404, _rwStreamModuleOpen, _rwStreamModuleClose, 0);
    r |= _rwPluginRegistryAddPlugin(&engineTKList, 4, 0x405, _rwCameraOpen, _rwCameraClose, 0);
    r |= _rwPluginRegistryAddPlugin(&engineTKList, 0x220, 0x406, _rwImageOpen, _rwImageClose, 0);
    r |= _rwPluginRegistryAddPlugin(&engineTKList, 100, 0x407, _rwRasterOpen, _rwRasterClose, 0);
    r |= _rwPluginRegistryAddPlugin(&engineTKList, 0x34, 0x408, _rwTextureOpen, _rwTextureClose, 0);
    r |= _rwPluginRegistryAddPlugin(&engineTKList, 0x60, 0x409, _rwPipeOpen, _rwPipeClose, 0);
    r |= _rwPluginRegistryAddPlugin(&engineTKList, 4, 0x412, _rwModule412Open, _rwModule412Close, 0);
    // RW 0x001E8760: an attach hook of the p2 pipeline that does nothing in this build (returns TRUE)
    r |= _rwPluginRegistryAddPlugin(&engineTKList, 0x74, 0x40A, _rwIm3DOpen, _rwIm3DClose, 0);
    r |= _rwPluginRegistryAddPlugin(&engineTKList, 0x28, 0x40B, _rwResourcesOpen, _rwResourcesClose, 0);
    return r >= 0;
}

// RW 0x001DB200 RwEngineInit
extern "C" RwBool RwEngineInitImpl(const RwMemoryFunctions *memFuncs, RwUInt32 initFlags, RwUInt32 resArenaSize)
{
    // bit 0 (rwENGINEINITNOFREELISTS; the game passes it): every free-list entry is its own allocation
    RwBool useFreeLists = (initFlags & 1) == 0;
    _rwMemorySelectFreeListFunctions(useFreeLists);
    _rwFreeListEnable(useFreeLists);
    RWSRCGLOBAL(resArenaInitSize) = resArenaSize;
    if (RWSRCGLOBAL(engineStatus) != rwENGINESTATUSIDLE)
        return 0;
    if (_rwStringOpen()) {
        if (_rwMemoryOpen(memFuncs)) {
            if (_rwFileSystemOpen()) {
                if (_rwPluginRegistryOpen()) {
                    if (AttachCoreModules() && _rwXbRasterPluginAttach()) {
                        RWSRCGLOBAL(engineStatus) = rwENGINESTATUSINITED;
                        return 1;
                    }
                    _rwPluginRegistryClose();
                }
                // _rwFileSystemClose: nothing to undo
            }
            _rwMemoryClose();
        }
        // _rwStringClose: nothing to undo
    }
    return 0;
}

// RW 0x001DB090: register the device, open it, fetch its standard functions
static RwBool DeviceOpen(RwDevice *device, void *openParams)
{
    if (!device->fpSystem(rwDEVICESYSTEMREGISTER, &RWSRCGLOBAL(dOpenDevice), &RWSRCGLOBAL(memoryFuncs), 0))
        RWERROR(0x18);   // E_RW_DEVICEERROR
    if (!RWSRCGLOBAL(dOpenDevice).fpSystem(rwDEVICESYSTEMOPEN, 0, openParams, 0)) {
        RWERROR(0x18);
        return 0;
    }
    if (!RWSRCGLOBAL(dOpenDevice).fpSystem(rwDEVICESYSTEMSTANDARDS, RWSRCGLOBAL(stdFunc), 0,
                                           rwSTANDARDNUMOFSTANDARD))
        RWERROR(0x18);
    s_deviceOpenCount++;
    return 1;
}

// RW 0x001DB150 RwEngineOpen(RwEngineOpenParams *): the game passes {RwXbVideoMode *}
extern "C" RwBool RwEngineOpenImpl(void *openParams)
{
    if (RWSRCGLOBAL(engineStatus) != rwENGINESTATUSINITED) {
        RWERROR(0x80000001);   // E_RW_BADENGINESTATE
        return 0;
    }
    if (!openParams) {
        RWERROR(0x80000016);   // E_RW_NULLP
        return 0;
    }
    RwDevice *device = _rwDeviceGetHandle();
    RwBool ok = 0;
    if (device) {
        ok = DeviceOpen(device, openParams);
        if (ok)
            RWSRCGLOBAL(engineStatus) = rwENGINESTATUSOPENED;
    }
    return ok;
}

// RW 0x001DACF0 RwEngineStart
extern "C" RwBool RwEngineStart(void)
{
    if (!RWSRCGLOBAL(dOpenDevice).fpSystem(rwDEVICESYSTEMSTART, 0, 0, 0)) {
        RWERROR(0x18);
        return 0;
    }
    if (_rwPluginRegistryInitObject(&engineTKList, RwEngineInstance)) {
        _rwImageSetGamma(RWSRCGLOBAL(dOpenDevice).gammaCorrection);
        RWSRCGLOBAL(dOpenDevice).fpSystem(rwDEVICESYSTEMFINALIZESTART, 0, 0, 0);
        RWSRCGLOBAL(engineStatus) = rwENGINESTATUSSTARTED;
        return 1;
    }
    if (!RWSRCGLOBAL(dOpenDevice).fpSystem(rwDEVICESYSTEMSTOP, 0, 0, 0))
        RWERROR(0x18);
    return 0;
}

// RW 0x001DAC70 RwEngineStop
extern "C" RwBool RwEngineStop(void)
{
    RWSRCGLOBAL(dOpenDevice).fpSystem(rwDEVICESYSTEMINITIATESTOP, 0, 0, 0);
    _rwPluginRegistryDeInitObject(&engineTKList, RwEngineInstance);
    RwBool ok = RWSRCGLOBAL(dOpenDevice).fpSystem(rwDEVICESYSTEMSTOP, 0, 0, 0);
    if (!ok) {
        RWERROR(0x18);
        return 0;
    }
    RWSRCGLOBAL(engineStatus) = rwENGINESTATUSOPENED;
    return ok;
}

// RW 0x001DADC0 RwEngineClose
extern "C" RwBool RwEngineClose(void)
{
    RwBool ok = RWSRCGLOBAL(dOpenDevice).fpSystem(rwDEVICESYSTEMCLOSE, 0, 0, 0);
    if (!ok) {
        RWERROR(0x18);
        return 0;
    }
    s_deviceOpenCount--;
    RWSRCGLOBAL(engineStatus) = rwENGINESTATUSINITED;
    return ok;
}

// RW 0x001DAE20 RwEngineTerm
extern "C" RwBool RwEngineTerm(void)
{
    RwBool idle = s_deviceOpenCount == 0;
    if (idle) {
        _rwPluginRegistryClose();
        _rwMemoryClose();
        RWSRCGLOBAL(engineStatus) = rwENGINESTATUSIDLE;
    }
    return idle;
}

// ---- the game's names for these entry points (src/render/graphicsmgr.cpp) ----
RwBool _rwPluginRegistrySetStaticPluginsSize(RwPluginRegistry *reg, RwInt32 size);
RwBool RpWorldPluginAttach();                                  // world/baworld.cpp
void _rwXbVideoModeDefault(void *mode);                        // driver/xbox/xbdevice.cpp

extern "C" {
int RwEngineInit(void *memFuncs, unsigned flags, unsigned resArenaSize)
{
    return RwEngineInitImpl((const RwMemoryFunctions *)memFuncs, flags, resArenaSize);
}
// RW 0x001DD310 RwFrameSetStaticPluginsSize (the size rounded up to 16)
void RwEngineFunc_1DD310(int size) { _rwPluginRegistrySetStaticPluginsSize(&frameTKList, (size + 15) & ~15); }
// RW 0x001ED200 RpWorldPluginAttach
void RwEngineFunc_1ED200() { RpWorldPluginAttach(); }
// RW 0x001DD490: the game's "RwEngineOpen" fills a video mode with the display's first mode
int RwEngineOpen(void *openParams)
{
    _rwXbVideoModeDefault(openParams);
    return 1;
}
int RwEngineFunc_1DB150(void *startParams) { return RwEngineOpenImpl(startParams); }
void RwEngineFunc_1DADC0() { RwEngineClose(); }
void RwEngineFunc_1DAE20() { RwEngineTerm(); }
}
