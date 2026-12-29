/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/badevice.c: the engine: init, open, start and the way back.
 *
 * 3.7 allocates the engine when the device opens; this build keeps it in a static block of 0x4000 bytes, which the registry's
 * maxSizeOfStruct says.
 *
 * Every module of RenderWare is a plugin of the engine: its globals are a part of the engine's block, and RwEngineStart calls its open
 * function. The order for a program is init, register further plugins, open, start.
 */
#include "renderware/rwmodule.h"

// GLOBAL: 0x0036C598
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/badevice.c#1 $";

/* (guess) no code reads it; it stands between this file's $Id and that of bavector.c. The date was probably __DATE__ and __TIME__ */
// GLOBAL: 0x0036C5D4
static const char buildString[] = "\nCore built at Jul 24 2003 06:46:14\n";

// GLOBAL: 0x003C0830
static RwPluginRegistry engineTKList = {sizeof(RwGlobals), sizeof(RwGlobals), rwENGINEBLOCKSIZE, 0, NULL, NULL};
// GLOBAL: 0x0041AACC
static RwInt32 engineInstancesOpened = 0;

#define RWENGINEDEVICE (&RWSRCGLOBAL(dOpenDevice))

/* the free lists' functions without free lists (rwENGINEINITNOFREELISTS), which is how the game starts the engine: every object is a
   block of the heap. The list's alignment is not passed on */
// FUNCTION: 0x001DAC00
static void *MallocWrapper(RwFreeList *fl, RwUInt32 hint)
{
    return RwMalloc(fl->entrySize, hint);
}

// FUNCTION: 0x001DAC10
static RwFreeList *FreeWrapper(RwFreeList *fl, void *pData)
{
    RwFree(pData);
    return fl;
}

static RwBool DeviceSystemRequest(RwDevice *device, RwInt32 option, void *pOut, void *pInOut, RwInt32 nIn)
{
    RwBool result = device->fpSystem(option, pOut, pInOut, nIn);

    if (!result) {
        RWERROR((E_RW_DEVICEERROR, option));
    }
    return result;
}

// FUNCTION: 0x001DAC30
RwInt32 _rwGetNumEngineInstances(void)
{
    return engineInstancesOpened;
}

// FUNCTION: 0x001DAC40
RwInt32 RwEngineRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor initCB, RwPluginObjectDestructor termCB)
{
    return _rwPluginRegistryAddPlugin(&engineTKList, size, pluginID, initCB, termCB, NULL);
}

// FUNCTION: 0x001DAC70
RwBool RwEngineStop(void)
{
    RwBool result;

    RWENGINEDEVICE->fpSystem(rwDEVICESYSTEMINITIATESTOP, NULL, NULL, 0);
    _rwPluginRegistryDeInitObject(&engineTKList, RwEngineInstance);
    result = DeviceSystemRequest(RWENGINEDEVICE, rwDEVICESYSTEMSTOP, NULL, NULL, 0);
    if (result) {
        RWSRCGLOBAL(engineStatus) = rwENGINESTATUSOPENED;
    }
    return result;
}

// FUNCTION: 0x001DACF0
RwBool RwEngineStart(void)
{
    if (DeviceSystemRequest(RWENGINEDEVICE, rwDEVICESYSTEMSTART, NULL, NULL, 0)) {
        if (_rwPluginRegistryInitObject(&engineTKList, RwEngineInstance)) {
            RwImageSetGamma(RWSRCGLOBAL(dOpenDevice).gammaCorrection);
            RWENGINEDEVICE->fpSystem(rwDEVICESYSTEMFINALIZESTART, NULL, NULL, 0);
            RWSRCGLOBAL(engineStatus) = rwENGINESTATUSSTARTED;
            return TRUE;
        }
        DeviceSystemRequest(RWENGINEDEVICE, rwDEVICESYSTEMSTOP, NULL, NULL, 0);
    }
    return FALSE;
}

// FUNCTION: 0x001DADC0
RwBool RwEngineClose(void)
{
    RwBool result = DeviceSystemRequest(RWENGINEDEVICE, rwDEVICESYSTEMCLOSE, NULL, NULL, 0);

    if (result) {
        engineInstancesOpened--;
        RWSRCGLOBAL(engineStatus) = rwENGINESTATUSINITED;
    }
    return result;
}

// FUNCTION: 0x001DAE20
RwBool RwEngineTerm(void)
{
    RwBool result = (engineInstancesOpened == 0);

    if (result) {
        _rwPluginRegistryClose();
        _rwFileSystemClose();
        _rwMemoryClose();
        RWSRCGLOBAL(engineStatus) = rwENGINESTATUSIDLE;
    }
    return result;
}

/* The sizes are those of the modules' globals. An offset is negative when the registration failed, and a negative number stays negative
   when others are ORed to it */
// FUNCTION: 0x001DAE60
static RwBool _rwRegisterCorePlugins(void)
{
    RwInt32 error, vector, color, matrix, frame, stream, camera, image, raster, texture, pipeline, chunkGroup, pipe, im3D, resources;
    RwInt32 all;

    error = _rwPluginRegistryAddPlugin(&engineTKList, sizeof(RwError), rwID_ERRORMODULE, _rwErrorOpen, _rwErrorClose, NULL);
    vector = _rwPluginRegistryAddPlugin(&engineTKList, 0x18, rwID_VECTORMODULE, _rwVectorOpen, _rwVectorClose, NULL);
    color = _rwPluginRegistryAddPlugin(&engineTKList, 0, rwID_COLORMODULE, _rwColorOpen, _rwColorClose, NULL);
    matrix = _rwPluginRegistryAddPlugin(&engineTKList, 0x18, rwID_MATRIXMODULE, _rwMatrixOpen, _rwMatrixClose, NULL);
    frame = _rwPluginRegistryAddPlugin(&engineTKList, 4, 0x0403, _rwFrameOpen, _rwFrameClose, NULL);
    stream = _rwPluginRegistryAddPlugin(&engineTKList, 4, rwID_STREAMMODULE, _rwStreamModuleOpen, _rwStreamModuleClose, NULL);
    camera = _rwPluginRegistryAddPlugin(&engineTKList, 4, 0x0405, _rwCameraOpen, _rwCameraClose, NULL);
    image = _rwPluginRegistryAddPlugin(&engineTKList, 0x220, rwID_IMAGEMODULE, _rwImageOpen, _rwImageClose, NULL);
    raster = _rwPluginRegistryAddPlugin(&engineTKList, 0x64, rwID_RASTERMODULE, _rwRasterOpen, _rwRasterClose, NULL);
    texture = _rwPluginRegistryAddPlugin(&engineTKList, 0x34, rwID_TEXTUREMODULE, _rwTextureOpen, _rwTextureClose, NULL);
    pipeline = _rwPluginRegistryAddPlugin(&engineTKList, 0x60, rwID_RENDERPIPELINEMODULE, _rwRenderPipelineOpen,
                                          _rwRenderPipelineClose, NULL);
    chunkGroup = _rwPluginRegistryAddPlugin(&engineTKList, 4, rwID_CHUNKGROUPMODULE, _rwChunkGroupOpen, _rwChunkGroupClose, NULL);
    pipe = _rwPipeAttach();
    all = error | vector | color | matrix | frame | stream | camera | image | raster | texture | pipeline | chunkGroup | pipe;
    im3D = _rwPluginRegistryAddPlugin(&engineTKList, 0x74, rwID_IMMEDIATEMODULE, _rwIm3DOpen, _rwIm3DClose, NULL);
    resources = _rwPluginRegistryAddPlugin(&engineTKList, 0x28, rwID_RESOURCESMODULE, _rwResourcesOpen, _rwResourcesClose, NULL);
    return (all | im3D | resources) >= 0;
}

// FUNCTION: 0x001DB090
static RwBool _rwDeviceOpen(RwDevice *device, void *initParams)
{
    DeviceSystemRequest(device, rwDEVICESYSTEMREGISTER, RWENGINEDEVICE, &RWSRCGLOBAL(memoryFuncs), 0);
    if (!DeviceSystemRequest(device, rwDEVICESYSTEMOPEN, NULL, initParams, 0)) {
        return FALSE;
    }
    DeviceSystemRequest(device, rwDEVICESYSTEMSTANDARDS, RWSRCGLOBAL(stdFunc), NULL, rwSTANDARDNUMOFSTANDARD);
    engineInstancesOpened++;
    return TRUE;
}

// FUNCTION: 0x001DB150
RwBool RwEngineOpen(void *initParams)
{
    RwBool result = (RWSRCGLOBAL(engineStatus) == rwENGINESTATUSINITED);

    if (result) {
        result = (initParams != NULL);
        if (result) {
            RwDevice *device = _rwDeviceGetHandle();

            result = (device != NULL);
            if (result) {
                result = _rwDeviceOpen(device, initParams);
                if (result) {
                    RWSRCGLOBAL(engineStatus) = rwENGINESTATUSOPENED;
                }
            }
        } else {
            RWERROR((E_RW_NULLP));
        }
    } else {
        RWERROR((E_RW_NOTINITED));
    }
    return result;
}

/* opens strings, memory, files and registries and registers the core's plugins; what was opened is closed again on a failure.
   The allocation functions and the size of the resource arena are set first, even if the engine is running and FALSE comes back */
// FUNCTION: 0x001DB200
RwBool RwEngineInit(const RwMemoryFunctions *memFuncs, RwUInt32 initFlags, RwUInt32 resArenaSize)
{
    RwBool result = FALSE;

    if (initFlags & rwENGINEINITNOFREELISTS) {
        RWSRCGLOBAL(memoryAlloc) = MallocWrapper;
        RWSRCGLOBAL(memoryFree) = FreeWrapper;
        _rwFreeListEnable(FALSE);
    } else {
        RWSRCGLOBAL(memoryAlloc) = _rwFreeListAllocReal;
        RWSRCGLOBAL(memoryFree) = _rwFreeListFreeReal;
        _rwFreeListEnable(TRUE);
    }
    RWSRCGLOBAL(resArenaInitSize) = resArenaSize;
    if (RWSRCGLOBAL(engineStatus) == rwENGINESTATUSIDLE) {
        result = _rwStringOpen();
        if (result) {
            result = _rwMemoryOpen(memFuncs);
            if (result) {
                result = _rwFileSystemOpen();
                if (result) {
                    result = _rwPluginRegistryOpen();
                    if (result) {
                        result = _rwRegisterCorePlugins();
                        if (result) {
                            result = _rwDeviceRegisterPlugin();
                            if (result) {
                                RWSRCGLOBAL(engineStatus) = rwENGINESTATUSINITED;
                                return result;
                            }
                        }
                        _rwPluginRegistryClose();
                    }
                    _rwFileSystemClose();
                }
                _rwMemoryClose();
            }
            _rwStringClose();
        }
    }
    return result;
}
