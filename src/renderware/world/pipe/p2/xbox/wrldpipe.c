/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/world/pipe/p2/xbox/wrldpipe.c: the platform's pipelines of world sectors and atomics.
 */
#include "renderware/rpxbox.h"

// GLOBAL: 0x0036D5C0
static const char rcsid[] = "@@@@(#)$Id: //RenderWare/RW36Active/rwsdk/world/pipe/p2/xbox/wrldpipe.c#1 $";

/* what the Xbox adds to materials, geometries and worlds; TRUE even if that fails */
// FUNCTION: 0x001F0800
RwBool _rpWorldDevicePluginAttach(void)
{
    _rpXbPixelShaderPluginAttach();
    _rpXbVertexFormatPluginAttach();
    return TRUE;
}

// FUNCTION: 0x001F0810
RwBool _rpCreatePlatformWorldSectorPipelines(void)
{
    RxPipeline *pipe = RxPipelineCreate();

    if (pipe != NULL) {
        RxLockedPipe *lpipe;

        pipe->pluginId = rwID_WORLDPLUGIN;
        lpipe = RxPipelineLock(pipe);
        if (lpipe != NULL) {
            lpipe = RxLockedPipeAddFragment(lpipe, NULL, RxNodeDefinitionGetXboxWorldSectorAllInOne(), NULL);
            if (RxLockedPipeUnlock(lpipe) != NULL) {
                RXPIPELINEGLOBAL(platformWorldSectorPipeline) = pipe;
                RpWorldSetDefaultSectorPipeline(pipe);
                return TRUE;
            }
        }
        _rxPipelineDestroy(pipe);
    }
    return FALSE;
}

// FUNCTION: 0x001F0880
void _rpDestroyPlatformWorldSectorPipelines(void)
{
    RpWorldSetDefaultSectorPipeline(NULL);
    if (RXPIPELINEGLOBAL(platformWorldSectorPipeline) != NULL) {
        _rxPipelineDestroy(RXPIPELINEGLOBAL(platformWorldSectorPipeline));
        RXPIPELINEGLOBAL(platformWorldSectorPipeline) = NULL;
    }
    _rwXbLightsEnable(0, TRUE);
}

// FUNCTION: 0x001F08C0
RwBool _rpCreatePlatformAtomicPipelines(void)
{
    RxPipeline *pipe = RxPipelineCreate();

    if (pipe != NULL) {
        RxLockedPipe *lpipe;

        pipe->pluginId = rwID_WORLDPLUGIN;
        lpipe = RxPipelineLock(pipe);
        if (lpipe != NULL) {
            lpipe = RxLockedPipeAddFragment(lpipe, NULL, RxNodeDefinitionGetXboxAtomicAllInOne(), NULL);
            if (RxLockedPipeUnlock(lpipe) != NULL) {
                RXPIPELINEGLOBAL(platformAtomicPipeline) = pipe;
                RpAtomicSetDefaultPipeline(pipe);
                return TRUE;
            }
        }
        _rxPipelineDestroy(pipe);
    }
    return FALSE;
}

// FUNCTION: 0x001F0930
void _rpDestroyPlatformAtomicPipelines(void)
{
    _rpXbPixelShaderClose();
    RpAtomicSetDefaultPipeline(NULL);
    if (RXPIPELINEGLOBAL(platformAtomicPipeline) != NULL) {
        _rxPipelineDestroy(RXPIPELINEGLOBAL(platformAtomicPipeline));
        RXPIPELINEGLOBAL(platformAtomicPipeline) = NULL;
    }
}
